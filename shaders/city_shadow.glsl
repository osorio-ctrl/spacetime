// Project along the light used to rasterize city_shadows.hpp. Heights use
// two 8-bit channels to keep filtered RGBA8 support on mobile.
layout(binding=14) uniform sampler2D shadowHeight;
const vec3 bakedCitySun=vec3(-.53,.73,.43);
float bakedShadow(vec3 world,vec3 normal){
    // Do not reproject static occluders using a moving sun. Fade them out
    // when the azimuth or altitude no longer matches the capture direction.
    float alignment=dot(normalize(bakedCitySun),f.skySun.xyz);
    float weight=smoothstep(.882,.994,alignment);
    if(weight<=0.)return 1.;
    vec2 coord=world.xz-world.y*bakedCitySun.xz/bakedCitySun.y;
    if(max(abs(coord.x),abs(coord.y))>=509.)return 1.;
    vec2 st=coord*2.+1023.5;
    ivec2 i=ivec2(floor(st));
    vec2 w=fract(st);
    float shadow=0.;
    for(int y=0;y<2;y++)for(int x=0;x<2;x++){
        float h=dot(texelFetch(shadowHeight,i+ivec2(x,y),0).rg,vec2(1020.,255./64.))-128.;
        float contact=smoothstep(.08,.45,h-world.y);
        shadow+=contact*(x==0?1.-w.x:w.x)*(y==0?1.-w.y:w.y);
    }
    return 1.-weight*shadow;
}

// BA encodes vertical height, independent of the direction used in RG.
// Linear filtering commutes with reconstruction of the two packed bytes.
bool poweredCity(){
    return (f.geo.w>=1.&&f.geo.w<100000.)||f.geo.w>=300001.;
}
float districtPower(vec2 xz){
    if(!poweredCity())return 1.;
    ivec2 sector=ivec2(clamp(floor(xz*.01+2.),0.,3.));
    return clamp(f.energy[sector.y][sector.x],0.,1.);
}
float roofAt(vec2 xz){
    if(max(abs(xz.x),abs(xz.y))>=511.)return -128.;
    return dot(textureLod(shadowHeight,.5+xz/1024.,0.).ba,vec2(1020.,255./64.))-128.;
}
float cityShadow(vec3 world,vec3 normal){
    if(!poweredCity())return bakedShadow(world,normal);
    vec3 sun=f.skySun.xyz;
    if(sun.y<=-.01||dot(normal,sun)<=-.05)return 1.;
    float a=smoothstep(.944,.996,dot(sun,normalize(bakedCitySun)));
    float reference=a>.001?bakedShadow(world,normal):1.;
    if(a>.997)return reference;
    // Approximate moving-sun shadows by testing the horizon at increasing
    // distances. Offset the receiver to avoid sampling the wall itself.
    vec3 origin=world+normal*.61;
    float d=1.15,amount=0.;
    int count=5+int(f.state.w)*2;
    for(int i=0;i<count;i++){
        vec3 q=origin+sun*d;
        float behind=roofAt(q.xz)-q.y;
        amount=max(amount,smoothstep(.17,.88+.073*d,behind));
        if(amount>.98)break;
        d=1.59*d+.73;
    }
    return mix(1.-.85*amount,reference,a);
}

// Two tilted rain curtains projected along the wind, masked by ray depth.
// The same code runs for sky and geometry to avoid a seam at the skyline.
float rainSheet(vec3 ray,float distanceM,float t,float layer,float gale){
    float z=max(.05,dot(ray,f.forward.xyz));
    vec2 film=vec2(dot(ray,f.right.xyz),dot(ray,f.up.xyz))/z;
    vec3 fall=vec3(2.4+11.*gale,-10.5,1.32+6.*gale);
    vec2 slope=vec2(dot(fall,f.right.xyz),dot(fall,f.up.xyz))-film*dot(fall,f.forward.xyz);
    float speed=max(.01,length(slope));
    vec2 down=slope/speed;
    float pitch=mix(55.,105.,layer);
    vec2 cell=vec2(dot(film,vec2(-down.y,down.x))*pitch,dot(film,down)*7.);
    cell.y-=t*(7.5-3.4*layer)*(1.+.28*gale);
    vec2 id=floor(cell);
    float r=hash(id.x+97.*id.y+471.*layer);
    float depth=mix(3.5,12.,layer)*(1.+r);
    vec2 q=fract(cell)-vec2(.18+.64*fract(r*117.),.5);
    float blur=max(.014,pitch*f.eye.w/f.screen.y);
    float line=(1.-smoothstep(.0,.015+blur,abs(q.x)))*(.026/blur);
    float width=mix(.026,.245,sat(speed*.071));
    return line*(1.-smoothstep(.0,width,abs(q.y)))*smoothstep(depth*.7,depth,distanceM)
        *smoothstep(.56,.88,r);
}

// Optical integration inside a slanted rotating funnel. The projected
// cylinder bounds are clipped against the nearest opaque hit, even when
// viewed from within the vortex or from above the cloud base.
vec3 vortexAir(vec3 background,vec3 ray,float hit,float time,vec3 sun,float day){
    vec3 origin=f.eye.xyz-vec3(f.storm.z,0.,f.storm.w);
    float a=0.,b=hit;
    if(abs(ray.y)>.0001){
        vec2 plane=(vec2(-3.,323.)-origin.y)/ray.y;
        a=max(a,min(plane.x,plane.y));
        b=min(b,max(plane.x,plane.y));
    }else if(origin.y>323.||origin.y< -3.)return background;
    if(a>=b)return background;
    vec2 tilt=vec2(.095,.04);
    vec2 start=origin.xz-origin.y*tilt;
    vec2 slope=ray.xz-ray.y*tilt;
    float radius=47.+.34*max(origin.y+ray.y*a,origin.y+ray.y*b);
    float speed2=dot(slope,slope);
    if(speed2>.00001){
        float nearT=-dot(start,slope)/speed2;
        vec2 offset=start+nearT*slope;
        float chord=radius*radius-dot(offset,offset);
        if(chord<=0.)return background;
        float delta=sqrt(chord/speed2);
        a=max(a,nearT-delta);
        b=min(b,nearT+delta);
    }
    if(a>=b)return background;
    float strength=f.storm.y;
    int count=12+6*int(f.state.w);
    float ds=(b-a)/float(count);
    float jitter=.5+.56*(fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5);
    vec3 light=vec3(0.);
    float trans=1.;
    // The +Y angular velocity is 2.1 rad/s, slowing along the core.
    mat2 undo=rotate2(mod(2.1*time,TAU));
    for(int i=0;i<count;i++){
        float d=a+(float(i)+jitter)*ds;
        vec3 q=origin+ray*d;
        float y=max(q.y,0.);
        vec2 center=y*tilt+vec2(3.5*sin(.054*y-.83*time),2.8*cos(.043*y+.64*time))*smoothstep(.0,53.,y);
        vec2 arm=q.xz-center;
        float r=length(arm);
        float cloudBase=smoothstep(197.,303.,y);
        float width=(12.+.012*y+.00104*y*y+22.*cloudBase)*(.56+.44*strength);
        float dust=1.-smoothstep(4.,29.,y);
        if(r>width*1.41+24.*dust)continue;
        vec2 torus=rotate2(.026*y)*undo*arm/max(13.,width);
        vec3 uvw=vec3(torus*2.84,y*.058-time*.49);
        float billow=noise3(uvw);
        float fine=noise3(uvw.yzx*2.73+billow*1.35);
        float rho=.61*billow+.39*fine;
        float edge=r/width+.81*(.53-rho);
        float steam=(1.-smoothstep(.61,1.19,edge))*(.31+.96*rho);
        float spray=dust*(1.-smoothstep(9.,34.,r))*(.3+fine);
        float depth=(.136*steam+.055*spray)*(1.-smoothstep(266.,322.,y))*strength;
        float alpha=1.-exp(-ds*depth);
        float normal=dot(arm,sun.xz)/max(.1,r);
        float silver=smoothstep(.68,1.26,edge)*(.13+.97*sat(.37+normal));
        vec3 body=mix(vec3(.013,.018,.027),vec3(.312,.355,.385),.26*rho*rho+silver);
        body=mix(body,vec3(.145,.087,.051)*(.48+rho),sat(spray*.77));
        body+=vec3(.033,.036,.048)*cloudBase;
        light+=trans*alpha*body*(.119+.881*day);
        trans*=1.-alpha;
        if(trans<.014)break;
    }
    return light+trans*background;
}

// A blue-white arc and incandescent material liberated by a transformer
// failure. Project a short segment of each ballistic path onto the view
// plane. Opaque hits truncate the effect for observers behind a building.
vec3 electricArc(vec3 ray,float hit,float t){
    vec3 toSource=f.impact.xyz-f.eye.xyz;
    float depth=dot(toSource,ray);
    if(depth<0.||depth>hit+15.)return vec3(0.);
    vec3 offset=toSource-depth*ray;
    float r2=dot(offset,offset);
    if(r2>225.)return vec3(0.);
    float arc=exp(-t*7.5)*smoothstep(-.45,.26,hit-depth);
    vec3 light=vec3(.42,.76,1.)*arc*(10.*exp(-r2*1.8)+1.53*exp(-r2*.092));
    float count=0.;
    float blur=max(.026,depth*f.eye.w/f.screen.y);
    for(int i=0;i<14;i++){
        float k=float(i)+.7;
        float speed=2.+4.1*hash(k*3.);
        vec3 v=vec3(sin(k*2.4)*speed,1.3+7.1*hash(k),cos(k*2.4)*speed);
        vec3 end=toSource+t*(v-vec3(0.,4.905*t,0.));
        float z=dot(ray,end);
        if(z<0.||z>hit||end.y+f.eye.y<-.4)continue;
        vec3 s=end-z*ray;
        vec3 w=v-vec3(0.,9.81*t,0.);
        vec3 streak=(w-dot(w,ray)*ray)*min(t,.067);
        s-=streak*sat(dot(s,streak)/max(.0001,dot(streak,streak)));
        count+=exp(-dot(s,s)/(blur*blur));
    }
    return light+vec3(1.,.32,.044)*count*5.*(1.-smoothstep(.2,2.,t));
}

// Receive either the true surface distance or the sky's atmospheric path.
vec3 cityWeather(vec3 color,vec3 ray,float hit){
    if(!poweredCity()||f.transit.x>0.)return color;
    float wet=sat(f.storm.x),storm=sat(f.storm.y),time=f.sky.w;
    vec3 sun=f.skySun.xyz;
    float day=smoothstep(-.185,.162,sun.y);
    if(f.eventData.x>=0.&&f.eventData.x<2.)color+=electricArc(ray,hit,f.eventData.x);
    float mu=sat(dot(sun,ray));
    // Shafts use the same solar visibility as the static light-space map.
    float shafts=pow(mu,5.)*smoothstep(-.02,.13,sun.y);
    if(shafts>.035&&hit>5.&&f.state.w>0u){
        float scatter=0.;
        float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
        float reach=min(hit,112.);
        for(int i=0;i<5;i++){
            vec3 p=f.eye.xyz+ray*(float(i)+jitter)*reach*.20;
            vec3 s=p+sun*14.;
            float visible=smoothstep(-1.,1.,s.y-roofAt(s.xz));
            scatter+=visible*smoothstep(-1.,1.,p.y-roofAt(p.xz));
        }
        color+=vec3(1.,.78,.49)*(.00031*reach*shafts*scatter*(1.-.68*wet));
    }
    if(wet+storm<.001)return color;
    float gale=max(storm,f.transit.z);
    if(storm>.001)color=vortexAir(color,ray,hit,time,sun,day);
    float envelope=wet*(.00116+.00073*gale);
    float haze=1.-exp(-min(hit,680.)*envelope);
    vec3 moisture=mix(vec3(.013,.021,.036),vec3(.151,.184,.219),day);
    haze*=1.-.44*smoothstep(.07,.74,ray.y);
    color=mix(color,moisture,haze);
    if(wet>.02&&hit>2.){
        float streak=rainSheet(ray,hit,time,0.,gale);
        if(f.state.w>0u)streak+=.58*rainSheet(ray,hit,time,1.,gale);
        color+=vec3(.63,.78,.94)*wet*streak*(.084+.24*day);
    }
    return color;
}
