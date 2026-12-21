// Optical approximations in the orbital frame. The native solver supplies the
// instantaneous ephemerides, masses, radii and eruption age in sandbox units.
const vec3 orbitalPole=vec3(0.,1.,0.);

// Intersect a finite, flared torus with the ray. A thin slab bound keeps even
// the low sample count useful at grazing angles. The orbital flow shears the
// plasma with a Keplerian radial law. Slow the fastest knots to avoid strobing.
vec3 plasmaTorus(vec3 ray,float nearest,Object star,float outer,bool compact,float phase){
    float inner=star.pos.w*(compact?1.14:1.02);
    if(outer<inner*1.04)return vec3(0.);
    float z=dot(star.pos.xyz,ray);
    vec3 offset=ray*z-star.pos.xyz;
    float disc=sq(outer*1.04)-dot(offset,offset);
    if(disc<=0.)return vec3(0.);
    float halfSpan=sqrt(disc);
    float lo=max(-z,-halfSpan);
    float hi=min(nearest-z,halfSpan);
    float hMax=outer*.146;
    if(abs(ray.y)>.0001){
        float plane=-offset.y/ray.y;
        float halfSlab=hMax/abs(ray.y);
        lo=max(lo,plane-halfSlab);
        hi=min(hi,plane+halfSlab);
    }
    if(hi<=lo)return vec3(0.);
    int steps=7+int(f.state.w)*4;
    float ds=(hi-lo)/float(steps);
    float t=lo+ds*(.38+.24*hash(dot(floor(gl_FragCoord.xy),vec2(17.,71.))));
    vec3 light=vec3(0.);
    float transmission=1.;
    // Convert the local clock to the gravity scale of the active binary.
    float grav=1.;
    if(f.counts.w>1u){
        vec3 sep=f.obj[1].pos.xyz-f.obj[0].pos.xyz;
        vec3 dv=f.obj[1].vel.xyz-f.obj[0].vel.xyz;
        vec3 angular=cross(sep,dv);
        grav=dot(angular,angular)/max(.0001,length(sep)*(f.obj[0].info.y+f.obj[1].info.y));
    }
    // The second slot becomes a planet when the stellar donor disappears.
    if(f.state.x==14u)grav=TAU*TAU*2.8*2.8*2.8/(5.4*5.4*3.);
    if(compact)grav=.35; // visually slowed near the horizons
    for(int j=0;j<steps;j++,t+=ds){
        vec3 p=offset+t*ray;
        float r=length(p.xz);
        if(r<inner || r>outer)continue;
        vec2 radial=p.xz/r;
        float u=(r-inner)/(outer-inner);
        float omega=min(10.,sqrt(max(.0001,grav*star.info.y)/(r*r*r)));
        float turn=omega*f.screen.z;
        vec2 swirl=rotate2(-turn-phase)*radial;
        // Short-lived knots ride the sheared flow over coherent spiral arms.
        float arm=radial.x*radial.y*2.;
        float pitch=7.2*log(r/inner)-f.screen.z*1.4-phase;
        float wake=arm*cos(pitch)+(sq(radial.x)-sq(radial.y))*sin(pitch);
        float vertical=p.y/max(.001,.054*r);
        vec3 field=vec3(swirl*2.6,6.*u+vertical*.25);
        float knot=noise3(field+phase);
        float fine=noise3(field*3.4+vec3(wake,1.6*knot,0.));
        float density=exp(-sq(vertical+.29*wake))*(1.-smoothstep(.73,1.,u));
        density*=smoothstep(0.,.068,u)*(.23+1.37*knot+.36*wake+.28*fine);
        float tau=max(0.,density*ds/(.102*r));
        vec3 velocity=vec3(radial.y,0.,-radial.x);
        float shift=1.-(compact?.43:.11)*dot(velocity,ray)*sqrt(inner/r);
        float thermal=sat((1.-u)*.78+knot*.26+.17*(shift-1.));
        vec3 tint=mix(vec3(.59,.194,.063),vec3(1.,.82,.54),thermal);
        tint=mix(tint,vec3(.66,.86,1.),smoothstep(.68,1.,thermal));
        float emissivity=(.38+sq(thermal)*2.14)*sq(shift)*(.43+.91*fine);
        float opacity=1.-exp(-tau);
        light+=transmission*tint*emissivity*opacity;
        transmission*=1.-opacity;
    }
    if(compact){
        // Suppress straight-ray emission on the capture silhouette except
        // for the narrow band of approaching plasma across the foreground.
        float b=length(offset)/star.pos.w;
        float band=exp(-sq((offset.y/star.pos.w+.12)*9.));
        light*=max(smoothstep(.86,1.06,b),band*.82);
    }
    return light;
}

// Integrate a Gaussian cross-section at the closest point on each short
// segment of the stream. The curve joins the facing surface to the disc in
// its prograde direction. It models the luminous envelope of the L1 flow.
vec3 transferRibbon(vec3 ray,float nearest,float outer){
    vec3 centre=f.obj[0].pos.xyz;
    vec3 axis=f.obj[1].pos.xyz-centre;
    float distanceAB=length(axis);
    float z=dot(centre,ray);
    if(distanceAB<.001 || length(centre-z*ray)>distanceAB*1.14)return vec3(0.);
    axis/=distanceAB;
    vec3 tangent=cross(orbitalPole,axis);
    float start=distanceAB-f.obj[1].pos.w*.90;
    float end=outer*.77;
    vec3 a=centre+axis*start;
    float best=100.,along=0.;
    int count=9+int(f.state.w)*4;
    for(int j=1;j<=count;j++){
        float u=float(j)/float(count);
        float angle=u*u*(1.14+.34*u);
        float radius=mix(start,end,u*(1.6-.6*u));
        vec3 b=centre+radius*(cos(angle)*axis+sin(angle)*tangent);
        vec3 small=a-ray*dot(ray,a), step=b-a;
        vec3 projected=step-ray*dot(step,ray);
        float k=sat(-dot(small,projected)/max(1.e-10,dot(projected,projected)));
        float depth=dot(a+k*step,ray);
        float s=(float(j-1)+k)/float(count);
        float width=distanceAB*(.013+.029*sq(1.-s)+.012*sq(s));
        float d2=dot(small+k*projected,small+k*projected)/sq(width);
        if(depth>0. && depth<nearest && d2<best){best=d2;along=s;}
        a=b;
    }
    if(best>13.)return vec3(0.);
    float fold=noise3(vec3(15.*along-3.8*f.screen.z,1.36*best,4.));
    vec3 tint=mix(vec3(1.,.45,.147),vec3(.64,.81,1.),smoothstep(.15,.95,along));
    return tint*(.72+1.5*fold)*(.88*exp(-best)+.21*exp(-best*.34));
}

// Opposite jets, or the rotating magnetic cones of a pulsar. Evaluate a
// Gaussian plume along the closest approach to its axis. A finite length
// prevents singularities when the observer looks directly down a beam.
vec3 polarOutflow(vec3 ray,float nearest,vec3 centre,vec3 axis,float radius,bool pulsar){
    float maxHeight=radius*(pulsar?23.:9.4);
    float mu=dot(ray,axis);
    float t=dot(centre,ray);
    float h=clamp((t*mu-dot(centre,axis))/max(1.e-5,1.-mu*mu),-maxHeight,maxHeight);
    float depth=t+mu*h;
    if(depth<=0. || depth>nearest)return vec3(0.);
    vec3 offset=centre+axis*h-ray*depth;
    float u=abs(h)/maxHeight;
    float width=.21*radius+abs(h)*(pulsar?.091:.061);
    float q=dot(offset,offset)/sq(width);
    if(q>16.)return vec3(0.);
    float wave=abs(h)/radius*.92-7.*f.screen.z;
    float knots=.50+.46*noise3(vec3(wave,q,h>0.?1.:9.))+.18*cos(wave*2.);
    float base=smoothstep(.77,1.38,abs(h)/radius);
    float fade=base*(1.-smoothstep(.51,1.,u))/(1.+u*4.);
    float core=exp(-q*3.6);
    float glow=exp(-q*.62);
    vec3 tint=pulsar?vec3(.24,.69,1.):vec3(.38,.61,.98);
    return fade*(tint*glow*knots*1.74+vec3(.69,.82,.97)*core*1.8);
}

vec3 accretionNova(vec3 ray,float nearest){
    float age=f.eventData.x;
    if(age<0.)return vec3(0.);
    vec3 centre=f.obj[0].pos.xyz;
    float z=dot(centre,ray);
    float radius=f.obj[0].pos.w+2.35*age;
    vec3 off=ray*z-centre;
    float q=dot(off,off)/sq(radius);
    if(q>=1.)return vec3(0.);
    float chord=sqrt(1.-q);
    float strength=clamp(sqrt(max(.01,f.eventData.y)),.56,1.8);
    vec3 light=vec3(0.);
    for(int i=0;i<2;i++){
        float along=chord*(i==0?-1.:1.);
        float hit=z+along*radius;
        if(hit<0. || hit>=nearest)continue;
        vec3 n=off/radius+ray*along;
        float warp=noise3(n*5.+age*.13);
        float curl=fbm(n*12.+warp*2.);
        float thread=1.-smoothstep(.005,.074,abs(curl-.48));
        vec3 tint=mix(vec3(.18,.51,.88),vec3(1.,.345,.116),warp);
        light+=tint*(.073+.64*thread)*(.22+warp)/(chord+.36);
    }
    if(z>0. && z-chord*radius<nearest)
        light+=vec3(.87,.92,1.)*exp(-4.5*age-1.58*q)*5.;
    return light*strength/(1.+.53*sq(age));
}

vec3 binaryEffects(vec3 color,vec3 ray,float nearest){
    uint mode=f.state.x;
    if(mode==16u){
        float phase=f.screen.z*TAU/.9;
        vec3 magnetic=vec3(.389418*cos(phase),.921061,-.389418*sin(phase));
        vec4 p=f.obj[0].pos;
        return color+polarOutflow(ray,nearest,p.xyz,magnetic,p.w,true);
    }
    if(mode!=14u && mode!=15u && mode!=18u)return color;
    float absorbed=sat(f.eventData.z);
    bool pair=f.counts.w>1u && (mode!=14u || f.obj[1].info.x==1.);
    float separation=pair?distance(f.obj[0].pos.xyz,f.obj[1].pos.xyz):0.;
    if(mode==15u){
        // Shrinking tidal lobes feed a common flow centred on the mass
        // barycentre. Fade both mini-discs before their radii vanish.
        Object commonHole=f.obj[0];
        if(pair){
            float total=f.obj[0].info.y+f.obj[1].info.y;
            commonHole.pos.xyz=mix(f.obj[0].pos.xyz,f.obj[1].pos.xyz,f.obj[1].info.y/total);
            commonHole.pos.w+=f.obj[1].pos.w;
            commonHole.info.y=total;
            // Blend the silhouettes only around the neck and only when
            // close in 3D. A distant line-of-sight eclipse stays separate.
            float neck=1.-smoothstep(1.,1.4,separation/commonHole.pos.w);
            float k=.81*f.obj[1].pos.w*neck;
            if(k>.001){
                vec3 a=f.obj[0].pos.xyz,b=f.obj[1].pos.xyz;
                float za=dot(a,ray),zb=dot(b,ray);
                float da=length(a-za*ray)-f.obj[0].pos.w;
                float db=length(b-zb*ray)-f.obj[1].pos.w;
                float h=sat(.5+.5*(db-da)/k);
                float d=mix(db,da,h)-k*h*(1.-h);
                float w=max(.003,abs(za)*f.eye.w/f.screen.y);
                if(min(za,zb)>0. && d<3.*w){
                    float bridge=4.*h*(1.-h)*neck;
                    color*=1.-bridge*(1.-smoothstep(-w,w,d));
                    color+=bridge*vec3(1.,.81,.56)*exp(-sq(d/w));
                    if(d<0.)nearest=min(nearest,mix(zb,za,h));
                }
            }
        }
        float commonWeight=1.-smoothstep(1.12,3.35,separation/commonHole.pos.w);
        for(int i=0;i<2 && pair && commonWeight<1.;i++){
            Object hole=f.obj[i];
            float radius=hole.pos.w;
            float outer=min(radius*4.6,separation*.466);
            vec3 axis=normalize(i==0?vec3(.105,1.,.14):vec3(-.19,1.,-.13));
            float viable=smoothstep(1.19,1.60,outer/radius);
            color+=(1.-commonWeight)*(viable*plasmaTorus(ray,nearest,hole,outer,true,float(i)*4.5)
                                       +polarOutflow(ray,nearest,hole.pos.xyz,axis,radius,false));
        }
        if(commonWeight>0.){
            float r=commonHole.pos.w;
            // A transient compression wave heats the surrounding plasma,
            // not the vacuum. Remain dark over the capture silhouette.
            float heating=.88*exp(-sq((absorbed-.56)*4.8));
            float inflow=commonWeight*(1.+heating);
            color+=inflow*plasmaTorus(ray,nearest,commonHole,4.1*r,true,0.);
            vec3 pole=normalize(vec3(.09,1.,.12));
            color+=commonWeight*polarOutflow(ray,nearest,commonHole.pos.xyz,pole,r,false);
        }
    }else if(mode==14u){
        float outer=max(.397*separation,1.82*f.obj[0].pos.w);
        float flow=pair?1.-smoothstep(.68,.91,absorbed):0.;
        float decay=exp(-.2*max(f.eventData.x,0.));
        float heat=1.+1.1*exp(-sq((absorbed-.81)*5.));
        color+=decay*heat*plasmaTorus(ray,nearest,f.obj[0],outer,false,0.);
        if(flow>0.)color+=flow*heat*transferRibbon(ray,nearest,outer);
    }else if(pair){
        float outer=separation*.366;
        float clearing=f.eventData.x>=0. ? 1.-.92*exp(-f.eventData.x*.41) : 1.;
        color+=clearing*(plasmaTorus(ray,nearest,f.obj[0],outer,false,0.)
                        +transferRibbon(ray,nearest,outer));
        color+=accretionNova(ray,nearest);
    }
    return color;
}
