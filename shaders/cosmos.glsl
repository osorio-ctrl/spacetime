// All distances supplied to this module are comoving parsecs. The density
// ridges are visual hypotheses and remain separate from catalogue objects.
// Shared by the fullscreen integrator and the tracer compute pass.
float universeDistance() {
    return max(length(f.eye.xyz),.75*f.focus.w);
}
float structureLevel(float pc) {
    return clamp(log(max(1.,pc/1.48e6))/log(5.5),0.,5.);
}
float structureRadius(float level) { return 1.86e6*pow(5.5,level); }
float structureBlend(float level) { return smoothstep(.07,.79,fract(level)); }
vec3 webPhase(float level) { return vec3(1.29,2.71,4.13)*level+vec3(.6,-.8,1.4); }

// The intersection of two smooth random-wave sheets defines a filament.
// A third field modulates line density, producing bright knots and voids.
vec3 webField(vec3 p) {
    vec3 q=.71*p.zxy+.34*p.yzx;
    vec3 a=sin(p), b=cos(q);
    return vec3(a.x+.78*b.x+.54*a.y,
                a.z+.71*b.y-.62*b.z,
                b.y+.72*a.y+.41*b.x);
}

#ifdef COSMOS_COMPUTE
vec3 convergeWeb(vec3 q) {
    // Damped least-squares projection onto the same two sheets as the
    // volume below. Angular derivatives are analytic in the local cell.
    vec3 y=.71*q.zxy+.34*q.yzx;
    vec3 s=sin(q), c=cos(q), t=sin(y), b=cos(y);
    float u=s.x+.78*b.x+.54*s.y;
    float v=s.z+.71*b.y-.62*b.z;
    vec3 gu=vec3(c.x,.54*c.y-.2652*t.x,-.5538*t.x);
    vec3 gv=vec3(-.5041*t.y+.2108*t.z,.4402*t.z,c.z-.2414*t.y);
    float uu=.14+dot(gu,gu),uv=dot(gu,gv),vv=.14+dot(gv,gv);
    vec3 stepTo=((u*vv-v*uv)*gu+(v*uu-u*uv)*gv)/(uu*vv-uv*uv);
    return q-stepTo*min(.93,.92*inversesqrt(.001+dot(stepTo,stepTo)));
}

Particle webTracer(uint id,vec3 u,vec3 w) {
    float distancePC=universeDistance();
    float lod=structureLevel(distancePC);
    float blend=structureBlend(lod);
    float lower=floor(lod);
    // Deterministic thinning gives each incoming level its own stable set.
    float rank=uniformSample(id+190213u);
    bool upper=rank<blend;
    float level=lower+(upper?1.:0.);
    float edge=clamp(.6*min(rank,1.-rank),.00001,.054);
    float gain=smoothstep(0.,edge,abs(rank-blend));
    float extent=structureRadius(level);
    vec3 seed=fract(u+vec3(.321,.434,.771)*level);
    vec3 x=shell(seed.x,seed.y)*pow(seed.z,.333333);
    vec3 phase=webPhase(level);
    vec3 q=x*12.+phase;
    int steps=w.x<.13 ? 1 : 4;
    for(int i=0;i<steps;i++)q=convergeWeb(q);
    q+=shell(w.y,w.z)*(.015+.31*w.x*w.x);
    vec3 fieldValue=webField(q);
    x=(q-phase)/12.;
    float radius=length(x);
    float density=exp(-1.43*dot(fieldValue.xy,fieldValue.xy));
    float cluster=exp(-2.7*fieldValue.z*fieldValue.z);
    float presence=smoothstep(6.e4,2.8e5,distancePC)*(.39+.61*smoothstep(1.e6,4.e6,distancePC))*(1.-smoothstep(7.8e9,1.39e10,distancePC));
    float weight=presence*gain*(1.-smoothstep(.78,1.07,radius));
    vec3 color=mix(vec3(.39,.48,1.),vec3(1.,.79,.44),.11+.89*cluster*cluster);
    color*=.27+.83*density+.75*cluster;
    // Negative tag denotes this procedural level; no source IDs are assigned.
    return Particle(vec4(x*extent,-1.-level),vec4(color,weight));
}
#else
#include "stellar_volume.glsl"
// Integrate along finite sight lines. Each segment finds the closest point
// in sheet coordinates, reducing aliasing even when a filament is subpixel.
vec3 webLight(vec3 d,float level,float pixel) {
    vec3 eye=f.eye.xyz/structureRadius(level);
    float centre=-dot(eye,d);
    vec3 offset=eye+d*centre;
    float delta=1.14-dot(offset,offset);
    if(delta<=0.)return vec3(0.);
    float edge=sqrt(delta);
    float start=max(.004,centre-edge), stop=centre+edge;
    if(stop<=start)return vec3(0.);
    int samples=10+5*int(f.state.w);
    float ds=(stop-start)/float(samples);
    vec3 shift=webPhase(level);
    vec3 p=eye+start*d;
    vec3 a=webField(12.*p+shift);
    vec3 sum=vec3(0.);
    float beam=pixel*max(1.,centre)*12.;
    for(int i=0;i<samples;i++) {
        vec3 next=p+(ds*d);
        vec3 b=webField(12.*next+shift);
        vec2 dv=b.xy-a.xy;
        float slope2=dot(dv,dv);
        float k=clamp(-dot(a.xy,dv)/max(.00001,slope2),0.,1.);
        vec3 f0=mix(a,b,k);
        vec3 mid=mix(p,next,k);
        float envelope=1.-smoothstep(.61,1.12,dot(mid,mid));
        float z=dot(f0.xy,f0.xy)+beam*beam;
        float fil=exp(-11.*z);
        float strand=fil*fil*fil;
        float cluster=exp(-2.7*f0.z*f0.z);
        float chord=ds*inversesqrt(.049+slope2);
        // Cool intercluster gas. Warmth is restricted to the densest knots.
        float knots=cluster*cluster*strand;
        vec3 tint=mix(vec3(.033,.039,.156),vec3(.69,.51,.25),knots*knots);
        if(fil>.005){
            float mottling=noise3(mid*69.+shift);
            tint*=.27+1.98*sq(mottling+.13);
            tint+=vec3(.096,.098,.23)*mottling*strand;
        }
        sum+=tint*chord*envelope*(.14*exp(-1.43*z)+fil*.79+strand*(1.07+1.41*cluster));
        p=next;
        a=b;
    }
    return sum;
}

vec3 projectedGalaxy(vec3 d,vec3 centre,float radius,float pixel) {
    vec3 q=centre-f.eye.xyz;
    float t=dot(q,d);
    if(t<=0.)return vec3(0.);
    float width=max(pixel*t*1.12,radius);
    vec3 offset=(q-d*t)/width;
    float r2=dot(offset,offset);
    if(r2>12.)return vec3(0.);
    float core=exp(-24.*r2);
    return (vec3(.77,.60,.41)*core+vec3(.071,.112,.20)*exp(-1.3*r2))
           *min(1.,radius/width);
}

vec3 localGroup(vec3 d,float pixel,float pc) {
    const vec3 centre=vec3(-.05465714,-.09771613,.99371231)*8277.;
    vec3 glow=projectedGalaxy(d,centre,14600.,pixel)*smoothstep(6.e4,2.4e5,pc);
    if(pc<1.8e5) {
        const vec3 pole=vec3(-.86766615,.49714719,.0003516);
        // The close nebula pass supplies a denser local population and
        // transmits at most a few percent of this distant stellar layer.
        float foreground=1.-smoothstep(.67,.968,f.nebula.z);
        if(pc<9.e4&&foreground>.001){
            mat3 basis=transpose(mat3(centre/8277.,pole,cross(pole,centre/8277.)));
            vec3 local=basis*((f.eye.xyz-centre)/15800.);
            glow+=.63*foreground*volumeStars(local,normalize(basis*d),pixel,19,0.,int(f.state.w),.17)
                    *(1.-smoothstep(5.e4,9.e4,pc));
        }
        float denom=dot(d,pole);
        if(abs(denom)>.05) {
            float depth=dot(centre-f.eye.xyz,pole)/denom;
            vec3 x=(f.eye.xyz-centre+d*depth)/16000.;
            float r=length(x);
            if(depth>0. && r<1.09) {
                float base=noise3(x*14.);
                float grain=noise3(x*32.+base*2.)+.48*noise3(x*103.+base*5.);
                float lanes=noise3(x*241.+grain*1.3);
                vec2 q=vec2(dot(x,centre/8277.),dot(x,normalize(cross(pole,centre))));
                float theta=4.18*log(max(.01,2.*r))+.33*(base-.5);
                vec2 arm=mat2(cos(theta),-sin(theta),sin(theta),cos(theta))*q;
                float ridge=min(abs(arm.x),abs(arm.y))+.145*(grain-.72);
                float trail=exp(-ridge*ridge*84.);
                float extinction=smoothstep(.28,.83,lanes+.13*grain);
                vec3 dust=vec3(.155,.169,.263)*trail*exp(-1.35*r)*(.17+1.75*extinction);
                dust+=vec3(.037,.042,.088)*exp(-21.*ridge*ridge)*grain;
                dust+=vec3(.32,.14,.23)*trail*smoothstep(.81,1.09,lanes*grain);
                vec3 core=vec3(.32,.33,.44)*exp(-21.*r*r);
                glow+=(dust+core)*grain*(1.-smoothstep(.62,1.09,r))
                       *smoothstep(.05,.32,abs(denom))*smoothstep(2.e3,2.e4,depth)
                       *(1.-smoothstep(6.e4,1.8e5,pc));
            }
        }
    }
    for(uint i=0u; i<min(f.counts.w,8u);++i) {
        if(f.obj[i].info.x!=20.) continue;
        vec4 body=f.obj[i].pos;
        float resolved=length(body.xyz)/max(1.,body.w);
        glow+=smoothstep(15.,68.,resolved)*projectedGalaxy(d,body.xyz+f.eye.xyz,body.w,pixel);
    }
    return glow;
}

// Stylised photon decoupling, not observed sky pixels. The comoving shell
// has an exaggerated radial extent so its depth is visible during flight.
// Emit correlated hot/cold fluctuations, independent of the foreground stars.
vec3 scatteringLayer(vec3 eye,vec3 d,float a,float b,float pixel) {
    float begin=max(0.,a);
    if(b<=begin)return vec3(0.);
    int n=3+int(f.state.w);
    float ds=(b-begin)/float(n);
    float depth=0.;
    vec3 color=vec3(0.);
    for(int i=0;i<n;++i){
        float t=begin+(float(i)+.5)*ds;
        vec3 p=eye+d*t;
        float width=(length(p)-1.)*158.;
        float visibility=exp(-.5*width*width);
        float low=noise3(p*18.+vec3(3.,1.,4.))-.5;
        float mid=noise3(p*57.+low*1.73)-.5;
        float high=(noise3(p*133.+mid)-.5)*(1.-smoothstep(.27,.93,pixel*t*133.));
        float fluctuation=low*.97+mid*1.26+high*.78;
        float u=smoothstep(-.42,.42,fluctuation);
        vec3 cold=vec3(.009,.045,.133);
        vec3 warm=vec3(.245,.109,.043);
        vec3 neutral=vec3(.041,.069,.096);
        vec3 tint=mix(mix(cold,neutral,smoothstep(0.,.52,u)),warm,smoothstep(.42,1.,u));
        tint*=.77+.62*smoothstep(.08,.71,abs(fluctuation));
        float optical=visibility*ds*67.;
        color+=exp(-depth)*tint*(1.-exp(-optical));
        depth+=optical;
    }
    return color;
}

// Artistic, softened Einstein lens centred on the distant observer's
// line to the origin. Deflect only background photons, never catalogue
// geometry, picking rays or grid vertices. Angles are in radians.
vec3 lastScatter(vec3 d,float pixel) {
    vec3 eye=f.eye.xyz/1.388e10;
    vec3 axis=-normalize(eye);
    vec3 transverse=d-axis*dot(d,axis);
    float angle=length(transverse);
    float strength=smoothstep(.39,.98,length(eye))*smoothstep(.82,.95,dot(d,axis));
    float deflection=strength*.0138/(.0052+angle*angle);
    d=normalize(d-transverse*deflection);
    float arc=strength*exp(-sq((angle-.096)/.015));
    float at=-dot(eye,d);
    vec3 off=eye+at*d;
    float r2=dot(off,off);
    if(r2>=1.018*1.018)return vec3(0.);
    float edge=sqrt(1.018*1.018-r2);
    float inner=sqrt(max(0.,.982*.982-r2));
    vec3 nearSide=scatteringLayer(eye,d,at-edge,at-inner,pixel);
    vec3 farSide=scatteringLayer(eye,d,at+inner,at+edge,pixel);
    // A camera crossing the layer begins seeing two chords. Ease in
    // the near contribution to avoid a sudden doubling of the luminance.
    float mixDepth=smoothstep(.978,1.084,length(eye));
    return mix(farSide,nearSide,.40*mixDepth)*(1.+.27*arc);
}

vec3 cosmos(vec3 d,float pixel) {
    float pc=universeDistance();
    float bulk=smoothstep(2.6e5,4.6e6,pc);
    float early=smoothstep(2.9e9,1.38e10,pc);
    float interstellar=1.-smoothstep(6.e4,3.e5,pc);
    vec3 glow=vec3(0.);
    if(interstellar>.001) {
        float plane=dot(d,vec3(-.86766615,.49714719,.0003516));
        float haze=exp(-plane*plane*37.);
        glow+=interstellar*(grains(d,397.,pixel)*(.22+.86*haze)
                            +grains(d,213.,pixel)*.19);
    }
    if(pc<1.2e8) glow+=localGroup(d,pixel,pc)*(1.-smoothstep(4.e7,1.2e8,pc));
    if(bulk>.001 && early<.998) {
        float lod=structureLevel(pc);
        float blend=structureBlend(lod);
        vec3 gas=vec3(0.);
        if(blend<.999)gas+=(1.-blend)*webLight(d,floor(lod),pixel);
        if(blend>.001)gas+=blend*webLight(d,floor(lod)+1.,pixel);
        glow+=gas*bulk*.64*(1.-early);
    }
    if(early>.001)glow+=lastScatter(d,pixel)*early;
    return glow;
}
#endif
