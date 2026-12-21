// Atmosphere for profiles 6..10. Distances and velocities use km and km/s.
// Lunar albedo occupies the lower half of the existing Earth/LRO atlas.
layout(binding=4) uniform sampler2D eveningGlobe;

vec3 eveningMoon(vec3 air,vec3 ray,vec3 moon,vec3 sun,float day){
    if(dot(moon,ray)<.9995||moon.y<-.024)return air;
    const float radius=.011345;
    float pixel=max(.000001,2.*f.eye.w/f.screen.y);
    vec3 axis=normalize(cross(moon,abs(moon.y)<.997?vec3(0.,1.,0.):vec3(1.,0.,0.)));
    vec3 pole=cross(axis,moon);
    vec2 disk=vec2(dot(axis,ray),dot(pole,ray))/radius;
    float r2=dot(disk,disk);
    float edge=1.-smoothstep(1.-pixel/radius,1.+pixel/radius,sqrt(r2));
    if(edge<=0.)return air;
    float z=sqrt(max(0.,1.-r2));
    vec3 n=axis*disk.x+pole*disk.y-moon*z;
    float mu=max(0.,dot(n,sun));
    float lod=clamp(log2(326.*pixel/(radius*max(.23,z))),0.,6.);
    vec2 uv=vec2(.5+atan(disk.x,max(.0001,z))/TAU,.75-asin(clamp(disk.y,-1.,1.))/TAU);
    uv.y=clamp(uv.y,.5+.001*exp2(lod),1.-.001*exp2(lod));
    vec3 rock=textureLod(eveningGlobe,uv,lod).rgb;
    // Single-scattering approximation for a dusty, poorly reflecting body.
    float phase=mu/(.025+z+mu);
    vec3 light=rock*vec3(2.9,2.69,2.48)*(.018+phase+mu*.26);
    vec3 through=mix(vec3(.32,.14,.047),vec3(1.),smoothstep(.0,.38,moon.y));
    return air+through*light*edge*mix(1.7,1.,day)*smoothstep(-.019,.018,moon.y);
}

// Thin high ice streaks sheared in the upper wind. Project onto a curved
// shell so striations crowd towards the horizon without a division by zero.
float eveningStreaks(vec3 ro,vec3 rd,float up,float t,float seed){
    vec2 pos=ro.xz+rd.xz*cloudRange(7.7,up)-vec2(.022,.005)*t;
    pos=rotate2(.15)*pos;
    vec3 q=vec3(.069*pos.x,.251*pos.y,2.59+seed);
    float bend=noise3(.67*q);
    q.y+=.84*bend+.18*noise3(q*2.12);
    float filaments=.46*noise3(q)+.26*noise3(q*vec3(2.1,3.8,1.));
    filaments+=.18*noise3(q*vec3(5.1,10.2,1.)+bend)+.10*noise3(q*vec3(15.,21.,1.));
    return smoothstep(.32,.69,filaments)*smoothstep(.023,.17,up);
}

vec3 eveningAir(vec3 ro,vec3 rd,vec3 sun,int profile,int kind,float seed,float time,int quality,vec3 moon){
    bool giant=kind>=6&&kind<=9;
    bool down=giant&&rd.y<0.;
    float up=giant?abs(rd.y):max(rd.y,0.);
    float day=smoothstep(.018,.315,sun.y);
    float twilight=smoothstep(-.219,-.072,sun.y);
    float dusk=smoothstep(-.118,-.036,sun.y)*(1.-day);
    float mu=sat(dot(rd,sun));
    float beam=exp(-2.65*(1.-mu));
    float veil=exp(-up*7.);
    bool cityNight=profile>=9&&kind==4;
    vec3 air=panoramaAir(rd,sun,profile,kind);
    if(kind==4){
        // Short wavelength scattering at altitude, warmer diffuse light
        // over the horizon. Solar elevation drives exposure continuously.
        vec3 vault;
        if(profile==6){
            vault=mix(vec3(.057,.103,.222),vec3(.303,.179,.214),exp(-up*3.8));
            vault+=vec3(.72,.192,.099)*exp(-up*12.)*(.52+.72*beam);
        }else if(profile==7){
            vault=mix(vec3(.089,.192,.35),vec3(.253,.338,.46),exp(-up*2.4));
            vault+=vec3(.53,.197,.078)*veil+vec3(.77,.49,.29)*pow(mu,4.);
        }else{
            vault=mix(vec3(.034,.086,.206),vec3(.182,.265,.365),exp(-up*3.25));
            vault+=vec3(.71,.263,.081)*veil*(.67+1.15*beam);
        }
        air=mix(air,vault,dusk*.88);
        if(cityNight){
            float glow=exp(-up*(profile==9?5.1:6.9));
            float dome=.86+.23*noise3(vec3(rd.xz*3.,seed));
            vec3 haze=mix(vec3(.0014,.0027,.006),vec3(.036,.042,.057)*dome,glow);
            air+=haze*(1.-twilight);
        }
        if(profile==7)air=eveningMoon(air,rd,moon,sun,day);
    }
    if(up<.008)return air;
    if(profile==6&&kind!=3){
        float streaks=eveningStreaks(ro,rd,up,time,seed);
        vec3 blush=mix(vec3(.36,.100,.141),vec3(1.17,.305,.194),streaks);
        vec3 ice=mix(vec3(.79,.83,.88),blush,dusk);
        air=mix(air,ice,streaks*(.51+.31*dusk)*twilight);
    }

    // Lower bank. Integrate in optical depth front to back, with a short
    // light-path estimate and anisotropic scattering towards the Sun.
    bool high=profile==7;
    float h=high?3.7:profile==8?1.9:1.13;
    float depth=high?.63:profile==6?.67:1.28;
    if(down){h=.68;depth=1.54;}
    float nearD=cloudRange(h,up),farD=cloudRange(h+depth,up);
    float threshold=high?.506:profile==6?.545:profile==8?.428:.472;
    if(kind==3)threshold=.22;
    if(kind==5)threshold+=.123;
    if(down)threshold=.31;
    vec3 freq=vec3(high?.79:profile==6?.51:.38,.78/depth,high?.83:.65);
    if(giant)freq.x*=.39;
    vec3 shift=vec3(4.27,1.81,3.47)*float(profile)+vec3(.27,.61,.93)*seed;
    vec3 start=(ro-vec3(.013,0.,.005)*time)*freq+shift;
    vec3 lightStep=sun*freq*.36;
    int steps=7+quality*4+int(float(quality*4)*(1.-smoothstep(.06,.51,up)));
    if(cityNight)steps=min(steps,10+quality*2);
    float ds=(farD-nearD)/float(steps);
    float random=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float jitter=.5+(random-.5)*mix(.46,.135,smoothstep(.07,.395,up));
    vec3 cloud=vec3(0.);
    float trans=1.;
    vec3 silver=vec3(1.,.89,.77)*(.89+.39*pow(mu,15.));
    vec3 peach=profile==6?vec3(1.29,.285,.154):high?vec3(1.38,.443,.134):vec3(1.97,.445,.042);
    for(int i=0;i<steps;i++){
        float distanceKm=nearD+(float(i)+jitter)*ds;
        float z=(distanceKm*(up+.0000785*distanceKm)-h)/depth;
        vec3 q=start+rd*freq*distanceKm;
        q.y=shift.y+.78*z;
        q.x+=.23*z;
        float limit=threshold;
        if(profile==8&&kind!=3){
            // Torn opening in the bank, moving with the advected volume.
            vec2 delta=(q.xz-shift.xz-vec2(.51,-2.4))*vec2(.84,1.02);
            limit+=.21*exp(-dot(delta,delta));
        }
        float rho=bankDensity(q,z,limit,profile,quality==2?2:1);
        if(rho<=.001)continue;
        float shade=bankDensity(q+lightStep,z+.36*sun.y/depth,limit,profile,0);
        if(quality>0)shade+=.57*bankDensity(q+lightStep*2.53,z+.91*sun.y/depth,limit,profile,0);
        float lit=exp(-2.93*shade-.74*rho);
        float edge=(1.-rho)*lit;
        vec3 ambient=mix(vec3(.047,.056,.089),vec3(.183,.217,.268),day)*(.74+.61*z);
        if(high)ambient+=vec3(.085,.078,.083);
        if(profile==8)ambient*=.59;
        float rim=(.24+.83*beam)*(.65*lit+1.4*edge);
        if(high)rim*=1.48;
        if(profile==8)rim*=.44+1.14*(1.-rho);
        vec3 light=ambient+silver*day*(.11+lit)+peach*dusk*rim;
        if(kind==3)light=vec3(.41,.219,.071)*(.81+.25*lit);
        if(kind==5)light*=vec3(1.,.69,.58);
        if(giant)light*=kind<8?vec3(1.08,.77,.67):vec3(.48,.78,1.19);
        if(kind==14)light*=vec3(.95+.19*sin(seed),.98,.96+.24*cos(seed));
        vec3 dark=cityNight?vec3(.027,.027,.031)*(.65+.77*veil+.17*rho):vec3(.001,.0015,.002);
        float absorb=1.-exp(-rho*ds*(high?3.9:5.2)/depth);
        cloud+=trans*absorb*mix(dark,light,twilight);
        trans*=1.-absorb;
        if(trans<.013)break;
    }
    // Hide longitudinal undersampling of far banks at the low step budget.
    float horizon=quality==0?.186:quality==1?.121:.084;
    float fade=smoothstep(.012,horizon,up)*exp(-nearD*(high?.012:.019));
    return mix(air,air*trans+cloud,fade);
}
