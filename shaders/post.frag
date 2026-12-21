#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) in vec2 uv;
layout(location=0) out vec4 result;
layout(binding=3) uniform sampler2D hdr;
layout(binding=6) uniform sampler2D history;
layout(std140,binding=7) uniform LastCamera {
    vec4 eye, right, up, forward, screen;
    uvec4 counts, state;
} prev;

// Two-sample HDR resolve. Reproject the sky by rotation and shorten history
// when nearby surfaces may have significant parallax. Complementary jitter
// remains in the samples; no recursive accumulation or permanent ghost trail.
vec3 resolve(vec4 current) {
    if (f.state.w==0u || prev.screen.x==0. || f.state.x!=prev.state.x ||
        f.counts.z!=prev.counts.z) return current.rgb;
    vec3 dir=centreRay(uv);
    float z=dot(dir,prev.forward.xyz);
    if (z<=0.) return current.rgb;
    vec2 old=vec2(dot(dir,prev.right.xyz),-dot(dir,prev.up.xyz));
    old=.5+.5*old*vec2(prev.screen.y/prev.screen.x,1.)/(prev.eye.w*z);
    if (any(greaterThanEqual(abs(old-.5),vec2(.5)))) return current.rgb;
    float parallax=length(f.eye.xyz-prev.eye.xyz)*f.screen.y/max(f.focus.w,1.e-15);
    float trust=1.-smoothstep(.5,5.,parallax);
    vec4 last=textureLod(history,old,0.);
    // Crossing a silhouette or the leading edge of a bright particle
    // invalidates the old sample. Compare radiance before bloom/exposure.
    trust*=1.-smoothstep(.05,.35,abs(last.a-current.a));
    vec3 diff=abs(last.rgb-current.rgb);
    float delta=max(max(diff.r,diff.g),diff.b)/(.047+dot(current.rgb,vec3(.333)));
    trust*=1.-smoothstep(.25,.86,delta);
    return mix(current.rgb,last.rgb,.5*trust);
}

vec3 blur(float level) {
    vec2 d=.72/vec2(textureSize(hdr,int(level)));
    return .25*(textureLod(hdr,uv+d,level).rgb+textureLod(hdr,uv-d,level).rgb+
           textureLod(hdr,uv+vec2(d.x,-d.y),level).rgb+textureLod(hdr,uv+vec2(-d.x,d.y),level).rgb);
}
#include "illustration.glsl"
void main(){
    vec4 scene=textureLod(hdr,uv,0.);
    if(f.state.x==34u){
        // The studio palette lives in display space. Use the coverage
        // channel for a narrow outer contour, independent of face seams.
        vec2 stepUV=1./vec2(textureSize(hdr,0));
        vec4 a=textureLod(hdr,uv+vec2(stepUV.x,0.),0.);
        vec4 b=textureLod(hdr,uv-vec2(stepUV.x,0.),0.);
        vec4 d=textureLod(hdr,uv+vec2(0.,stepUV.y),0.);
        vec4 e=textureLod(hdr,uv-vec2(0.,stepUV.y),0.);
        vec4 avg=.25*(a+b+d+e);
        float edge=smoothstep(.055,.4,length(scene.rgb-avg.rgb));
        vec3 c=mix(scene.rgb,avg.rgb,.32*edge);
        if(f.geo.x==0.)c=mix(c,vec3(.19,.135,.154),.48*max(scene.a-avg.a,0.)*2.);
        result=vec4(c,1.);
        return;
    }
    vec3 c=resolve(scene);
    if(f.sky.x>0.&&f.geo.x!=30.){
        // The first HDR mip averages the stratified samples along shallow
        // sight lines. Preserve ground detail and the silhouette.
        float elevation=centreRay(uv).y;
        if(f.sky.y>=6.&&f.sky.y<=9.)elevation=abs(elevation);
        float blend=smoothstep(.010,.076,elevation)*(1.-smoothstep(.115,.46,elevation));
        c=mix(c,textureLod(hdr,uv,1.24).rgb,.79*blend);
    }
    if(f.geo.x==30.&&f.geoView.w>0.){
        vec4 backdrop=textureLod(hdr,uv,1.18);
        c=mix(c,backdrop.rgb,.96*min(scene.a,backdrop.a));
    }
    vec3 glow=.10*blur(2.)+.16*blur(3.)+.24*blur(4.);
    if(f.geo.x==30.)glow*=f.geoView.w>0.?.22:.34;
    c+=max(glow-.008,vec3(0.))*mix(.002,1.,max(scene.a,smoothstep(.0,.022,dot(c,vec3(.333)))));
    vec2 q=uv-.5;
    c=clamp(c*f.params.z*(1.-.50*dot(q,q)),vec3(0.),vec3(128.));
    float sensor=f.eventData.w;
    if(sensor>.001){
        float luminance=dot(c,vec3(.2126,.7152,.0722));
        float gain=1.+2.2*exp(-18.*luminance);
        vec3 enhanced=mix(c,vec3(.50,1.07,1.)*luminance,.45)*gain;
        c=mix(c,enhanced,sensor*(1.-smoothstep(.22,1.,luminance)));
    }
    vec3 mapped=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);
    float dither=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    result=vec4(illustration(pow(mapped,vec3(1./2.2)),scene)+(dither-.5)/255.,1.);
}
