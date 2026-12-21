#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
float sq(float v){return v*v;}
#include "precipitation.glsl"
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
void main(){
    vec2 q=uv-.5;
    vec3 c=mix(vec3(.51,.54,.61),vec3(.87,.843,.827),smoothstep(.0,1.,uv.y));
    c+=vec3(.085,.082,.098)*exp(-6.*dot(q,q));
    c-=.09*dot(q,q);
    vec3 d=centreRay(uv);
    float sea=f.geo.y==3.?.889:0.;
    float t=(sea-f.eye.y)/d.y;
    if(t>0.&&d.y<0.){
        vec2 x=(f.eye.xyz+t*d).xz;
        if(sea>0.){
            float phase=f.screen.z*2.;
            float waves=sin(x.x*19.+phase+x.y*4.)+sin(x.y*43.-phase*1.26+x.x*8.);
            c=mix(c,vec3(.34,.63,.71)+.018*waves+.13*smoothstep(1.8,2.,waves),smoothstep(.01,.25,-d.y));
        }
        c-=.23*exp(-dot(x,x*vec2(15.,29.)));
        for(int i=0;i<2;i++){
            vec2 r=x-f.primary[i].xz-vec2(0,.045);
            c-=.22*exp(-dot(r,r*vec2(210.,36.)));
        }
    }
    if(f.geo.w==0.&&f.geo.y==0.)c=vec3(.582,.579,.58);
    if(f.geo.y==2.){
        c*=vec3(.64,.75,.85);
        float rain=fallingMatter(f.eye.xyz,d,t>0.?t:7.,vec2(2.5,-.6),f.screen.z,18.,0,false);
        c=mix(c,vec3(.90,.94,1.),min(.7,rain*.7));
    }
    if(f.geo.x>0.)c=mix(vec3(.10,.13,.18),vec3(.26,.31,.36),uv.y);
    result=vec4(c,0.);
}
