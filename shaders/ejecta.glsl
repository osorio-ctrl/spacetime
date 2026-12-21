// Debris in a translating frame centred on the remnant. Positions and
// velocities are relative to it. Only massive fragments influence the CPU.
Particle inactiveGrain() { return Particle(vec4(0.),vec4(0.)); }
// The first quarter of samples carries the coherent incoming body. Its
// coordinates at contact are recorded by the N-body solver. A shock moves
// from the compressed face into the interior before grains separate.
Particle ejectRock(uint id,vec3 u,vec3 w) {
    float age=f.eventData.x;
    if(age<0.)return inactiveGrain();
    Object body=f.obj[1];
    float r=body.pos.w,mu=body.info.y;
    vec3 n=f.impact.xyz;
    if(dot(n,n)<.1||r<=0.||mu<=0.)return inactiveGrain();
    vec3 dv=f.wake[0].xyz;
    float blast=clamp(sqrt(max(0.,f.eventData.y)*3.5),.22,1.32);
    bool small=f.state.x==11u;
    float size=max(.01,f.gas.w);
    float heat=clamp(f.damage.x,.03,1.);
    uint family=id%32u;
    bool core=family<8u,rock=family<16u,spark=family>=16u&&family<23u;
    bool secondary=family>=28u;
    float extent=clamp(f.damage.z,.025,.74);
    float delay=(rock?2.4:spark?3.9:2.85)*w.y*w.y*w.y*(.22+1.24*extent);
    if(core)delay=0.;
    if(secondary){
        // Preserve dust from previous small meteor strikes, or launch from
        // the actual sites of reaccretion registered by the CPU.
        int j=int((id>>5u)&7u);
        vec4 contact=f.wake[2+j];
        if(small){
            if(j>=int(f.damage.w))return inactiveGrain();
            contact=vec4(f.scars[j].xyz,f.scarAge[j].x);
        }
        if(contact.w<0.||contact.w>3.3||dot(contact.xyz,contact.xyz)<.2)return inactiveGrain();
        age=contact.w;
        n=contact.xyz;
        extent=small?.056:.12;
        delay=.16*w.y;
        // Secondary sources shift in the event queue. Reconstruct their
        // short ballistic trajectories analytically, with no stale state.
        float t=age-delay;
        if(t<=0.)return inactiveGrain();
        vec3 d=shell(w.x,w.z);
        vec3 side=d-n*dot(d,n);
        vec3 origin=normalize(n+side*extent)*r*1.004;
        vec3 velocity=(n*(.14+.57*u.z)+side*(.11+.39*u.y))*sqrt(mu/r);
        vec3 g=field(-origin,mu,.005);
        vec3 at=origin+t*(velocity+.5*t*g);
        if(dot(at,at)<r*r||dot(at,n)<.95*r)return inactiveGrain();
        return Particle(vec4(at,(.73+.26*u.x)*exp(-1.86*t)),
                        vec4(velocity+g*t,t*90.+1.));
    }
    float t=age-delay;
    float ttl=rock?14.:spark?3.9:6.7;
    if(t<0.||t>=ttl)return inactiveGrain();
    vec3 shear=dv-dot(n,dv)*n;
    vec3 axis=abs(n.y)<.98?vec3(0.,1.,0.):vec3(1.,0.,0.);
    vec3 e=dot(shear,shear)>.001?normalize(shear):normalize(cross(axis,n));
    vec3 b=cross(n,e);
    float phi=tau*u.x;
    float jet=round(phi*7./tau)*(tau/7.);
    float theta=mix(phi,jet,spark?.92:rock?.56:.77)+.12*sin(3.*jet+1.5*delay)+.082*(w.z-.5);
    vec3 fan=e*cos(theta)+b*sin(theta);
    float strength=.82+.19*sin(4.*jet)+.16*cos(3.*jet+.62);
    vec3 raw=shell(u.x,u.y)*pow(u.z,core?.36:.5);
    float depth=.5+.5*dot(raw,n);
    float pulse=core?size*depth*1.38/max(.6,length(dv)):0.;
    vec3 shift=(1.-smoothstep(.0,.32,age))*f.wake[1].xyz;
    vec3 start=f.gas.xyz+size*raw;
    if(t<pulse){
        float temp=.11+.49*smoothstep(0.,1.,t/max(.0001,pulse));
        return Particle(vec4(start+dv*t,temp),vec4(dv,.5));
    }
    // Positive life encodes the integrated tick; 0.5 is intact material.
    // A returning particle retains its landing site and contact time for
    // a brief glow instead of vanishing at its first surface crossing.
    Particle a=p[id];
    if(f.state.y!=0u||age<=f.screen.w+.00001)a=inactiveGrain();
    const float h=1./90.;
    int target=int((t-pulse)*90.);
    int tick=max(0,int(a.vL.w)-1);
    vec3 x=a.xT.xyz,v=a.vL.xyz;
    if(a.vL.w>=2000.)return a;
    if(a.vL.w<1.||tick>target){
        tick=0;
        float escape=sqrt(2.*mu/r);
        float speed=rock?.32+.82*u.z:spark?.77+1.34*u.z:.56+.85*u.z;
        speed*=escape*(.64+.41*blast)*strength/(1.+.18*delay);
        if(small)speed*=.41+.47*heat;
        float cone=clamp(.48+.62*u.y+.23*sin(3.*jet)+.15*(w.x-.5),.09,1.52);
        x=normalize(n+fan*(extent*w.x))*r*1.013;
        v=normalize(cos(cone)*n+sin(cone)*fan+.19*shear)*speed;
        if(core){
            // Continue the incoming momentum and redirect a fraction into
            // lateral sheets and a downrange jet. Keep the origin in the
            // recoiling frame throughout the shock.
            x=start+dv*pulse;
            vec3 lateral=raw-n*dot(raw,n);
            v=dv*(.32+.49*depth)+escape*(.61*lateral+.16*fan+.41*n)*strength;
        }
    }
    vec3 acc=field(-x,mu,.005);
    for(int step=tick;step<target;++step){
        v+=.5*h*acc;
        x+=h*v;
        vec3 site=core?x-shift:x;
        if(dot(site,site)<r*r){
            float landing=delay+pulse+float(step+1)*h;
            float deposited=clamp(.14+.42*dot(v,v)*r/mu,.15,1.);
            return Particle(vec4(normalize(site),deposited),vec4(0.,0.,0.,2000.+landing));
        }
        acc=field(-x,mu,.005);
        v+=.5*h*acc;
        if(!rock&&!spark)v*=.998;
    }
    float cooling=(rock?.31:spark?1.04:.62)*(.72+.68*w.z);
    float thermal=(.66+.34*blast)*(.69+.31*w.x)*exp(-cooling*(t-pulse));
    return Particle(vec4(x,min(1.,thermal)),vec4(v,float(target+1)));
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
