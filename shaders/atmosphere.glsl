// Gas giants. All optical path lengths below are in units of the host radius.
// The high layers fade continuously. Only material in FRONT of the projectile
// contributes to its extinction. There is no stopping surface at the 1 bar level.
vec3 belts(vec3 p,int kind,float warp,float turbulence){
    float y=p.y+.061*warp+.037*(turbulence-.48);
    float stripe=.48+.29*sin(y*38.+.6*sin(y*75.))+.11*sin(y*77.)+.08*cos(157.*y);
    float strand=.055*sin(y*427.+warp*6.);
    float blend=sat(stripe+strand+(.5-turbulence)*.23);
    if(kind==6){
        vec3 c=mix(vec3(.25,.114,.058),vec3(.92,.82,.68),blend);
        // Recirculating eddy at southern mid-latitudes.
        vec2 storm=(p.xy-vec2(.34,-.34))*vec2(5.4,10.5);
        float edge=length(storm)+.14*warp;
        float mask=smoothstep(.0,.35,p.z)*(1.-smoothstep(.74,1.16,edge));
        return mix(c,mix(vec3(.32,.065,.029),vec3(.80,.38,.19),sat(turbulence+.22*cos(18.*edge+warp*5.))),mask);
    }
    if(kind==7)return mix(vec3(.46,.34,.18),vec3(.93,.79,.53),blend);
    if(kind==8)return mix(vec3(.16,.43,.46),vec3(.34,.72,.75),.34+.5*blend);
    return mix(vec3(.034,.086,.23),vec3(.19,.37,.64),blend);
}

vec3 gasColumn(uint id,vec3 ray,vec3 behind,float limit,out float opacity){
    vec4 body=f.obj[id].pos;
    vec3 eye=-body.xyz/body.w;
    float closest=-dot(ray,eye);
    vec3 mid=eye+ray*closest;
    float b2=dot(mid,mid);
    bool entry=f.state.x==21u;
    int kind=int(f.obj[id].info.x+.5);
    float h=entry?(kind==7?.031:kind==8?.027:kind==9?.026:.028):.012;
    float outer=1.+h*5.6;
    opacity=0.;
    if(b2>=sq(outer))return behind;
    float extent=sqrt(sq(outer)-b2);
    float begin=max(-closest,-extent);
    float stop=min(extent,limit/body.w-closest);
    float bottom=sq(1.-3.3*h)-b2;
    if(bottom>0.&&closest>0.)stop=min(stop,-sqrt(bottom));
    if(length(eye)<1.-3.3*h){
        opacity=1.;
        return vec3(.012,.009,.007);
    }
    if(begin>=stop)return behind;

    vec3 pole=entry?vec3(0.,1.,0.):ringPole(kind);
    vec3 east=normalize(cross(pole,vec3(0.,0.,1.)));
    vec3 front=cross(east,pole);
    mat3 toLocal=transpose(f.poles[id].w!=0.?bodyFrame(id):mat3(east,pole,front));
    float spin=f.obj[id].info.z;
    vec3 sun=f.primary[id].xyz;
    float flux=f.primary[id].w;
    float time=f.state.x==1u?mod(f.screen.z,20.)*1.87:f.screen.z;
    if(f.state.x==1u&&f.rings.x==float(id))
        flux=mix(flux,pow(max(.0001,flux),.22),f.rings.w);
    if(f.state.x==3u)flux*=.1+.9*ignition();
    int steps=entry?9+int(f.state.w)*4:6+int(f.state.w)*2;
    float ds=(stop-begin)/float(steps);
    float noisePhase=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float trans=1.;
    vec3 light=vec3(0.);
    vec3 impact=f.obj[1].pos.xyz-body.xyz;
    vec3 h0=f.wake[0].xyz;
    int n=int(f.gas.w);
    // Broad phase in the plane normal to the ray. Only the disturbed region
    // needs the more expensive heat field and radial expansion calculation.
    vec3 q=h0-mid;
    float distanceToPlume=length(q-ray*dot(q,ray));
    bool nearby=entry&&n>0&&distanceToPlume<.76;
    float heating=0.;
    if(nearby)for(int j=0;j<n;j++)heating=max(heating,f.wake[j].w);
    float speed=entry?f.gas.y:0.;
    for(int i=0;i<steps;i++){
        float t=begin+(float(i)+.34+.32*noisePhase)*ds;
        vec3 p=mid+ray*t;
        float r=length(p);
        vec3 normal=p/max(.0001,r);
        vec3 local=toLocal*normal;
        float lat=local.y;
        local.xz=rotate2(spin+.021*sin(36.*lat)*sin(time*.32))*local.xz;
        vec3 cell=local*vec3(10.,24.,10.);
        float curl=noise3(cell+vec3(0.,.04*time,0.))-.5;
        curl+=.25*(noise3(local*66.+curl)-.5);
        vec3 eddy=cell*2.1+vec3(2.*curl,curl,.24*time);
        float turbulence=.7*noise3(eddy)+.3*noise3(eddy*3.25);
        float bandHeight=sin(38.*lat+curl);
        float excess=clamp((1.-r)/h,-7.,4.);
        float density=exp(excess+1.4*(turbulence-.5)+.33*bandHeight+.5*curl);
        float mu=dot(sun,normal);
        float day=smoothstep(-.21,.19,mu)*(.16+.84*max(0.,mu));
        if(f.state.x==1u&&abs(dot(sun,pole))>1.e-5){
            float d=-dot(p,pole)/dot(sun,pole);
            if(d>0.)day*=1.-ringOpacity(kind,length(p+sun*d));
        }
        vec3 shade=belts(local,kind,curl,turbulence)*(.61+.68*turbulence);
        vec3 scatter=shade*(vec3(1.,.957,.913)*flux*day+vec3(.18,.56,.53)*f.eventData.w);
        scatter+=vec3(.072,.15,.27)*flux*exp(-5.*abs(mu))*exp(-2.*abs(dot(normal,ray)));
        if(nearby){
            float dist=length(p-impact);
            float thermal=0., dust=0.;
            float distortion=.55+.9*noise3(p*38.+vec3(.8*time,-.31*time,0.));
            // Sum radial kernels along actual energy deposits. Older knots
            // are advected in the zonal wind, broaden, cool and become hazy.
            for(int j=0;j<n;j+=2){
                vec4 knot=f.wake[j];
                float hot=knot.w;
                float span=float(j)/max(float(n-1),1.);
                float cooled=1.-heating;
                // Displacement and entrainment: a turbulent puff of gas rises
                // beyond the luminous core while the trail shears horizontally.
                vec3 center=knot.xyz;

                float plume=smoothstep(.0,.38,1.-f.gas.z);
                // Entrainment follows the slanted entry path just above the
                // main cloud deck. Subsurface heat rises and spreads.
                float rise=clamp((length(center)-1.)+.04+.125*cooled, .008,.104);
                vec3 back=normalize(f.wake[max(n-1,0)].xyz-f.wake[0].xyz+vec3(1.e-6));
                center=normalize(center+back*span*.18*plume)*(mix(length(center),1.+rise,plume));
                center.xz=rotate2(-.24*cooled*plume)*center.xz;
                float width=(.044+.054*cooled)*(1.15-.47*span);
                vec3 diff=p-center;
                float falloff=exp(-dot(diff,diff)*distortion/sq(width));
                float wake=max(hot,heating*(1.-.55*span));
                thermal+=wake*falloff;
                dust+=sqrt(wake)*falloff*plume;
            }
            thermal=min(thermal,2.);
            float wisps=noise3(57.*p+vec3(.83*time,-.91*time,1.)+2.*curl);
            float billow=thermal*(.43+wisps)+.35*dust;
            float opaque=smoothstep(.01,.94,billow);
            density=density*(1.-.60*opaque)+billow*1.32;
            float irradiance=speed*exp(-sq(dist/.245))/(.016+sq(dist))*distortion;
            scatter=mix(scatter,vec3(.034,.024,.022)*(.36+1.54*wisps),opaque);
            scatter+=shade*vec3(.095,.035,.015)*irradiance;
            vec3 glow=vec3(1.,.28,.056)*thermal*(.18+.65*wisps)*heating;
            glow+=vec3(.39,.46,.52)*dust*(.075+.45*wisps)*(.31+day);
            scatter+=glow+vec3(1.,.72,.37)*speed*exp(-sq(dist/.086))*5.3;
        }
        float a=1.-exp(-.76*density*ds/h);
        light+=trans*a*scatter;
        trans*=1.-a;
        if(trans<.003)break;
    }
    opacity=1.-trans;
    return light+trans*behind;
}
