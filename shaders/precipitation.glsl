// Analytic, moving 3D particle lattice. Positions, distances and velocities
// are metres, metres and m/s respectively. The camera merely queries the
// field. Each occupied cell carries one short shutter segment or flake.
vec3 fallRandom(ivec3 cell){
    uvec3 u=uvec3(cell);
    uint key=u.x*0x9e3779b1u+u.y*0x85ebca77u+u.z*0xc2b2ae3du;
    uvec3 h=key+uvec3(29u,307u,1579u);
    h^=h>>16u;
    h*=0x7feb352du;
    h^=h>>15u;
    h*=0x846ca68bu;
    h^=h>>16u;
    return vec3(h>>8u)*(1./16777216.);
}

// Separate short-lived impact crests. The centre is fixed to the wet
// surface and reflects the viewer's translation, unlike a lens droplet.
float impactCrown(vec2 xz,float t,float footprint){
    if(footprint>.075)return 0.;
    vec2 q=xz*1.65;
    vec3 seed=fallRandom(ivec3(floor(q),43));
    vec2 u=fract(q)-.5+(seed.xy-.5)*.43;
    float age=fract(t*(2.12+.76*seed.z)+seed.x);
    float r=length(u);
    float delta=r-.166*age;
    float crown=exp(-sq(delta/(.012+footprint*.92)));
    float scatter=smoothstep(.0,.17,age)*(1.-smoothstep(.24,.83,age));
    float arc=.63+.37*dot(u/max(.001,r),normalize(seed.xy+.01));
    return crown*scatter*arc*(1.-smoothstep(.004,.051,footprint));
}

// Fall from the cloud deck to the first surface. Traversal takes place in
// the translating frame, with local coordinates to retain fractional metres.
// type 0 rain, 1 snow, 2 windblown dust. Dust is clipped to the uplift layer.
float fallingMatter(vec3 eye,vec3 ray,float hit,vec2 wind,float t,float ceiling,int type,bool urban){
    if(hit<.21||eye.y>ceiling+18.)return 0.;
    bool snow=type==1,dust=type==2;
    float pitch=snow?.60:dust?.71:.89;
    vec3 velocity=vec3(wind.x,snow?-1.32:dust?-.42:-9.4,wind.y);
    float duration=snow?.007:dust?.007:.016;
    vec3 trail=velocity*min(duration,.246/max(length(velocity),.01));
    vec3 projected=trail-ray*dot(trail,ray);
    float scale=1./max(1.e-7,dot(projected,projected));
    int budget=10+5*int(f.state.w);
    float farM=min(hit,pitch*float(budget)*.68);
    vec3 origin=(eye-velocity*t)/pitch;
    ivec3 cell=ivec3(floor(origin));
    vec3 start=fract(origin);
    ivec3 stepAxis=ivec3(mix(vec3(-1.),vec3(1.),greaterThanEqual(ray,vec3(0.))));
    vec3 stride=pitch/max(abs(ray),vec3(1.e-7));
    vec3 edge=mix(start,1.-start,greaterThanEqual(ray,vec3(0.)))*stride;
    vec3 corner=-start*pitch;
    float amount=0.;
    for(int i=0;i<budget;i++){
        vec3 rnd=fallRandom(cell);
        vec3 delta=corner+pitch*(.16+.68*rnd);
        if(snow)delta.xz+=.064*sin(vec2(2.17,1.61)*t+6.283*rnd.zy);
        float depth=dot(delta,ray);
        vec3 diff=delta-ray*depth;
        float along=clamp(dot(diff,projected)*scale,-.5,.5);
        diff-=projected*along;
        float d2=dot(diff,diff);
        float px=depth*f.eye.w/f.screen.y;
        float size=(snow?.0087:dust?.0033:.0038)*(.59+.73*rnd.y);
        float radius=size+.81*px;
        if(d2<5.*radius*radius&&depth>.19&&depth<farM){
            vec3 centre=eye+delta;
            float cover=1.-smoothstep(ceiling-3.,ceiling,centre.y);
#ifdef PRECIP_ROOF
            if(urban){
                // Test the receiving column and a short path upwind.
                cover*=smoothstep(.015,.16,centre.y-roofAt(centre.xz));
                vec3 previous=centre-.24*velocity;
                cover*=smoothstep(.0,.35,previous.y-roofAt(previous.xz));
            }
#endif
            float fade=smoothstep(.2,.82,depth)*(1.-smoothstep(.77*farM,farM,depth));
            float opacity=exp(-d2/(radius*radius))*size/radius;
            amount+=opacity*cover*fade*(.46+.54*rnd.z);
        }
        // 3-D DDA, no camera-aligned planes. Ties cross all touching faces.
        float boundary=min(edge.x,min(edge.y,edge.z));
        if(boundary>=farM)break;
        vec3 mask=vec3(lessThanEqual(edge,vec3(boundary)));
        ivec3 move=ivec3(mask)*stepAxis;
        cell+=move;
        corner+=vec3(move)*pitch;
        edge+=stride*mask;
    }
    return min(1.2,amount);
}
