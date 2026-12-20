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
