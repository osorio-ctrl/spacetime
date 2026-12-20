// Earth-only atmospheric column. All path lengths after clipping are km.
// A low-order noise lattice is cheaper here than nested fBm per sample.
const float wxRadius=6371.;
vec4 wxHash4(vec4 q){
    q=fract(q);
    q*=q+22.61;
    return fract(q*(q+q));
}
float wxField(vec3 p){
    const vec3 h=vec3(647.,1391.,3243.)/4096.;
    vec3 w=fract(p);
    w=w*w*(3.-2.*w);
    float n=fract(dot(mod(floor(p),vec3(4096.)),h));
    vec4 corners=n+vec4(0.,h.x,h.y,h.x+h.y);
    vec4 z=mix(wxHash4(corners),wxHash4(corners+h.z),w.z);
    vec2 y=mix(z.xy,z.zw,w.y);
    return mix(y.x,y.y,w.x);
}

// A stationary macrocell with shear and translated cumulus detail.
float wxCloud(vec3 pos,float h,float cover,float time,bool fine){
    float a=wxField(pos*.058+vec3(.0,.0,time*.006));
    float b=wxField(pos*.217+vec3(a,.018*time,a));
    float layer=smoothstep(.0,.18,h)*(1.-smoothstep(.51,.99,h));
    float bulk=.62*a+.38*b+.44*(cover-.5)+.22*(layer-.63);
    if(fine && bulk>.31)bulk+=.19*(wxField(pos*.82+b)-.5);
    return layer*smoothstep(.32,.72,bulk);
}

// Near-field precipitation uses perspective slopes, not a texture pinned to
// the viewport. Depth fades when opaque terrain is closer than the drops.
float wxPrecip(vec3 ray,vec3 vertical,vec3 wind,float time,float range,bool snow,bool dust){
    vec3 forward=f.forward.xyz;
    float facing=max(.05,dot(ray,forward));
    vec2 slope=vec2(dot(ray,f.right.xyz),dot(ray,f.up.xyz))/facing;
    vec3 fall=wind*(snow?.33:.58)-vertical*(snow?1.2:8.1);
    if(dust)fall=.59*wind-.25*vertical;
    vec2 speed=vec2(dot(fall,f.right.xyz),dot(fall,f.up.xyz));
    vec2 axis=normalize(speed+vec2(0.,.003));
    float amount=0.;
    int layers=f.state.w==0u||dust?1:2;
    for(int i=0;i<layers;i++){
        float dist=7.+11.*float(i);
        float coverage=smoothstep(.0,dist,range*facing);
        vec2 q=vec2(dot(slope,axis.yx*vec2(1.,-1.)),dot(slope,axis));
        q*=dist;
        float cell=snow?.23:dust?.089:.143;
        q.x+=snow?.081*sin(time*1.7+q.y*3.+dist):.0;
        q.y-=time*length(speed);
        q/=vec2(cell,cell*(snow?1.:dust?2.4:3.3));
        vec2 index=floor(q);
        float r=hash(dot(index,vec2(23.,.133))+dist);
        vec2 local=fract(q)-.5-.63*(vec2(r,hash(r*197.))-.5);
        float px=max(.02,dist*f.eye.w/(cell*max(180.,f.screen.y)));
        float shape=snow?dot(local,local)/sq(px+.033):sq(local.x/(px+.011))+sq(local.y/(dust?.071:.19));
        amount+=coverage*exp(-shape)*smoothstep(.57,.98,r);
    }
    return min(amount,1.);
}

// Distance to a branching discharge in a vertical plane several km away.
// Restrict luminous events to separated, smooth pulses.
vec3 wxDischarge(vec3 rd,vec3 up,float height,float ground,float depth,float strike,float age){
    vec3 forward=normalize(f.forward.xyz-up*dot(f.forward.xyz,up)+f.right.xyz*.0001);
    vec3 east=cross(forward,up);
    float facing=dot(rd,forward);
    if(facing<.4)return vec3(0.);
    float t=(4.8+1.4*hash(strike+15.))/facing;
    if(t>depth)return vec3(0.);
    float y=(height-ground+t*dot(rd,up))/2.53;
    if(y<0.||y>1.)return vec3(0.);
    float u=t*dot(rd,east)-1.45*(hash(13.*strike+1.)-.5);
    if(abs(u)>1.7)return vec3(0.);
    float kink=0.;
    float amp=.66;
    for(int i=0;i<5;i++){
        float at=y*3.35/amp+strike*61.;
        kink+=amp*(mix(hash(floor(at)),hash(floor(at)+1.),fract(at))-.5);
        amp*=.49;
    }
    float d=abs(u-kink);
    float fork=abs(u-kink-.67*(.62-y));
    float width=max(.004,t*f.eye.w/f.screen.y);
    float core=exp(-sq(d/width));
    if(y>.21&&y<.62)core+=.43*exp(-sq(fork/width));
    float fade=smoothstep(.0,.09,y)*(1.-smoothstep(.8,1.,y));
    return vec3(.51,.65,1.)*fade*age*(core*6.1+.53*exp(-d*14.)+.13*exp(-d*2.7));
}

vec3 aerial(uint id,vec3 ro,vec3 rd,float hit,vec3 sun,float spin,vec3 color){
    const float top=9.;
    float center=-dot(ro,rd);
    vec3 closest=ro+rd*center;
    float outer=sq(1.+top/wxRadius)-dot(closest,closest);
    // The thin cloud layer can end well before the clear stratosphere.
    if(hit>=1.e4&&f.geo.x==5.){
        float zenith=dot(normalize(ro),rd);
        float depth=exp(-max(.0,(length(ro)-1.)*wxRadius)*.125);
        float lit=smoothstep(-.12,.23,dot(normalize(ro),sun));
        float horizon=exp(-sq((zenith+.061)*14.));
        color+=vec3(.035,.12,.31)*lit*depth*(1.+8.*horizon);
    }
    if(outer<=0.)return color;
    float halfChord=sqrt(outer);
    float entry=max(0.,center-halfChord);
    float exitPoint=min(hit,center+halfChord);
    if(exitPoint<=entry)return color;
    float time=f.geo.y;
    int event=int(f.geo.x+.5);
    bool high=event==5,storm=event==6,dust=event==7,snow=event==8,fog=event==9;
    bool surface=hit<1.e4;
    vec3 up=normalize(ro);
    float altitude=(length(ro)-1.)*wxRadius;
    float rayY=dot(rd,up);
    float sunY=dot(up,sun);
    float energy=min(f.primary[id].w,2.);
    float day=smoothstep(-.105,.13,sunY)*energy;
    float light=.005+.065*f.eventData.w+day;
    vec3 origin=wxLocal(ro,4,spin);
    vec3 direction=wxLocal(rd,4,spin);
    vec3 solar=wxLocal(sun,4,spin);
    vec3 pole=normalize(origin);
    vec3 east=normalize(vec3(pole.z,0.,-pole.x)+vec3(.000001,0.,0.));
    vec3 wind=east*f.meteo.y+cross(pole,east)*f.meteo.z;
    vec3 advection=wind*(time*.001);
    float distance0=entry*wxRadius;
    float span=min((exitPoint-entry)*wxRadius,178.);
    vec3 start=(origin+entry*direction)*wxRadius;
    // One climate map lookup per ray at a representative height.
    vec3 probe=normalize(start+direction*min(.42*span,16.));
    vec2 uv=terrainUV(probe);
    vec4 climateData=textureLod(reliefMap,uv,0.);
    float sea=textureLod(environmentMap,uv,1.).g;
    float terrain=max(0.,(climateData.r*255.-128.)*.088);
    float humidity=clamp(f.meteo.w+.14*sea,.0,1.);
    float coverage=.17+.45*climateData.a+.3*humidity;
    if(storm)coverage=.94;
    if(high)coverage=.23+.39*climateData.a;
    if(dust)coverage=.025;
    if(snow)coverage=.84;
    float base=terrain+max(.69,2.8-2.05*humidity);
    float thickness=storm?6.3:(snow?3.76:4.42);
    float strike=floor(time/4.8);
    float trigger=mod(time,4.8)-.65-1.67*hash(strike+19.);
    float pulse=storm?exp(-sq(trigger/.23)):0.;
    float mu=sat(dot(rd,sun));
    float phase=.83+.087/(1.08-mu);
    vec3 beam=vec3(1.,.915,.792)*phase*(.42+.58*sat(sunY));
    vec3 ambient=vec3(.195,.258,.342)*light;
    if(storm)ambient*=.43;
    if(surface){
        // Shadow on the terrain cast by the same advected optical field.
        if(day>.02&&sunY>.0&&coverage>.21){
            vec3 shadow=(origin+direction*hit)*wxRadius+solar*((base-terrain+1.7)/max(sunY,.16))-advection;
            float density=wxCloud(shadow,.42,coverage,time,false);
            color*=1.-.68*density;
        }
        if(snow){
            float whiten=sat(.66-.084*f.meteo.x);
            vec3 ground=(origin+direction*hit)*wxRadius;
            float crust=.24+.42*wxField(ground*4.)+.22*wxField(ground*19.);
            color=mix(color,vec3(.49,.59,.65)*light*crust,whiten*.72);
        }
    }else{
        // Extinction in the clear column remains visible between cloud banks.
        float horizon=exp(-max(.0,rayY)*6.6);
        vec3 sky=mix(vec3(.043,.15,.32),vec3(.40,.57,.70),horizon);
        sky+=vec3(.64,.54,.39)*.022/(1.03-mu);
        if(storm)sky*=.26;
        float fraction=1.-exp(-span*.084*exp(-max(.0,altitude)*.075));
        color=mix(color,sky*light,fraction);
    }

    float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float trans=1.;
    vec3 scatter=vec3(0.);
    int quality=int(min(f.state.w,2u));
    int steps=5+quality*3;
    if(dust||fog)steps=5+quality;
    float windPower=sat(length(wind)/21.);
    float mist=fog?max(.77,humidity):smoothstep(.69,.99,humidity);
    float aerialRange=span;
    // Above the troposphere, focus the same budget on the actual cloud
    // interval. Thin banks otherwise occupy only one step along steep rays.
    if(high&&altitude>top){
        float b2=dot(closest,closest);
        float h0=sq(1.+base/wxRadius)-b2;
        float h1=sq(1.+(base+thickness)/wxRadius)-b2;
        if(h1<=0.)return color;
        float first=center-sqrt(h1);
        float last=h0>0.?center-sqrt(h0):center+sqrt(h1);
        start=(origin+first*direction)*wxRadius;
        aerialRange=min(178.,max(0.,min(last,exitPoint)-first)*wxRadius);
    }
    if(altitude<3. && (dust||fog))aerialRange=min(span,33.);
    for(int i=0;i<steps;i++){
        // Concentrate near-field samples toward the eye for a grazing ray.
        float begin=float(i)/float(steps);
        float end=float(i+1)/float(steps);
        float curve=altitude<3.?.78:.0;
        begin*=1.-curve+curve*begin;
        end*=1.-curve+curve*end;
        float ds=aerialRange*(end-begin);
        float t=aerialRange*mix(begin,end,.36+.28*jitter);
        vec3 p=start+direction*t;
        float h=length(p)-wxRadius;
        float height=max(.0,h-terrain);
        vec3 samplePos=p-advection;
        float z=(h-base)/thickness;
        float cloud=0.;
        if(z>.0&&z<1.&&coverage>.16&&!fog){
            cloud=wxCloud(samplePos,z,coverage,time,quality>0);
        }
        vec3 source=vec3(0.);
        float sigma=0.;
        if(cloud>.008){
            float shadow=cloud;
            if(quality>0&&day>.01){
                shadow=wxCloud(samplePos+solar*.83,z+.83*sunY/thickness,coverage,time,false);
            }
            float beamLight=day*exp(-shadow*3.7)*(.22+.78*z);
            vec3 line=ambient*(.49+.41*z)+beam*beamLight+vec3(.16,.24,.43)*pulse*(1.25-shadow);
            sigma=(high?.98:1.42)*cloud;
            source=sigma*line;
        }
        if(height<2.9&&!high){
            float dense=dust?.19+.21*windPower:fog?.82:storm?.043:snow?.055:.012;
            float inverseScale=dust?.91:fog?2.21:1.57;
            float local=exp(-height*inverseScale);
            float billow=.0;
            if(dust||fog){
                vec3 v=samplePos-advection*(dust?3.:.5);
                float eddy=wxField(v*.41);
                float gust=wxField(v*1.49+eddy);
                billow=smoothstep(.23,.76,eddy*.64+gust*.36);
                local*=.085+1.26*billow;
                if(fog)local*=.13+.87*mist*(.53+.47*sea);
                if(dust)local*=1.+.7*windPower;
            }else local*=.6+mist;
            float mass=local*dense;
            vec3 tint=dust?vec3(.52,.218,.078):storm?vec3(.125,.158,.218):vec3(.432,.537,.593);
            if(dust)tint*=.39+.71*sat(height*.48)+.41*billow;
            if(fog)tint*=.61+.58*billow;
            source+=mass*(tint*light+vec3(.1,.17,.3)*pulse);
            sigma+=mass;
        }
        if(sigma>1.e-5){
            float keep=exp(-sigma*min(ds,16.));
            scatter+=trans*(1.-keep)*source/sigma;
            trans*=keep;
            if(trans<.024)break;
        }
    }
    vec3 result=color*trans+scatter;
    if(dust){
        // Near dust strata are thinner than the kilometre-scale march.
        // Sample two extra sheets at 57 and 190 metres along the sightline.
        vec3 gust=wind*(time*.001);
        vec3 sheet=mod(origin*wxRadius,vec3(512.))-3.*gust;
        float a=wxField(36.*(sheet+.057*direction));
        float b=wxField(19.*(sheet+.19*direction));
        float streak=wxField(117.*(sheet+.057*direction+gust));
        float dustFront=smoothstep(.25,.73,.46*a+.35*b+.19*streak);
        result=mix(result,vec3(.65,.273,.089)*light,
            (.2+.31*windPower)*dustFront*smoothstep(.0,.38,span));
    }
    float range=(distance0+span);
    if(storm&&pulse>.005){
        float terrainAtEye=textureLod(reliefMap,terrainUV(pole),0.).r;
        float ground=max(.0,(terrainAtEye*255.-128.)*.088);
        result+=wxDischarge(rd,up,altitude,ground,range,strike,pulse);
    }
    if((snow||storm||dust)&&altitude-terrain<3.8){
        vec3 drift=wind;
        drift.xz=rotate2(-spin)*drift.xz;
        drift.yz=mat2(.917482,-.397777,.397777,.917482)*drift.yz;
        float drops=wxPrecip(rd,up,drift,time,range*1000.,snow,dust);
        vec3 particle=snow?vec3(.63,.73,.86):dust?vec3(.28,.171,.082):vec3(.134,.198,.28);
        result+=drops*particle*(light+.19+pulse*.28);
    }
    return result;
}
