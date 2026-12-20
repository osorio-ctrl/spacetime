#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) out vec3 light;
layout(location=1) out vec3 rel;
layout(location=2) out float across;

vec3 warp(int line, int at, out vec3 tint){
    float dist=max(f.focus.w,1.e-15);
    float scale=f.params.y;
    float t=float(at-96)/96.;
    vec2 xz=vec2(float(line%129-64),t*(32.+32.*abs(t)));
    if(line>=129) xz=xz.yx;
    vec3 base=f.focus.xyz+vec3(xz.x,0.,xz.y)*scale;
    float sink=0.,slope=0.;
    vec2 twist=vec2(0.);
    bool atlas=f.state.x==2u;
    bool solar=f.state.x==1u;
    bool nursery=f.state.x==3u;
    bool blast=f.state.x==4u||f.state.x==6u||f.state.x==8u||f.state.x==9u||f.state.x==11u||f.state.x==12u;
    for (uint i=0u;i<min(f.counts.w,16u);i++) {
        Object o=f.obj[i];
        vec3 diff=(base-o.pos.xyz)/scale;
        float d=length(diff);
        if(d>90.) continue;
        float m=max(o.info.y,0.);
        float weight=solar||atlas?clamp(.92+log2(max(1.e-18,m))*.032,.14,1.3):clamp(pow(m/32.,.28),.12,1.);
        if(blast&&i>1u&&f.eventData.x>=0.)weight*=.12;
        bool hole=o.info.x==0.;
        float r=clamp(o.pos.w/scale,.36,3.);
        float well=weight*inversesqrt(d*d+r*r+3.5);
        sink+=well*(hole?16.:7.);
        if(nursery && i>0u){
            // Sharper secondary wells follow the moving cores. Ramp them in
            // together with their visible surfaces, on the same local scale.
            float growth=smoothstep(0.,.2,o.pos.w);
            sink+=.88*growth*exp(-d*d*.84);
        }
        slope+=well;
        if(hole) twist+=vec2(-diff.z,diff.x)*well*.71;
        float wave=d-f.screen.z*7.;
        if(!solar&&!atlas&&!blast)sink+=.28*f.params.x*sin(wave)*exp(-d*.085);
    }
    if(blast&&f.eventData.x>=0.){
        float age=f.eventData.x;
        vec3 source=f.obj[uint(f.eventData.z)].pos.xyz;
        if(f.eventData.z==1.)source+=f.impact.xyz*f.impact.w;
        float wave=length((base-source).xz)/scale-5.*age;
        sink+=.68*min(1.,sqrt(f.eventData.y*7.))*sin(wave*1.5)*exp(-.022*wave*wave-.43*age);
    }
    if(f.state.x==3u){
        // A damped impulse launched by the ignition travels outwards.
        float age=f.screen.z-4.45;
        float r=length((base-f.obj[0].pos.xyz).xz);
        float wave=r-4.45*age;
        sink+=.42*sin(4.3*wave)*exp(-.038*wave*wave-.13*r)*smoothstep(0.,.4,age);
    }
    float rise=f.state.x==0u?7.3:(solar?1.6:1.);
    vec3 point=base+vec3(twist.x,rise-min(16.,sink),twist.y)*scale;
    float depth=length(point)/dist;
    float strength=exp(-dot(xz,xz)*.0016)/(1.+depth*depth*.8);
    float fade=smoothstep(.08,.65,depth)*(1.-smoothstep(1.,3.8,depth));
    tint=vec3(.021,.043,.052)*strength*fade*(1.+slope*1.8);
    if(f.state.x==3u)tint*=.46;
    return point;
}
void main(){
    int i=gl_VertexIndex/6;
    int k=gl_VertexIndex%6;
    int line=i/192;
    int at=i%192;
    vec3 l,r;
    vec3 a=warp(line,at,l),b=warp(line,at+1,r);
    vec4 p=projectPoint(a),q=projectPoint(b);
    if(p.w<=0.||q.w<=0.){gl_Position=vec4(2.,2.,2.,1.);return;}
    vec2 d=(q.xy/q.w-p.xy/p.w)*f.screen.xy;
    vec2 axis=d*inversesqrt(max(dot(d,d),.000001));
    bool end=k==1||k==4||k==5;
    across=(k==0||k==1||k==4)?1.:-1.;
    rel=end?b:a;
    light=end?r:l;
    gl_Position=end?q:p;
    float w=clamp(f.screen.y*.00185,.85,3.2);
    gl_Position.xy+=(vec2(-axis.y,axis.x)*across*w+axis*(end?.24:-.24))*2./f.screen.xy*gl_Position.w;
}
