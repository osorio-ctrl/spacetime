// Debris in a translating frame centred on the remnant. Positions and
// velocities are relative to it. Only massive fragments influence the CPU.
Particle inactiveGrain() { return Particle(vec4(0.),vec4(0.)); }
Particle ejectRock(uint id,vec3 u,vec3 w) {
    float age=f.eventData.x;
    if (age<0.) return inactiveGrain();
    Object body=f.obj[uint(f.eventData.z)];
    float r=body.pos.w;
    float mu=body.info.y;
    float blast=clamp(sqrt(max(0.,f.eventData.y)*3.5),.24,1.3);
    bool localHit=f.state.x==11u || f.state.x==12u;
    float severity=localHit ? clamp(f.damage.x,0.,1.):1.;
    if (localHit) blast=.16+.84*severity;
    // Interleaved cohorts: slow rock, short-lived incandescent sparks, mist.
    uint family=id%16u;
    bool rock=family<8u, spark=family>=8u && family<13u;
    float delay=(rock?2.15:(spark?4.5:2.85))*w.y*w.y*w.y;
    if (localHit) delay*=.27+.73*clamp(f.damage.z,0.,1.);
    float t=age-delay;
    if (t<=0. || t>(rock?10.:spark?2.8:4.7)) return inactiveGrain();
    Particle a=p[id];
    if (a.vL.w<0. && f.state.y==0u && !localHit) return a;
    if (localHit && age<=f.screen.w+.0001) a=inactiveGrain();
    if (a.vL.w<0. && f.state.y==0u) return a;

    // Fixed-step kick/drift/kick. The saved tick follows the physical clock
    // rather than frame count. No step is taken when the clock is paused.
    const float h=1./90.;
    int target=int(t*90.);
    int tick=max(0,int(a.vL.w)-1);
    vec3 x=a.xT.xyz,v=a.vL.xyz;
    if (f.state.y!=0u || a.vL.w<=0. || tick>target) {
        tick=0;
        vec3 n=f.impact.xyz;
        if (dot(n,n)<.1) n=vec3(1.,0.,0.);
        vec3 axis=abs(n.y)<.98?vec3(0.,1.,0.):vec3(1.,0.,0.);
        vec3 e=normalize(cross(axis,n));
        vec3 b=cross(n,e);
        float theta=tau*u.x;
        // Irregular, coherent curtains of material ejected at a range of angles.
        float warp=sin(5.*theta)+.46*sin(13.*theta+1.2);
        float cone=rock?(.32+.98*u.y):spark?(.18+1.24*u.y):(.14+.76*u.y);
        cone=clamp(cone+.14*warp,.09,1.51);
        vec3 radialDir=e*cos(theta)+b*sin(theta);
        float extent=localHit?clamp(f.damage.z,.012,.82):(.07+.21*blast);
        vec3 normal=normalize(n+radialDir*(extent*w.x));
        x=normal*r*1.012;
        float escape=sqrt(2.*mu/r);
        float speed=rock?(.29+.86*u.z):spark?(.57+1.88*u.z):(.61+.89*u.z);
        speed*=escape*(.74+.34*blast)*(.91+.12*warp)/(1.+.18*delay);
        if (localHit) speed*=.36+.64*sqrt(severity);
        v=(cos(cone)*n+sin(cone)*radialDir)*speed;
    }
    vec3 acc=field(-x,mu,.005);
    for (int step=tick; step<target; ++step) {
        v+=.5*h*acc;
        x+=h*v;
        if (dot(x,x)<r*r) return Particle(vec4(0.),vec4(0.,0.,0.,-1.));
        acc=field(-x,mu,.005);
        v+=.5*h*acc;
        if (!rock && !spark) v*=.997;
    }
    float cooling=(rock?.39:spark?1.3:.79)*(.71+.74*w.z);
    float thermal=(.6+.4*blast)*(.68+.32*w.x)*exp(-cooling*t);
    return Particle(vec4(x,thermal),vec4(v,float(target+1)));
}

Particle stellarDebris(uint id, vec3 u, vec3 w) {
    float t=f.eventData.x;
    if (t<0.) {
        // Quiescent coronal grains follow either photosphere before contact.
        uint s=f.state.x==4u && f.counts.w>1u?id%2u:0u;
        Object source=f.obj[s];
        float r=source.pos.w*(1.02+.38*w.z*w.z);
        float omega=sqrt(source.info.y/(r*r*r));
        vec3 x=shell(u.x+omega*f.screen.z/tau,u.y)*r;
        return Particle(vec4(source.pos.xyz-f.obj[0].pos.xyz+x,u.z),
                        vec4(tangent(x)*omega+source.vel.xyz-f.obj[0].vel.xyz,.05));
    }

    // The shock front decelerates in the same medium as scene.frag. These
    // secondary tracers follow its expanding shell, separate from massive ejecta.
    vec3 dir=shell(u.x,u.y);
    float base=1.+1.85*t;
    float radius=1.3+2.7*(pow(base,.52)-1.);
    float speed=2.7*.52*1.85*pow(base,-.48);
    float knot=sin(9.*dir.y+5.*dir.x)*cos(11.*dir.z+7.*dir.y);
    float lobe=abs(dot(dir,f.impact.xyz));
    float scale=(u.z<.72?.72:1.05)+.083*knot+.24*(w.x+w.y-1.);
    if (u.z>.96) scale+=.66*w.z;
    if (f.state.x==4u) scale*=.92+.24*lobe;
    float T=clamp(.65+.18*knot+.4*(w.z-.5)-.022*t,.12,1.);
    float filaments=.19+.81*smoothstep(-.38,.89,knot+.28*sin(14.*dir.z));
    float rise=.26+.69*smoothstep(.7,3.5,t);
    float brightness=(.24+.76*w.y)*exp(-.105*t)*filaments*rise;
    return Particle(vec4(dir*(radius*scale),T),vec4(dir*(speed*scale),brightness));
}
