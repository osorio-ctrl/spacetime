// Convex macroscopic solids. The nominal radius is kept in the physics engine.
// The support planes are fixed to the rotating body, never to the screen.
const vec3 facetAxis[10]=vec3[](
    vec3(1.,0.,0.),vec3(0.,1.,0.),vec3(0.,0.,1.),
    vec3(.707107,.707107,0.),vec3(-.707107,.707107,0.),
    vec3(.707107,0.,.707107),vec3(0.,-.707107,.707107),
    vec3(.57735,.57735,.57735),vec3(-.57735,.57735,.57735),
    vec3(.57735,.57735,-.57735));

void asteroid(uint id,vec3 ray,float seed,float pixel,inout float nearest,inout vec3 color){
    vec4 body=f.obj[id].pos;
    bool solar=f.state.x==1u;
    bool growing=f.state.x==13u;
    bool incoming=f.state.x==21u;
    bool vesta=solar&&id==12u&&f.obj[id].info.x==11.;
    bool halley=solar&&id==13u&&f.obj[id].info.x==11.;
    float roughness=growing?sat(f.obj[id].info.w):1.;
    float phase=f.obj[id].info.z;
    float tilt=solar?0.:(hash(seed*1.317)-.5)*2.46;
    float c=cos(tilt),s=sin(tilt);
    float a=solar?phase:phase+hash(seed*.823)*TAU;
    float u=cos(a),v=sin(a);
    mat3 local=mat3(u*c,-s,v*c,u*s,c,v*s,-v,0.,u);
    if(solar)local=local*transpose(bodyFrame(id));
    vec3 axes=vec3(1.12+.28*hash(seed+3.),.74+.22*hash(seed+4.),.87+.18*hash(seed+5.));
    // Correlated axis ratios create distinct families rather than the same
    // ellipse with displaced faces. These are render axes, not measured sizes.
    float family=mod(seed,5.);
    if(family<1.) axes=vec3(1.26+.13*hash(seed),.33+.17*hash(seed+8.),1.09);
    else if(family<2.) axes=vec3(1.4,.53+.22*hash(seed+7.),.66);
    else if(family<3.) axes=vec3(.97,1.17+.15*hash(seed+4.),.78);
    else if(family<4.) axes=vec3(1.08,.97,1.1);
    if(vesta)axes=vec3(1.09,.85,1.06);
    if(halley)axes=vec3(1.40,.78,.78);
    axes=mix(vec3(1.),axes,roughness);

    // Intersect a unit ball after inverse scaling, then clip the interval
    // against paired, asymmetrically spaced planes. No iterative ray marching.
    vec3 ro=local*(-body.xyz/body.w)/axes;
    vec3 rd=local*ray/axes;
    float inv=1./dot(rd,rd);
    float mid=-dot(ro,rd)*inv;
    vec3 close=ro+mid*rd;
    float disc=1.-dot(close,close);
    if(disc<=0.)return;
    float extent=sqrt(disc*inv);
    float entry=mid-extent, leave=mid+extent;
    vec3 normal=close-rd*extent;
    float cut=roughness*(vesta?.055:.16+.16*hash(seed+7.));
    for(int j=0;j<10&&cut>0.;j++){
        vec3 plane=facetAxis[j];
        float d=dot(rd,plane);
        if(d>0.)plane=-plane;
        float h=dot(plane,ro);
        float key=seed*2.39+float(j)*3.76;
        float nearBound=1.-cut*hash(key+(d>0.?1.:0.));
        float farBound=1.-cut*hash(key+(d>0.?0.:1.));
        float scale=1./max(abs(d),1.e-7);
        float lo=(h-nearBound)*scale;
        if(lo>entry){
            normal=plane;
            entry=lo;
        }
        leave=min(leave,(h+farBound)*scale);
        if(leave<=entry)return;
    }
    if(entry<=0.||entry*body.w>=nearest)return;
    nearest=entry*body.w;
    vec3 point=close+rd*(entry-mid);
    vec3 tex=point*axes+vec3(hash(seed+1.),hash(seed+2.),hash(seed))*5.;
    vec3 grad=normalize(mix(point,normal,roughness*(vesta?.31:.68))/axes);
    float footprint=pixel*entry;
    if(footprint<.16){
        // Finite differences in local coordinates keep regolith fixed to
        // each facet. Suppress frequencies smaller than the pixel footprint.
        float detail=1.-smoothstep(.008,.16,footprint);
        vec3 q=tex*mix(5.,23.,detail);
        vec3 slope=vec3(noise3(q+vec3(.17,0,0)),noise3(q+vec3(0,.17,0)),
                        noise3(q+vec3(0,0,.17)))-noise3(q);
        grad-=1.31*detail*roughness*slope;
    }
    vec3 n=normalize(transpose(local)*grad);
    vec3 hit=ray*nearest;
    vec3 sun=(growing||incoming)?f.primary[id].xyz:normalize(f.obj[0].pos.xyz-hit);
    vec4 bounce=f.bounce[id];
    float flux=min(f.primary[id].w,350.)*((growing||incoming)?1.:sunlight(id,hit));
    vec3 direct=vec3(1.,.957,.907)*sat(dot(n,sun))*flux;
    vec3 diffuse=vec3(.81,.87,1.)*bounce.w*sat(dot(n,bounce.xyz));
    if(incoming){
        float forward=sat(dot(n,normalize(f.obj[id].vel.xyz)));
        float hot=f.gas.x*(.32+.93*forward)*(.45+fbm(tex*9.));
        vec3 red=vec3(1.,.19,.032)*hot+vec3(1.,.62,.23)*sq(hot)*2.;
        color=(.08+.35*fbm(tex*13.))*vec3(.86,.72,.61)*
              (direct+f.eventData.w*vec3(.15,.55,.46))+red;
    }else if(!solar&&!growing){
        color=thermalRock(n,ray,sun,direct,diffuse,tex,f.obj[id].info.w,id,vec3(0.));
    }else{
        vec3 regolith=halley?vec3(.046,.039,.035):vec3(.26,.23,.21);
        if(growing)regolith=mix(vec3(.21,.24,.28),vec3(.19,.135,.086),hash(seed*2.13));
        vec3 sensing=f.eventData.w*vec3(.28,.95,.79)*(.18+.82*sat(-dot(n,ray)));
        color=regolith*(.37+fbm(tex*11.)+.33*fbm(tex*86.))*(direct+diffuse+sensing);
    }
}
