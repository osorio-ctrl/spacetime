#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location=0) out vec2 uv;
layout(location=1) flat out int tile;
layout(location=2) flat out float flash;
void main(){
    const vec2 corners[6]=vec2[6](vec2(0,0),vec2(0,1),vec2(1,0),vec2(1,0),vec2(0,1),vec2(1,1));
    vec2 q=corners[gl_VertexIndex];
    Object actor=f.obj[(gl_InstanceIndex+int(f.geoView.y))%2];
    vec3 p=actor.pos.xyz;
    vec3 right=normalize(vec3(f.right.x,0.,f.right.z));
    flash=actor.info.z;
    if(gl_InstanceIndex<2){
        tile=-1;
        uv=q*2.-1.;
        p+=right*uv.x*.44+cross(right,vec3(0,1,0))*uv.y*.30;
        p.y+=.015;
    }else{
        tile=int(actor.info.x);
        p+=right*(q.x-.5)*.8*actor.pos.w;
        p.y+=(1.-q.y-.0125)*actor.pos.w+actor.info.w;
        // Slight lean around the boot contact, keeping every drawn cel intact.
        p+=right*(1.-q.y)*f.wake[7].x*.033;
        if(actor.info.y<0.)q.x=1.-q.x;
        uv=(vec2(tile%18,tile/18)+q)/vec2(18.,14.);
    }
    p.y-=dot(p.xz,p.xz)/12742000.;
    gl_Position=projectPoint(p-f.eye.xyz);
    gl_Position.z=.065;
}
