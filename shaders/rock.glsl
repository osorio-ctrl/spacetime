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
// A surface scar survives after the luminous phase. Distances are chord
// lengths on the unit sphere, so the same mask also works across UV seams.
void impactScar(vec3 n, vec3 sun, vec4 scar, float age, float peak,
                float hill, float grit, float fracture, float flow,
                inout vec3 albedo, inout vec3 radiant) {
    if (age<0. || scar.w<=0.) return;
    vec3 delta=n-scar.xyz;
    float d2=dot(delta,delta);
    if (d2>sq(1.85*scar.w)) return;
    float r=sqrt(d2)/scar.w;
    float edge=r*(1.+.30*(hill-.5)+.14*(grit-.5));
    float bowl=1.-smoothstep(.57,.97,edge);
    float rim=exp(-sq((edge-.99)*10.));
    float ejecta=smoothstep(1.,1.14,edge)*(1.-smoothstep(1.15,1.62,edge));
    float slope=dot(delta,sun)/max(scar.w,.0001);
    // Dark glass floor, raised sun-facing lip and a dust apron. These affect
    // reflectance only: the unlit side can become truly dark after cooling.
    albedo*=clamp(1.-.72*bowl+rim*(1.08-.68*slope)+ejecta*(grit-.32),.18,3.);
    float heat=sat(peak);
    float tau=.42+4.9*scar.w+1.6*heat;
    float glow=heat*exp(-age/tau);
    if (glow<.0003) return;
    // The moving melt front retreats towards the centre, leaving irregular
    // hot fissures under the cooled surface. Limit every local contribution.
    float reach=1.-smoothstep(1.03,1.75,r);
    float crust=edge+.48*(flow-.5)+.31*(grit-.5)+.4*age/tau;
    float pool=1.-smoothstep(.26,.96,crust);
    float veins=fracture*(1.-smoothstep(.52,1.62,edge))*(.28+1.21*flow);
    float lava=reach*glow*(pool*(.53+1.1*flow)+veins);
    float ring=exp(-sq((r-age*2.8)*10.))*exp(-age*3.)*reach;
    radiant+=vec3(1.,.10,.012)*lava*1.68+vec3(1.,.69,.23)*sq(lava)*1.52;
    radiant+=vec3(1.,.42,.094)*heat*ring*.76;
}
vec3 thermalRock(vec3 n,vec3 ray,vec3 sun,vec3 direct,vec3 diffuse,
                 vec3 tex, float temp, uint id,vec3 surfaceColor) {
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
    // Procedural material studies in the collision experiments.
    if(id==1u){
        if(f.state.x==6u) basalt=mix(vec3(.042,.035,.03),vec3(.245,.162,.108),hill);
        if(f.state.x==11u) basalt=mix(vec3(.126,.101,.080),vec3(.45,.375,.281),hill);
        if(f.state.x==12u) basalt=mix(vec3(.051,.066,.077),vec3(.235,.26,.283),hill);
    }
    vec3 albedo=f.surface[id].w>0.?surfaceColor:basalt*detail;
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
    }else if(id==1u){
        // Heat averaged over the planet was cooled by the CPU already.
        // Only severe disruption makes distant cracks incandescent.
        float bulk=smoothstep(.34,.88,f.damage.y);
        radiant+=bulk*vec3(.82,.129,.024)*fracture*(.37+.86*grit);
        if(age>=0. || f.damage.w>0.){
            float flow=fbm(tex*8.+vec3(f.screen.z*.16,-f.screen.z*.32,hill*2.));
            int count=clamp(int(f.damage.w),0,8);
            for(int j=0;j<count;j++) {
                impactScar(n,sun,f.scars[j],f.scarAge[j].x,f.scarAge[j].y,
                           hill,grit,fracture,flow,albedo,radiant);
            }
            impactScar(n,sun,vec4(f.impact.xyz,f.damage.z),age,f.damage.x,
                       hill,grit,fracture,flow,albedo,radiant);
        }
    }else if(age>=0.){
        // Fragment temperatures come from the individual bodies.
        float heat=smoothstep(640.,1900.,temp);
        radiant+=vec3(1.,.165,.019)*heat*(.19+1.1*fracture+grit*.28)
                +vec3(.6,.39,.13)*sq(heat)*fracture;
    }
    vec3 sensing=night*vec3(.31,.94,.85)*(.22+.78*max(0.,-dot(n,ray)));
    return albedo*(direct+diffuse+sensing)+radiant;
}
vec3 impactGlare(vec3 color,vec3 ray,float nearest){
    float age=f.eventData.x;
    if(age<0. || age>3. || f.damage.z<=0. || f.damage.x<=0.)return color;
    float radius=f.obj[1].pos.w;
    float size=max(radius*f.damage.z,.0001);
    vec3 origin=f.obj[1].pos.xyz+f.impact.xyz*(radius+.035*size);
    float depth=dot(origin,ray);
    if(depth<=0. || nearest<depth-.36*size)return color;
    float front=smoothstep(-.11,.16,dot(f.impact.xyz,-ray));
    float d=length(origin-ray*depth)/size;
    float peak=sat(f.damage.x);
    float flash=exp(-age*(7.-2.8*peak))*7.5*peak/(1.+sq(d*3.4));
    float plume=exp(-age*(3.2-1.6*peak)-2.4*d)*peak;
    float bound=front*(1.-smoothstep(.84,1.82,d));
    return color+bound*(vec3(1.,.73,.40)*flash+vec3(1.,.25,.042)*plume);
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
