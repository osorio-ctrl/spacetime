// Earth fixed tangent patch. Camera, landmarks and ray hits share metre
// coordinates (+east,+up,+south). Extend the patch to the global atlas.
vec3 descentSurface(vec3 eye,vec3 ray,vec3 light,vec3 horizon){
    const float R=6371000.;
    float alt=max(0.,eye.y);
    vec3 c=vec3(eye.x,alt+R,eye.z);
    float b=-dot(ray,c);
    float d=dot(eye.xz,eye.xz)+alt*(2.*R+alt);
    float disc=b*b-d;
    float limb=length(c-ray*b)-R;
    vec3 space=vec3(.002,.005,.013);
    vec2 cell=floor(ray.xy*1174.);
    float star=hash(dot(cell,vec2(1.,137.)));
    space+=vec3(.59,.71,.96)*smoothstep(.9986,1.,star)*.33;
    vec3 haze=vec3(.075,.245,.46)*(.1+.9*sat(light.y+.4));
    if(disc<0.||b<0.)return mix(horizon,space+haze*exp(-max(0.,limb)*.00004),smoothstep(7500.,103000.,alt));
    // Conjugate root remains well conditioned at eye height.
    float t=d/(b+sqrt(max(disc,0.)));
    vec3 n=(c+t*ray)/R;
    vec2 metres=eye.xz+t*ray.xz;
    vec2 angles=radians(f.geo.yz);
    float s=sin(angles.x),k=cos(angles.x);
    vec3 q=vec3(n.x,n.y*s-n.z*k,n.y*k+n.z*s);
    float longitude=angles.y+atan(q.x,q.z);
    vec2 uv=vec2(fract(.5+longitude/TAU),.5-asin(clamp(q.y,-1.,1.))*2./TAU);
    float pixel=max(1.,2.*t*f.eye.w/f.screen.y);
    float lod=clamp(log2(pixel*.000055),0.,6.);
    vec4 sampleEarth=textureLod(eveningGlobe,vec2(uv.x,.5*clamp(uv.y,.001,.999)),lod);
    float incidence=dot(n,light);
    float day=smoothstep(-.12,.11,incidence);
    float fade=1.-smoothstep(3800.,210000.,alt);
    float terrain=fbm(n*835.+.97*fbm(n*102.)+fbm(n*316.));
    float ridges=fbm(n*6823.+terrain*2.);

    vec3 color=sampleEarth.rgb;
    float detail=1.-smoothstep(200000.,1300000.,alt);
    color*=1.+detail*(1.17*(terrain-.5)+.72*(ridges-.5));
    float glint=pow(sat(dot(reflect(ray,n),light)),120.);
    color+=glint*vec3(.16,.21,.25);
    float windows=sampleEarth.a;
    if(fade>.001){
        float zone=fbm(vec3(metres*.00021,f.geo.z));
        float flecks=noise3(vec3(metres*.012,f.geo.y));
        vec3 ground=mix(color,vec3(.073,.117,.044),.36)*(.50+.92*zone+.41*flecks);
        if(f.geo.w>0.&&f.geo.w<100000.){
            float inner=exp(-length(metres)*.000086);
            float urban=smoothstep(.30,.65,.47*zone+inner*.54);
            float bend=smoothstep(400.,6000.,length(metres));
            vec2 map=metres+vec2(1900.*(terrain-.5),760.*(zone-.47))*bend;
            float theta=(noise3(vec3(floor(map/2100.),0.))-.5)*bend;
            vec2 block=rotate2(theta)*(map+vec2(0.,45.))/90.;
            vec2 lane=abs(fract(block+.5)-.5);
            float streets=1.-smoothstep(.047,.09,min(lane.x,lane.y));
            float roof=noise3(vec3(floor(metres/22.),f.geo.w));
            vec3 town=mix(vec3(.055,.052,.045),vec3(.26,.235,.20),roof);
            town=mix(town,vec3(.045,.05,.052),streets);
            town=mix(town,vec3(.103,.095,.082)*(.51+zone),smoothstep(34.,110.,pixel));
            ground=mix(ground,town,urban);
            windows=mix(windows,(.08+.78*streets)*(.4+roof),urban);
        }
        color=mix(color,ground,fade);
    }
    float cloud=fbm(n*34.+vec3(1.,2.,f.sky.w*.004))+.23*fbm(n*273.);
    float cover=smoothstep(.61,.83,cloud)*smoothstep(2800.,17000.,alt);
    color=mix(color,vec3(.79,.83,.87),cover);
    color=color*(.009+.14*day+sat(incidence)*.9)+vec3(.62,.32,.12)*windows*(1.-day)*.38;
    float rim=pow(1.-sat(-dot(n,ray)),3.);
    color+=haze*(.12+rim*2.)*smoothstep(1200.,60000.,alt);
    return mix(horizon,color,smoothstep(230.,1100.,alt));
}
