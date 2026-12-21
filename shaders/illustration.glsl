// Film output in display space. Compress the *scalar* gradient for ink,
// keeping the original hue of saturated lights and of tiny stellar points.
float valueAt(vec2 q){
    float l=dot(textureLod(hdr,q,0.).rgb,vec3(.22,.69,.09))*f.params.z;
    return l/(l+.19);
}
vec3 illustration(vec3 c,vec4 scene){
    bool street=f.geo.x==30.;
    bool openSky=f.sky.x>0.;
    float strength=street?1.:openSky?.83:.39;
    float l=dot(c,vec3(.22,.69,.09));
    float mid=4.*l*(1.-l);
    float sunset=openSky?1.-smoothstep(.01,.29,abs(f.skySun.y)):0.;
    vec3 shade=mix(vec3(.049,.061,.123),vec3(.19,.082,.235),sunset);
    // Cool reflected sky and cream highlights over the same negative.
    vec3 pigment=mix(vec3(l),c,1.18);
    pigment+=mid*(shade*(.88-l)-vec3(.044,.036,.022));
    pigment+=vec3(.098,.049,-.038)*smoothstep(.47,.94,l);
    pigment+=vec3(.021,.017,.043)*(1.-l)*smoothstep(.0,.14,l);
    // Irregularly spaced soft plateaus. No marching hard thresholds.
    float band=dot(smoothstep(vec4(.08,.27,.47,.70),vec4(.20,.40,.64,.87),vec4(l)),
                   vec4(.21,.22,.25,.22));
    pigment+=.21*mid*(band-l+.055);
    vec2 px=1./vec2(textureSize(hdr,0));
    vec4 around=vec4(valueAt(uv+vec2(px.x,0)),valueAt(uv-vec2(px.x,0)),
                     valueAt(uv+vec2(0,px.y)),valueAt(uv-vec2(0,px.y)));
    float h=dot(scene.rgb,vec3(.22,.69,.09))*f.params.z;
    float centre=h/(h+.19);
    float lap=dot(around,vec4(.25))-centre;
    float contour=smoothstep(.026,.145,lap);
    // Keep engraved lines to the dark side, including illustrated actors.
    float form=street?1.-scene.a:.42;
    pigment=mix(pigment,vec3(.056,.032,.104),(.064+.40*form)*contour);
    pigment+=vec3(.074,.064,.047)*smoothstep(.055,.19,-lap)*form;
    // Suppress the very finest checkerboard contrast at glancing angles.
    vec2 span=abs(around.xz-around.yw);
    float aliasing=smoothstep(.075,.26,abs(lap)-max(span.x,span.y));
    if(street) pigment+=.20*lap*aliasing;
    return clamp(mix(c,pigment,strength*(1.-.82*f.eventData.w)),0.,1.);
}
