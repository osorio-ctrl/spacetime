#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
float sq(float v){return v*v;}
#include "precipitation.glsl"
layout(binding=15) uniform sampler2D characterAtlas;
layout(location=0) in vec3 p;
layout(location=1) in vec3 tint;
layout(location=2) in vec2 uv;
layout(location=3) flat in uint mat;
layout(location=4) in vec3 N;
layout(location=5) in float bone;
layout(location=0) out vec4 result;
float bell(float x){return exp(-x*x);}
float spot(vec2 q,vec2 s){q/=s;return exp(-dot(q,q));}
vec3 eye(){
    vec2 a=uv*2.-1.;
    float r=length(a),theta=atan(a.y,a.x);
    float fiber=.035*sin(43.*theta+3.*r)+.025*cos(theta*75.-7.*r);
    vec3 honey=mix(vec3(.51,.405,.34),vec3(.82,.744,.605),smoothstep(-.45,.85,-a.y));
    vec3 c=honey*(.94+fiber)*(.91+.09*tint);
    c+=vec3(.13,.115,.076)*spot(a-vec2(0,-.59),vec2(.62,.27));
    c=mix(c,vec3(.205,.155,.168),.92*smoothstep(.69,1.1,r));
    c=mix(c,vec3(.23,.185,.17),1.-smoothstep(.25,.48,length((a-vec2(0,.06))*vec2(1.,.89))));
    c=mix(c,vec3(.26,.219,.24),.64*smoothstep(-.27,.68,a.y));
    c+=vec3(.16,.16,.20)*spot(a-vec2(.0,.4),vec2(.68,.24));
    c+=vec3(.9,.9,1.)*(spot(a-vec2(-.43,.32),vec2(.104,.10))+
        .77*spot(a-vec2(.26,.19),vec2(.052))+.57*spot(a-vec2(-.70,-.39),vec2(.19,.095)));
    return c;
}
void main(){
    vec3 V=normalize(f.eye.xyz-p);
    vec3 n=N*inversesqrt(max(1.e-12,dot(N,N)));
    n*=dot(n,V)<0.?-1.:1.;
    vec3 L=normalize(vec3(-.54,.79,.52));
    float l=dot(n,L), rim=pow(1.-clamp(dot(n,V),0.,1.),3.);
    float sheen=max(dot(n,normalize(V+L)),0.);
    float soft=smoothstep(-.25,.52,l);
    vec3 c=tint;
    float wet=f.geo.z;
    if(mat==99u)c=f.geo.x==2.?vec3(1.,.96,.65):vec3(.20,.24,.29);
    else if(f.geo.x==1.)c=vec3(.78+.17*soft);
    else if(f.geo.x==2.)c=(.70+.3*soft)*(.56+.4*cos(vec3(.1,2.25,4.4)+bone*2.41));
    else if(f.geo.x==3.){
        vec2 tile=uv*12.;
        float parity=mod(floor(tile.x)+floor(tile.y),2.);
        c=mix(vec3(.15,.4,.46),vec3(.94,.85,.67),parity)*(.75+.25*soft);
    }
    else if(mat==30u)c=tint;
    else if(mat>=27u&&mat<=29u){
        float silk=mat==29u?1.-smoothstep(.623,.625,tint.r):mat==27u?1.:0.;
        vec3 dye=mat==29u?mix(vec3(1.,.871,.812),vec3(.157,.149,.204),silk):tint;
        vec3 shade=mix(vec3(.99,.805,.79),vec3(.724,.689,.767),silk);
        c=dye*mix(shade,vec3(1.06,1.048,1.034),.66*soft+.34*smoothstep(-.1,.045,l));
        c+=vec3(.055,.058,.073)*rim+.042*pow(sheen,20.);
        c=mix(c,c*.76+vec3(.235)*pow(sheen,55.),wet*silk);
    }
    else if(mat>=20u){
        // Full-resolution quadrants, unchanged source UVs. GLB base color is sRGB.
        vec2 offset=mat==23u?vec2(1,0):mat>=24u?vec2(0,1):vec2(0);
        vec3 base=texture(characterAtlas,(uv+offset)*.5).rgb;
        if(mat==21u)base=vec3(1.);
        if(mat==22u)base=vec3(.824,.83,.909);
        float face=mat<=22u?1.:0.;
        float light=smoothstep(-.16,.12,l);
        vec3 shadow=mix(vec3(.68,.685,.79),vec3(.99,.835,.83),face);
        c=base*mix(shadow,vec3(1.04,1.016,1.004),light);
        c+=vec3(.098,.112,.15)*rim*(1.-face);
        c+=vec3(.084,.088,.105)*pow(sheen,36.)*(1.-face);
        c=mix(c,c*.78+vec3(.24)*pow(sheen,62.),wet*(1.-face));
    }
    else if(mat==16u){
        vec3 base=texture(characterAtlas,uv).rgb;
        vec3 pale=base*vec3(1.093,1.062,1.059);
        c=mix(base,pale,smoothstep(.39,.89,base.r));
        c*=mix(vec3(.99,.855,.828),vec3(1.02,1.018,1.023),smoothstep(-.58,.2,l));
        c-=vec3(.036,.075,.064)*rim;
        vec3 local=p-f.energy[0].xyz;
        vec2 q=vec2(abs(dot(local,f.energy[1].xyz)),dot(local,f.energy[2].xyz));
        c-=vec3(0.,.047,.030)*spot(q-vec2(.056,-.028),vec2(.026,.014));
    }
    else if(mat==0u||mat==1u||mat==14u||mat==15u){
        float skinLight=mat==1u?smoothstep(-.51,.22,l):soft;
        c*=mix(vec3(.996,.91,.897),vec3(1.018,1.012,1.022),skinLight);
        if(mat==0u&&p.y>1.39){
            float shade=smoothstep(1.395,1.475,p.y);
            c*=mix(vec3(1.),vec3(.983,.807,.778),shade);
        }
        if(mat==1u){
            vec3 local=p-f.energy[0].xyz;
            vec2 q=vec2(abs(dot(local,f.energy[1].xyz)),dot(local,f.energy[2].xyz));
            c-=vec3(.01,.019,.015)*spot(q-vec2(.005,-.041),vec2(.008,.003));
            c-=vec3(0.,.017,.010)*spot(q-vec2(.052,-.028),vec2(.031,.016));
            c-=vec3(.011,.041,.036)*spot(q-vec2(.037,.005),vec2(.027,.014));
        }
        c+=vec3(.022,.019,.022)*pow(sheen,21.);
        c-=rim*vec3(.026,.07,.05);
    }
    else if(mat==2u){
        float t=uv.x;
        float ridge=.007*sin(32.*t+uv.y*2.)+.004*sin(76.*t-uv.y*5.)+.003*cos(t*145.);
        float contour=1.-smoothstep(.0,.048,min(t,1.-t));
        vec3 base=tint*(1.-.22*wet);
        float spec=bell((n.y-.61+ridge)*6.)*smoothstep(.13,.74,dot(n,V));
        c=base*(.876+.129*soft+.027*max(l,0.)+ridge-.096*contour);
        c+=vec3(.11,.11,.142)*spec*(.87+.13*sin(t*51.)+.42*wet);
        c+=vec3(.043,.04,.053)*pow(sheen,16.);
        c-=.085*rim;
    }
    else if(mat==5u)c=eye();
    else if(mat==4u)c*=mix(vec3(1.),vec3(.86,.844,.87),smoothstep(.65,1.,uv.y));
    else if(mat==6u)c=vec3(1.);
    else if(mat==3u||mat==7u||mat==13u)c=tint;
    else {
        float fabric=mat==8u||mat==9u?1.:0.;
        float highlight=mat==11u?.57:mat==10u?.24:.046;
        float damp=fabric*wet;
        float weave=.009*cos(uv.y*490.)*cos(uv.x*321.)*(1.-smoothstep(.0015,.006,length(fwidth(uv))));
        c=tint*(.69+.13*smoothstep(-.33,-.22,l)+.19*soft+.06*max(l,0.)+fabric*weave);
        c*=mix(vec3(1.),vec3(.60,.65,.72),damp);
        c+=pow(sheen,26.+wet*16.)*(highlight+.27*damp);
        c+=rim*vec3(.065,.079,.10);
    }
    if(f.geo.y==3.&&f.geo.x==0.){
        float h=p.y-.889-.006*sin(p.x*19.+f.screen.z*2.+p.z*11.);
        c=mix(c,vec3(.31,.64,.73),.66*(1.-smoothstep(-.15,0.,h)));
        c+=.25*bell(h*320.);
    }
    if(f.geo.y==2.&&f.geo.x==0.){
        float rain=fallingMatter(f.eye.xyz,-V,length(p-f.eye.xyz),vec2(2.5,-.6),f.screen.z,18.,0,false);
        c=mix(c,vec3(.88,.93,1.),min(.37,rain*.4));
    }
    result=vec4(clamp(c,0.,1.),1.);
}
