// First-order reconstruction of a scalar noise field in material coordinates.
// xyz is the analytic slope per lattice unit, w is zero-centred height.
// Hash corners independently with integers: combining the cells into a
// single float loses the low coordinate bits at planetary magnification.
vec4 microValues(uvec4 v){
    v^=v>>16u;
    v*=0x7feb352du;
    v^=v>>15u;
    return vec4(v>>8u)*(1./16777216.)-.5;
}
vec4 microLattice(vec3 p){
    const uint x=0x1f123bb5u,y=0x5f356495u,z=0x71376839u;
    uvec3 cell=uvec3(ivec3(floor(p)));
    uvec4 key=cell.x*x+cell.y*y+cell.z*z+uvec4(0u,x,y,x+y);
    vec4 low=microValues(key),high=microValues(key+z);
    vec3 a=fract(p),u=a*a*(3.-2.*a);
    vec4 v=mix(low,high,u.z);
    vec2 ab=mix(v.xz,v.yw,u.x);
    vec4 dv=high-low;
    float gz=mix(mix(dv.x,dv.y,u.x),mix(dv.z,dv.w,u.x),u.y);
    vec3 g=vec3(mix(v.y-v.x,v.w-v.z,u.y),ab.y-ab.x,gz);
    return vec4(g*6.*a*(1.-a),mix(ab.x,ab.y,u.y));
}

// Select only the wavelength bands resolved at the current distance. Fixed
// powers of four stay locked to the material. The contributions from either
// side coincide exactly at a LOD transition. Highest frequency < 0.45 px^-1.
vec4 microBands(vec3 point,float footprint,float base,float levels,vec3 drift){
    float span=max(1.e-9,footprint*base);
    if(span>=.41)return vec4(0.);
    float lod=clamp(.5*log2(.202/span),0.,levels);
    float freq=base*exp2(2.*floor(lod));
    float w=smoothstep(.43,1.,fract(lod));
    const mat3 frame=mat3(.80,.60,0.,-.48,.64,.60,.36,-.48,.80);
    vec3 p=frame*point*freq;
    vec4 mainBand=microLattice(p+drift);
    vec4 result=mainBand;
    if(w>0.)result=mix(mainBand,microLattice(4.*p+drift),w);
    if(f.state.w>0u){
        vec4 coarse=microLattice(.25*p+drift);
        result=.80*result+.35*mix(coarse,mainBand,w);
    }
    result.xyz=transpose(frame)*result.xyz;
    return result*(1.-smoothstep(.10,.41,span));
}

float detailFootprint(float width,float incidence){
    return max(1.e-8,width)/max(.15,abs(incidence));
}
