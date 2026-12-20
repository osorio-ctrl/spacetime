// A finite stellar disc casts a penumbra around any intervening sphere.
// Shadow rays are evaluated only at surface hits, in camera-relative space.
float sunlight(uint body,vec3 point){
    if (f.state.x==2u||body==0u) return 1.;
    vec3 path=f.obj[0].pos.xyz-point;
    float dist=length(path);
    vec3 dir=path/max(dist,1.e-26);
    float power=1.;
    for(uint j=1u;j<f.counts.w;j++){
        if(j==body)continue;
        vec3 d=f.obj[j].pos.xyz-point;
        float t=dot(d,dir);
        if(t<=0.||t>=dist)continue;
        float r=f.obj[j].pos.w;
        float pen=max(1.e-13,f.obj[0].pos.w*t/dist);
        float separation=length(d-dir*t);
        power*=1.-sq(min(1.,r/pen))*(1.-smoothstep(abs(r-pen),r+pen,separation));
    }
    return power;
}
vec3 thermalRock(vec3 n,vec3 ray,vec3 sun,vec3 direct,vec3 diffuse,
                 vec3 tex, float temp, uint id) {
    float side=max(0.,dot(sun,n));
    float rim=pow(1.-sat(-dot(n,ray)),3.);
    float age=f.eventData.x;
    float night=f.eventData.w;
    float hill=fbm(tex*5.3);
    float grit=fbm(tex*83.+hill*6.);
    float ridge=abs(fbm(tex*21.+hill*3.)-.48);
    // Domain-warped ridges trace cracks through the surrounding crust.
    float fissure=abs(fbm(tex*6.7+2.4*hill+grit*.22)-.5);
    float fracture=(1.-smoothstep(.002,.039,fissure))*(.4+.6*grit)
                  +.24*(1.-smoothstep(.001,.036,ridge));
    float detail=(.22+1.4*grit)*(.33+.76*hill);
    vec3 basalt=mix(vec3(.072,.048,.037),vec3(.24,.21,.18),hill);
    vec3 albedo=basalt*detail;
    vec3 radiant=vec3(0.);
    if(f.state.x==10u){
        // The global equilibrium has thermal inertia. Local irradiation
        // shifts the phase boundary and exposes ice in topographic basins.
        float local=temp*(.82+.42*side)+27.*(hill-.45);
        float ice=1.-smoothstep(248.,283.,local+25.*(grit-.5));
        float hot=smoothstep(405.,665.,local);
        vec3 frost=mix(vec3(.14,.31,.46),vec3(.88,.96,1.),hill)*(.57+.7*grit);
        albedo=mix(albedo,frost*(1.-.46*fracture),ice);
        // Schematic emissive oxidation fronts, not Planck radiometry.
        float flare=fbm(tex*14.+vec3(0.,-f.screen.z*.53,0.));
        albedo*=mix(vec3(1.),vec3(.18,.038,.013),hot);
        float veins=hot*(.12+fracture*2.7*flare+smoothstep(.51,.74,flare)*.56);
        radiant+=vec3(1.,.084,.009)*veins+vec3(1.,.47,.038)*sq(veins);
        radiant+=rim*(ice*vec3(.025,.13,.26)+hot*vec3(.72,.095,.017))*(.2+.8*side);
    }else if(age>=0.){
        float heat=smoothstep(480.,1750.,temp);
        if(id==1u){
            float blast=clamp(sqrt(f.eventData.y*3.6),.24,1.3);
            float d=length(n-f.impact.xyz);
            float size=.29+.57*blast;
            float edge=d/size+.44*(hill-.5)+.13*(grit-.5);
            float basin=1.-smoothstep(.23,.69,edge);
            float crater=exp(-sq((edge-.59)*13.));
            albedo*=1.-.63*basin+.6*crater;
            float flow=fbm(tex*8.+vec3(age*.16,-age*.32,hill*2.));
            float cooled=edge+.6*flow+.38*grit+age/(5.+8.*blast);
            float melt=1.-smoothstep(.65,1.23,cooled);
            float crack=fracture*exp(-.64*edge*edge)*exp(-age/(3.+7.*blast));
            float shock=exp(-15.*abs(d-1.32*age))*exp(-age*1.45);
            float ember=melt*(.51+flow)+crack*(.35+grit+heat)+.3*shock;
            radiant+=vec3(1.,.144,.012)*ember*2.2+vec3(1.,.61,.13)*ember*ember*1.68;
            radiant+=vec3(1.,.68,.34)*blast*exp(-d*d*5.-age*4.)*8.;
            radiant+=vec3(.69,.15,.044)*heat*fracture;
        }else{
            radiant+=vec3(1.,.23,.041)*heat*(.23+.9*fracture+grit*.28);
        }
    }
    vec3 sensing=night*vec3(.31,.94,.85)*(.22+.78*max(0.,-dot(n,ray)));
    return albedo*(direct+diffuse+sensing)+radiant;
}
vec3 impactGlare(vec3 color,vec3 ray,float nearest){
    float age=f.eventData.x;
    if(age<0.||age>5.)return color;
    vec3 origin=f.obj[1].pos.xyz+f.impact.xyz*f.obj[1].pos.w*1.015;
    float depth=dot(origin,ray);
    if(depth<=0.||nearest<depth-.2)return color;
    float d=length(origin-ray*depth);
    float blast=clamp(sqrt(f.eventData.y*3.6),.24,1.3);
    float flash=exp(-age*5.)*8.*blast;
    float plume=exp(-1.2*age-2.2*d)*blast;
    return color+vec3(1.,.64,.29)*flash/(1.+sq(d*4.))+vec3(1.,.21,.038)*plume;
}

// Tangential lines through a thin incandescent vapor layer are longer.
// Vary its height on the rotating limb and bias it toward the illuminated side.
vec3 ablatingLimb(vec3 local,vec3 sun,float temp){
    float r=length(local);
    vec3 d=local/max(1.e-6,r);
    float side=sat(.39+.75*dot(d,sun));
    float hot=smoothstep(395.,595.,temp)*side;
    if(hot<=0.)return vec3(0.);
    float h=fbm(d*12.-f.screen.z*vec3(0.,1.63,0.));
    float wisps=fbm(d*37.+2.*h+vec3(1.,-3.*f.screen.z,0.));
    float height=max(0.,r-1.)/(.016+.16*h*h);
    return vec3(1.,.198,.022)*hot*(.18+2.5*wisps)*exp(-height*1.94);
}
