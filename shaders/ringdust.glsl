#include "rings.glsl"

// Local units are planetary radii and seconds. The host's acceleration is
// subtracted, retaining the tide from the Sun and the nearby small moons.
vec3 ringTide(vec3 x,uint host,float unitMu) {
    vec3 tide=vec3(0.);
    vec4 planet=f.obj[host].pos;
    for(uint i=0u;i<f.counts.w;i++) {
        if(i>0u && f.obj[i].info.x<15.) continue;
        vec3 d=(f.obj[i].pos.xyz-planet.xyz)/planet.w;
        if (i>0u && dot(d,d)>100.) continue;
        float m=unitMu*f.obj[i].info.y;
        float soft=max(.00035,f.obj[i].pos.w/planet.w);
        tide+=field(d-x,m,soft*soft)-field(d,m,soft*soft);
    }
    return tide;
}
float ringRadius(int kind,vec3 u) {
    float q=u.y;
    if (kind==6) return q<.68 ? mix(1.75,1.85,u.x):mix(1.33,2.54,u.x);
    if (kind==8) return q<.19 ? mix(1.649,1.68,u.x):q<.42?mix(1.764,1.807,u.x):
                           q<.65?mix(1.859,1.907,u.x):mix(2.005,2.025,u.x);
    if (kind==9) return q<.23 ? mix(1.70,2.15,u.x):q<.46?mix(2.15,2.18,u.x):
                           q<.63?mix(2.30,2.33,u.x):mix(2.536,2.565,u.x);
    return q<.15?mix(1.155,1.58,u.x):q<.66?mix(1.58,2.019,u.x):
           q<.98?mix(2.098,2.349,u.x):mix(2.401,2.414,u.x);
}
Particle ringIce(uint id,vec3 u,vec3 w,float fade) {
    uint host=uint(f.rings.x);
    Object planet=f.obj[host];
    int kind=int(planet.info.x+.5);
    float radius=planet.pos.w;
    float unitMu=3.964016e-14/(radius*radius*radius);
    float mu=planet.info.y*unitMu;
    float dt=f.rings.z;
    Particle old=p[id];
    vec3 x=old.xT.xyz,v=old.vL.xyz;
    if (f.state.y!=0u || old.xT.w!=-float(kind) || abs(dt)>640.
        || dot(x,x)<1.15 || dot(x,x)>8.) {
        // On first entry or very large time skips, reconstruct the circular
        // orbit directly. An inclined orbit preserves the sheet's thickness.
        float r=ringRadius(kind,u);
        float omega=sqrt(mu/(r*r*r));
        vec3 pole=ringPole(kind);
        vec3 e=normalize(cross(pole,vec3(0.,0.,1.)));
        vec3 b=cross(pole,e);
        float node=tau*w.x;
        vec3 q=e*cos(node)+b*sin(node);
        vec3 j=normalize(cross(pole,q)+pole*(w.y-.5)*.0055);
        float theta=tau*u.z+omega*f.rings.y;
        x=r*(q*cos(theta)+j*sin(theta));
        v=omega*cross(normalize(cross(q,j)),x);
    } else if (dt!=0.) {
        // Verlet with bounded angular step, hold the weak exterior tide
        // fixed over one rendered interval.
        int steps=clamp(int(ceil(abs(dt)/45.)),1,15);
        float h=dt/float(steps);
        vec3 perturb=ringTide(x,host,unitMu);
        vec3 a=field(-x,mu,0.)+perturb;
        for(int j=0;j<steps;j++) {
            v+=.5*h*a; x+=h*v;
            a=field(-x,mu,0.)+perturb;
            v+=.5*h*a;
        }
    }
    float brightness=fade*ringOpacity(kind,length(x));
    return Particle(vec4(x,-float(kind)),vec4(v,brightness));
}
