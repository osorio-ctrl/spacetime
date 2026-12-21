#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(binding=15) uniform sampler2D paper;
layout(location=0) in vec2 uv;
layout(location=1) flat in int tile;
layout(location=2) flat in float flash;
layout(location=0) out vec4 radiant;
void main(){
    if(tile<0){
        radiant=vec4(.008,.004,.015,.66*(1.-smoothstep(.05,1.,dot(uv,uv))));
        return;
    }
    vec4 ink=texture(paper,uv,-.42);
    if(ink.a<.09)discard;
    // Convert the ink to scene radiance before the common filmic output pass.
    vec3 c=pow(ink.rgb,vec3(2.2));
    vec3 b=.03-.59*c;
    vec3 a=2.51-2.43*c;
    vec3 light=(sqrt(b*b+.56*a*c)-b)/ (2.*a);
    light*=mix(vec3(.55,.60,.84),vec3(1.24,1.20,1.17),smoothstep(-.14,.32,f.skySun.y));
    radiant=vec4(light+vec3(.13,.7,.94)*flash, smoothstep(.09,.70,ink.a));
}
