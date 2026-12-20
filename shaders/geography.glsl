// Inverse-map each rigid block. Overlap is a proxy for convergence.
vec3 driftColor(vec3 p,float day,float rim){
    vec3 water=vec3(.003,.034,.085), terrain=vec3(0.);
    float coverage=0.;
    for(int i=0;i<8;i++){
        vec4 r=f.rotors[i];
        vec3 q=p+2.*cross(r.xyz,cross(r.xyz,p)+r.w*p);
        vec2 uv=clamp(terrainUV(q),vec2(.00001,.001),vec2(.99999,.999));
        if(int(texelFetch(environmentMap,ivec2(uv*vec2(1024,512)),0).r*255.+.5)!=i)continue;
        float height=textureLod(reliefMap,uv,0.).r*255.-128.;
        float land=1.-textureLod(environmentMap,uv,0.).g;
        float mask=mix(land,smoothstep(-1.,2.,height),.32);
        vec3 earthColor=textureLod(earth,uv*vec2(1.,.5),0.).rgb;
        vec3 mantle=mix(vec3(.068,.132,.042),vec3(.29,.21,.15),smoothstep(2.,38.,height));
        terrain+=mask*mix(earthColor,mantle,smoothstep(0.,115.,abs(f.geoView.z))*.73);
        coverage+=mask;
    }
    vec3 rock=terrain/max(.001,coverage);
    rock=mix(rock,vec3(.46,.36,.25),smoothstep(1.,2.,coverage));
    vec3 base=mix(water,rock,min(1.,coverage));
    base=mix(base,vec3(.78,.86,.92),smoothstep(.89,.99,abs(p.y)+.055*noise3(23.*p)));
    return base*(.045+1.17*day)+rim*vec3(.095,.32,.58)*day;
}
vec3 weatherLayer(int layer,vec2 uv,vec3 base,float day,float lod){
    vec3 w=textureLod(weatherMap,uv,max(0.,lod-2.)).rgb*127.5-64.;
    vec3 tint;
    if(layer==3){
        tint=mix(vec3(.008,.043,.38),vec3(.19,.67,.66),smoothstep(-38.,5.,w.x));
        tint=mix(tint,vec3(.88,.46,.065),smoothstep(5.,23.,w.x));
        tint=mix(tint,vec3(.81,.04,.015),smoothstep(23.,38.,w.x));
    }else{
        float speed=length(w.yz);
        tint=mix(vec3(.004,.036,.084),vec3(.038,.55,.49),smoothstep(0.,11.,speed));
        tint=mix(tint,vec3(.96,.59,.18),smoothstep(11.,21.,speed));
        vec2 wind=w.yz*vec2(1.,-1.)/max(speed,.01);
        vec2 d=fract(uv*vec2(84.,42.))-.5;
        vec2 q=vec2(dot(d,wind),dot(d,vec2(-wind.y,wind.x)));
        float phase=fract(f.geo.y*min(1.5,.068*speed)+hash(dot(floor(uv*vec2(84.,42.)),vec2(1.,157.))));
        float head=mix(-.31,.31,phase);
        float streak=exp(-sq(q.y/.057)-sq((q.x-head)/.13));
        tint+=smoothstep(.3,2.,speed)*streak*smoothstep(.0,.17,min(phase,1.-phase));
    }
    return (.17*base+.7*tint)*(.52+.48*day);
}
