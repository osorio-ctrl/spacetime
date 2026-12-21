// A moving layer of broken cumulus. The ray meets a shallow spherical
// shell, so distant cloud bases converge towards the apparent horizon.
float cloudRange(float altitude,float up){
    return 2.*altitude/(sqrt(up*up+.000314*altitude)+up);
}
const mat3 skyRot=mat3(.00,.80,.60, -.80,.36,-.48, -.60,-.48,.64);
float bankField(vec3 p,int profile,int detail){
    vec3 q=p;
    float a=noise3(q);
    q=skyRot*q*2.14+17.2;
    float b=noise3(q);
    float field=.448*a+.286*b;
    if(detail==0)return field+.133;
    q=skyRot*q*2.29+b*.47;
    float c=noise3(q);
    float d=noise3(2.21*q.zxy+c*.73);
    field+=.162*c+.104*d;
    if(detail>1)field+=.071*(noise3(4.9*q.yzx+d)-.5)+.038*(noise3(11.43*q+d)-.5);
    return field;
}
float bankDensity(vec3 q, float z, float threshold,int profile,int detail){
    float cap=sq(2.*z-1.);
    return smoothstep(.0,.147,bankField(q,profile,detail)-threshold-.118*cap)
           *smoothstep(0.,.14,z)*(1.-smoothstep(.72,1.,z));
}
vec3 panoramaClouds(vec3 ro,vec3 rd,vec3 sun,int profile,int kind,float seed,float time,int quality){
    bool giant=kind>=6&&kind<=9;
    float up=rd.y;
    bool down=giant&&up<0.;
    if(down)up=-up;
    up=max(up,0.);
    float t=time*.010;
    float mu=sat(dot(rd,sun));
    float low=exp(-up*9.);
    vec3 air=panoramaAir(rd,sun,profile,kind);
    float twilight=smoothstep(-.22,-.09,sun.y);
    float day=smoothstep(.02,.285,sun.y);
    float gold=smoothstep(-.063,.032,sun.y)*(1.-day);
    float beam=exp(-2.1*(1.-mu));
    float h=profile==1?1.06:profile==3?2.48:profile==4?1.:1.63;
    float depth=profile==1?.94:profile==2?1.62:profile==3?1.09:profile==4?2.24:1.17;
    if(down){h=.64;depth=2.32;}
    float nearD=cloudRange(h,up);
    float farD=cloudRange(h+depth,up);
    float threshold=profile==1?.47:profile==2?.298:profile==3?.422:profile==4?.433:.574;
    if(kind==3)threshold=.225;
    if(kind==5)threshold+=.088;
    if(down)threshold=.34;
    // A broken edge of the front opens a window to the blue sky.
    if(profile==4&&!down)threshold+=.225*smoothstep(.04,.48,-rd.x-.43*up);
    float stretch=profile==3?.42:profile==2?.39:profile==4?.58:profile==5?1.18:.83;
    vec3 freq=vec3(stretch,.76/depth,.73);
    if(giant)freq.x*=.42;
    vec3 wind=vec3(t*1.74,0.,t*.63);
    vec3 shift=vec3(14.21,2.18,8.04)*float(profile)+seed*vec3(.59,1.61,.9);
    vec3 start=(ro-wind)*freq+shift;
    // Spend extra samples along oblique rays passing through several banks.
    int steps=9+5*quality+int(float(quality*7)*(1.-smoothstep(.06,.42,up)));
    float ds=(farD-nearD)/float(steps);
    float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float jitterOffset=.5+(.71-.43*smoothstep(.08,.46,up))*(jitter-.5);
    float trans=1.;
    vec3 cloud=vec3(0.);
    for(int i=0;i<steps;i++){
        float distanceKm=nearD+(float(i)+jitterOffset)*ds;
        float altitude=up*distanceKm+.0000785*distanceKm*distanceKm;
        float z=(altitude-h)/depth;
        vec3 q=start+rd*freq*distanceKm;
        q.y=shift.y+z*.75;
        q.x+=.16*z+.05*sin(.84*t+z*3.);
        if(profile==4)q.x+=.31*z;
        float density=bankDensity(q,z,threshold,profile,quality==2?2:1);
        if(density<.001)continue;
        // Approximate the optical path to the light with a short
        // neighbouring sample and a second, softer cast shadow.
        vec3 toward=sun*freq;
        float shade=bankDensity(q+toward*.34,z+.34*sun.y/depth,threshold,profile,0);
        if(quality>0)shade+=.52*bankDensity(q+toward*.92,z+.92*sun.y/depth,threshold,profile,0);
        float lit=exp(-2.1*shade-.81*density);
        float rim=pow(mu,12.)*((profile==4?.015:.14)+1.5*lit);
        vec3 ambient=mix(vec3(.029,.034,.064),vec3(.116,.154,.216),day);
        ambient*=.77+.72*z;
        if(profile==2)ambient=vec3(.078,.076,.088)*(.73+.65*z);
        if(profile==4)ambient*=.43;
        vec3 light=ambient+day*vec3(1.03,1.005,.96)*((profile==4?.029:.088)+.96*lit+.55*rim);
        float under=exp(-sq((up-.285)/.216));
        vec3 ember=mix(vec3(.79,.19,.045),vec3(1.57,.62,.071),smoothstep(-.03,.06,sun.y));
        light+=ember*gold*(.15+.85*beam)*(.18+1.78*lit)*under;
        if(profile==3){
            float fire=under*(.24+1.4*lit+.69*z+.46*density);
            vec3 high=vec3(.076,.097,.136)*smoothstep(.39,.76,up);
            light=mix(light,high+light*vec3(.71,.49,.19)+vec3(1.25,.245,.005)*fire,gold);
        }
        if(profile==1)light=mix(light,light*vec3(.58,.79,1.04),smoothstep(.04,.32,up));
        if(profile==2)light+=vec3(.104,.103,.061)*lit;
        if(kind==5)light=light*vec3(.94,.67,.58)+air*.12;
        if(kind==3)light=vec3(.31,.173,.054)*(.86+.33*z+.295*lit);
        if(giant)light*=kind<8?vec3(1.11,.81,.63):vec3(.53,.81,1.21);
        if(kind==14)light*=vec3(.95+.19*sin(seed),.98,.96+.24*cos(seed));
        if(profile==4&&!down)light*=.62+.38*smoothstep(.12,.41,up);
        float absorb=1.-exp(-density*ds*(profile==1?5.6:4.2)/depth);
        cloud+=trans*absorb*light;
        trans*=1.-absorb;
        if(trans<.012)break;
    }
    float mist=1.-exp(-nearD*(profile==4?.029:.021));
    if(profile==1)mist*=.51;
    if(profile==3)mist*=.57;
    if(profile==4)mist*=.53;
    float fade=smoothstep(.012,.072,up);
    vec3 sky=mix(air,air*trans+cloud*twilight,fade*(1.-mist));
    return sky;
}
