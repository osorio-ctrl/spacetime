// Lagrangian cloudlets in planet-centred units. xyz position / heat,
// xyz velocity / visibility. The carrier flow is prescribed, with a local
// thermal perturbation driven by the actual sampled trajectory of the rock.
vec3 gasCurl(vec3 x,float t) {
    // Analytic curl of a three-wave vector potential. The two spatial
    // frequencies keep adjacent wisps moving coherently.
    vec3 q=x*17.+vec3(.44,-.37,.52)*t;
    vec3 a=sin(q), b=cos(q);
    vec3 curl=b.yzx*b.zxy+a.zxy*a.yzx;
    return curl+.37*sin(q.yzx*2.6+q.zxy*1.22);
}
float wakeHeat(vec3 x) {
    float heat=0.;
    int count=clamp(int(f.gas.w),0,16);
    for(int j=0;j<count;j++) {
        vec3 d=x-f.wake[j].xyz;
        float inv=1./(1.+245.*dot(d,d));
        heat=max(heat,f.wake[j].w*inv*inv);
    }
    return min(heat,1.);
}

Particle gasCloud(uint id,vec3 u,vec3 w,float dt) {
    bool entry=f.state.x==21u;
    bool steam=entry && (id&3u)==0u;
    vec3 pole=entry?vec3(0.,1.,0.):ringPole(6);
    float time=f.screen.z;
    Particle a=p[id];
    if(f.state.y!=0u || a.vL.w<=0.) {
        if(steam) {
            int count=clamp(int(f.gas.w),0,16);
            if(count==0 || dt<=0.)return inactiveGrain();
            // Emit in staggered cohorts. A single deposition spike cannot
            // produce a sheet of identical, synchronised particles.
            if(fract(time*2.4+u.x)>dt*2.4)return inactiveGrain();
            float k=float(count-1)*w.x*w.x;
            int j=int(k);
            vec4 source=mix(f.wake[j],f.wake[min(j+1,count-1)],fract(k));
            float heat=clamp(source.w+.16*f.gas.y,0.,1.);
            if(heat<.03 || length(source.xyz)<.78 || length(source.xyz)>1.20)
                return inactiveGrain();
            vec3 outward=normalize(source.xyz);
            vec3 d=shell(w.y,w.z);
            vec3 x=outward*clamp(length(source.xyz),.996,1.094)+d*(.006+.020*u.z);
            a=Particle(vec4(x,heat),vec4(d*.051+outward*.042,1.));
        } else {
            vec3 x=shell(u.x,u.y)*(1.+.052*u.z*u.z);
            a=Particle(vec4(x,0.),vec4(.036*cross(pole,x),1.));
        }
    }
    if(dt<=0.)return a;
    vec3 x=a.xT.xyz,v=a.vL.xyz;
    float T=a.xT.w;
    float life=a.vL.w;
    int steps=clamp(int(ceil(dt*24.)),1,8);
    float h=dt/float(steps);
    float absorbed=entry?wakeHeat(x):0.;
    for(int j=0;j<steps;j++) {
        float r=length(x);
        vec3 n=x/r;
        float lat=dot(n,pole);
        float clock=time-dt+h*float(j);
        vec3 curl=gasCurl(x,clock);
        vec3 swirl=curl-dot(curl,n)*n;
        float jet=.036+.016*sin(27.*lat+.9*sin(14.*lat));
        vec3 flow=jet*cross(pole,x)+(.005+.037*T)*swirl;
        // Thermal lift and relaxation toward an equilibrium pressure level.
        float altitude=1.004+.033*u.z*u.z+.007*dot(curl,n);
        float lift=steam?.088*T:.045*T;
        flow+=n*(lift+(altitude-r)*(steam?.47:1.15));
        v=mix(v,flow,1.-exp(-h*(steam?2.1:4.4)));
        x+=h*v;
        T=mix(T,absorbed,1.-exp(-h*(absorbed>T?6.:.97)));
        if(steam)life-=h*(.38+.2*u.y);
    }
    if(life<=0.)return inactiveGrain();
    return Particle(vec4(x,T),vec4(v,life));
}

// The ephemeris clock can jump by days, so use a direct angular phase for
// the smaller tracer set in the Solar System. The ring population is unchanged.
Particle giantWeather(vec3 u,vec3 w) {
    Object host=f.obj[uint(f.rings.x)];
    vec3 pole=ringPole(int(host.info.x));
    vec3 east=normalize(cross(pole,vec3(0.,0.,1.)));
    float latitude=2.*u.x-1.;
    float wind=.13*sin(25.*latitude+u.y*.14);
    float phase=tau*w.x-host.info.z+wind*sin(.55*f.screen.z);
    vec3 x=latitude*pole+sqrt(max(0.,1.-latitude*latitude))*
           (east*cos(phase)+cross(east,pole)*sin(phase));
    vec3 curl=gasCurl(x,mod(f.screen.z,256.));
    x=normalize(x+.006*curl)*(1.003+.024*u.y);
    return Particle(vec4(x,-20.),vec4(.036*cross(pole,x),f.rings.w));
}
