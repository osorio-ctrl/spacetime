#version 450
layout(location=0) in vec2 local;
layout(location=1) flat in vec3 energy;
layout(location=2) flat in vec4 fracture;
layout(location=3) flat in vec3 sunlight;
layout(location=0) out vec4 light;

float fleck(vec2 p){
    vec3 a=fract(vec3(p.xyx)*vec3(.1031,.11369,.13787));
    a+=dot(a,a.yzx+19.19);
    return fract((a.x+a.y)*a.z);
}
float relief(vec2 q) {
    vec2 p=floor(q),u=fract(q);
    u*=u*(3.-2.*u);
    return mix(mix(fleck(p),fleck(p+vec2(1.,0.)),u.x),
               mix(fleck(p+vec2(0.,1.)),fleck(p+vec2(1.)),u.x),u.y);
}
void main() {
    float rr=dot(local,local);
    float gaussian=max(0.,exp2(-7.*rr)-.0078125);
    float amplitude=gaussian;
    if(fracture.x < -1.5) {
        // Only resolved procedural tracers need the spiral kernel. Circular
        // central profiles cross-fade to a tilted, sheared luminous disk.
        vec2 uv=mat2(fracture.z,-fracture.w,fracture.w,fracture.z)*local;
        uv.y*=1.+3.2*fracture.y*fracture.y;
        float radius=length(uv);
        float theta=log(.10+radius)*4.6+sunlight.x*6.28;
        vec2 spiral=mat2(cos(theta),sin(theta),-sin(theta),cos(theta))*uv;
        float arm=exp(-spiral.y*spiral.y*89.);
        float mottling=relief(uv*17.+fracture.y*8.);
        float bulge=exp(-11.*radius);
        float taper=1.-smoothstep(.55,.98,radius);
        vec3 disk=energy*exp(-2.2*radius)*(.48+.92*arm)*(.33+1.19*mottling);
        vec3 core=vec3(1.,.79,.51)*bulge*length(energy)*1.9;
        light=vec4(mix(energy*gaussian,(disk+core)*taper,-fracture.x-2.),0.);
        return;
    }
    if(fracture.x<0.) {
        float gap=distance(gl_FragCoord.xy,fracture.yz)-fracture.w;
        amplitude*=smoothstep(-.45,.75,gap);
    }
    if(fracture.x>0.) {
        // Rotating irregular polyhedra, using clipped facets in the projected
        // plane. A softened edge avoids aliasing on the smallest fragments.
        float s=fracture.y;
        vec2 q=mat2(fracture.z,-fracture.w,fracture.w,fracture.z)*local;
        q.y*=1.06+.48*s;
        float a=abs(q.x+.19*q.y*s)-(.62+.14*s);
        float b=abs(q.y-.27*q.x)-(.62+.16*fract(19.*s));
        float c=abs(dot(q,vec2(.79,.62))+.09*s)-(.61+.17*fract(11.*s));
        float d=abs(dot(q,vec2(-.63,.78))-.10*s)-(.64+.13*fract(7.*s));
        vec2 uv=q*4.6+25.*s;
        float crag=relief(uv)-.5;
        float chips=relief(uv*3.5)-.5;
        float edge=max(max(a,b),max(c,d))+.15*crag+.082*chips;
        float aa=max(.001,.64*fwidth(edge));
        float mask=1.-smoothstep(-aa,aa,edge);
        vec2 facet=q+vec2(crag,relief(uv.yx)-.5)*.65+vec2(.24,-.29)*chips;
        vec2 n=mat2(fracture.z,fracture.w,-fracture.w,fracture.z)*mix(q,facet,.68);
        vec3 normal=normalize(vec3(n,sqrt(max(.027,.67-dot(n,n)))));
        float diffuse=max(0.,dot(normal,sunlight));
        float grain=clamp(.71+.73*crag+.36*chips+.18*fleck(floor(uv*8.)),.34,1.17);
        float rough=mask*grain*(.17+1.11*diffuse);
        amplitude=mix(gaussian,rough,fracture.x);
    }
    light=vec4(energy*amplitude,0.);
}
