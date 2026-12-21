// Illustrative weather in the rotating body frame. Coordinates follow the
// map convention longitude = -atan(z,x), latitude = asin(y).
const vec3 wxAtlantic=vec3(.555761875,.325568154,.764940596);
const vec3 wxAmazon=vec3(.499314767,-.052335956,.864838546);
const vec3 wxPlains=vec3(-.10780586,.579281172,.807967338);
const vec3 wxEtna=vec3(.763762155,.612231080,-.204549445);
const vec3 wxOlympus=vec3(-.655798531,.319786272,.683860385);

vec2 wxTangent(vec3 center,vec3 delta){
    vec3 east=normalize(vec3(center.z,0.,-center.x));
    return vec2(dot(delta,east),dot(delta,cross(center,east)));
}
vec3 wxLocal(vec3 direction,int kind,float spin){
    if(kind==4) direction.yz=mat2(.917482,.397777,-.397777,.917482)*direction.yz;
    direction.xz=rotate2(spin)*direction.xz;
    return direction;
}

#include "precipitation.glsl"

// Back-to-front integration through a rotating, tapering funnel or an ash
// plume. Each layer is evaluated along the actual line of sight.
vec3 wxColumn(vec3 base,vec2 p,vec2 slope,float time,float daylight,bool ash,float cap){
    float height=ash?.00210:.00197;
    float scale=ash?.00161:.00178;
    vec2 ground=p/scale;
    float distanceToVent=length(ground);
    float pulse=.59+.41*sin(2.4*time+sin(4.*time));
    if(ash){
        float r=distanceToVent;
        float noise=fbm(vec3(ground*8.,time*.08));
        float ridge=abs(fbm(vec3(ground*3.+noise*1.9,-.24*time))-.48);
        float lava=exp(-sq(r/.16))+.9*exp(-r*2.8)*(1.-smoothstep(.008,.072,ridge));
        float crater=exp(-sq((r-.14+.064*(noise-.5))/.044));
        base*=1.-.72*exp(-r*r*1.5);
        base+=vec3(1.,.139,.017)*(lava+crater)*(.77+1.27*pulse);
        base+=vec3(1.,.67,.19)*sq(lava)*1.35;
    }else{
        float dust=exp(-sq((distanceToVent-.16)*8.));
        base=mix(base,vec3(.19,.127,.081)*daylight,.58*dust);
    }
    int count=7+int(f.state.w)*4;
    float top=min(1.,cap/height);
    float dz=top/float(count);
    float jitter=.34+.32*hash(dot(gl_FragCoord.xy,vec2(.043,.137)));
    for(int k=0;k<count;k++){
        float z=(float(k)+jitter)*dz;
        vec2 q=ground+slope*(z*height/scale);
        float width;
        if(ash){
            q-=vec2(.63*z*z,.17*z+.092*sin(z*7.-time)*z);
            width=.086+.45*z*z+.075*z;
        }else{
            q-=vec2(.18*sin(3.2*z+time*.87),.087*cos(z*3.+time))*z;
            width=.035+.29*z*z+.046*exp(-sq(z*7.));
        }
        float r=length(q)/width;
        if(r>2.1)continue;
        vec2 v=rotate2(ash?.45*time:5.6*time-2.5*z)*q/width;
        float billow=noise3(vec3(v*1.6,z*13.-time*2.));
        float strands=noise3(vec3(v*4.+billow,z*6.-time));
        float density=(1.-smoothstep(.35,1.46,r+.78*(billow-.5)))*(.27+strands);
        density*=1.-smoothstep(.74,1.,z);
        vec3 fog=ash?vec3(.15,.124,.115):mix(vec3(.22,.17,.131),vec3(.47,.55,.61),z);
        fog*=daylight*(.24+billow+.63*strands)*(.82+.26*v.x);
        if(ash)fog+=vec3(1.,.167,.013)*exp(-z*6.1)*pulse*(.23+strands);
        base=mix(base,fog,1.-exp(-density*dz*7.));
    }
    return base;
}

// Small winged silhouettes only over the illustrative Amazon habitat, at
// ground scale. A metre is approximately 1.57e-7 Earth radii.
float wxFlock(vec2 tangent,float time,float dx){
    vec2 m=tangent*6371000.;
    vec2 cell=floor(m/165.);
    vec2 q=mod(m,165.)-82.5;
    float random=hash(dot(cell,vec2(.73,1.195)));
    if(random<.61)return 0.;
    float a=time*.31+TAU*random;
    q=rotate2(-a)*q-vec2(39.,0.);
    if(length(q)>18.)return 0.;
    float mask=0.;
    for(int i=0;i<5;i++){
        vec2 p=q-vec2(sin(float(i)*2.3)*8.,float(i-2)*5.);
        float beat=sin(time*12.+float(i)*2.);
        float wing=abs(p.x)/(.89+.23*beat);
        float line=p.y+.27*wing*wing-.19*beat*wing;
        float edge=max(.12,dx*4300000.);
        mask+=exp(-sq(line/edge))*(1.-smoothstep(.73,1.1,wing));
    }
    return sat(mask);
}

vec3 climate(uint id,int kind,vec3 unitLocal,vec3 normal,vec3 ray,vec3 sun,vec4 land,vec3 albedo,vec3 lit,float dx){
    float activeWeather=sat(f.environment.y);
    if(activeWeather<=0.)return lit;
    bool earthLike=kind==4;
    bool wet=earthLike||kind==12;
    float temp=f.surface[id].y;
    float seed=f.surface[id].x;
    float time=f.environment.x;
    float hours=time*24.;
    float spin=f.obj[id].info.z;
    float cosine=sat(dot(normal,sun));
    float energy=min(f.primary[id].w,5.);
    float sunlightPower=cosine*energy;
    float daylight=.011+.38*f.eventData.w+sunlightPower;
    vec3 p=unitLocal;
    vec3 localRay=wxLocal(ray,kind,spin);
    float facing=max(.16,-dot(p,localRay));
    vec3 slope=-localRay/facing-p;
    float altitude=max(0.,length(f.obj[id].pos.xyz)/f.obj[id].pos.w-1.);
    vec3 result=lit;
    if(earthLike&&f.environment.y>1.5){
        // Do not filter a missing sample as a cloudless one. Interpolate
        // only measured days. Use a single valid neighbor or leave a gap.
        float day=clamp(f.screen.z+652.,0.,3.);
        int date=min(2,int(day));
        vec2 uv=terrainUV(p);
        vec2 xy=uv*vec2(1024.,512.)-.5;
        ivec2 base=ivec2(floor(xy));
        vec2 a=fract(xy);
        vec2 coverage=vec2(0.), weight=vec2(0.);
        for(int j=0;j<4;j++){
            ivec2 offset=ivec2(j%2,j/2);
            ivec2 texel=base+offset;
            texel=ivec2((texel.x+1024)%1024,clamp(texel.y,0,511));
            vec4 field=texelFetch(dailyMap,texel,0)*255.;
            vec2 values=vec2(field[date],field[date+1]);
            vec2 blend=mix(1.-a,a,vec2(offset));
            vec2 coeff=step(vec2(.5),values)*blend.x*blend.y;
            coverage+=coeff*(values-1.)/254.;
            weight+=coeff;
        }
        if(weight.x+weight.y==0.)return lit;
        vec2 samples=coverage/max(weight,vec2(1.e-6));
        float cloud=weight.x<=0.?samples.y:weight.y<=0.?samples.x:mix(samples.x,samples.y,day-float(date));
        vec3 tint=vec3(.87,.91,.97)*(.025*f.eventData.w+sunlightPower*.82);
        return mix(lit,tint,cloud*.88);
    }

    if(wet){
        float habitat=earthLike?1.:smoothstep(229.,268.,temp)*(1.-smoothstep(312.,372.,temp));
        float latitude=abs(p.y);
        float foliage=land.z*(1.-land.y)*habitat;
        if(foliage>.01){
            float detail=1.-smoothstep(.0005,.005,dx);
            float forest=fbm(p*84.+seed);
            if(detail>0.)forest=mix(forest,fbm(p*721.+forest),detail*.6);
            vec3 canopy=mix(vec3(.14,.116,.04),vec3(.028,.091,.046),forest);
            canopy=mix(canopy,vec3(.056,.083,.074),smoothstep(.54,.91,latitude));
            result=mix(result,canopy*daylight*(.43+forest),foliage*(earthLike?.29:.58));
        }
        // Latitude-dependent advection, with meanders in the jet streams.
        vec3 wind=p;
        float drift=.071*sin(p.y*8.3-.57)+.037*cos(3.8*p.y);
        wind.xz=rotate2(drift*time)*wind.xz;
        float warp=noise3(wind*6.+seed)-.5;
        wind=normalize(wind+.021*warp*vec3(wind.z,1.,-wind.x));
        float vapor=fbm(17.*wind+vec3(seed,warp*2.,.093*time));
        float cover=smoothstep(.44,.74,vapor);
        if(earthLike){
            vec2 uv=vec2(.5-atan(wind.z,wind.x)/TAU,.5-asin(clamp(wind.y,-1.,1.))*2./TAU);
            float cloudMap=textureLod(reliefMap,uv,clamp(log2(max(1.,dx*326.)),0.,8.)).a;
            cover=sat(.69*cloudMap+.52*cover-.061);
        }
        float lightning=0.;
        float rainDist=length(p-wxAmazon);
        float humid=1.-smoothstep(.008,.031,rainDist);
        float cycloneDist=length(p-wxAtlantic);
        float funnelDist=length(p-wxPlains);
        if(cycloneDist<.126){
            vec2 q=wxTangent(wxAtlantic,p-wxAtlantic)/.11;
            float r=length(q);
            vec2 v=rotate2(2.6*log(.089+r)-.61*hours)*q;
            float band=fbm(vec3(v*vec2(5.,18.),hours*.13));
            float spiral=exp(-sq((v.y+.19*(band-.5))*6.6));
            float wall=exp(-sq((r-.097)*17.));
            float eye=smoothstep(.031,.078,r);
            float storm=(.016+.68*spiral+.68*band+.48*wall)*eye;
            float weave=fbm(vec3(q*60.,hours*.18)+band*2.);
            cover=mix(cover,sat(storm*(.49+.85*weave)),1.-smoothstep(.31,1.13,r));
        }
        float rain=humid*smoothstep(.18,.66,vapor+.14);
        float funnel=1.-smoothstep(.0014,.007,funnelDist);
        cover=max(cover,.77*rain+.63*funnel);
        if(rain+funnel>.01){
            float flicker=max(0.,sin(hours*4.13+sin(7.*hours)));
            lightning=(rain+funnel)*pow(flicker,104.)*.43;
        }
        float cloudHeight=.00027+.00112*vapor;
        float haze=smoothstep(.00008,cloudHeight,altitude);
        float opacity=cover*mix(.09,.79,haze)*(.53+.47*habitat);
        // Below the cloud deck most of the scattering lies above the eye.
        float groundView=1.-smoothstep(.001,.025,altitude);
        opacity*=1.-.85*groundView;
        if(groundView>.01){
            float detail=fbm(p*2360.+seed);
            float ridge=fbm(p*13821.+detail*2.);
            float erosion=smoothstep(.27,.69,.67*detail+.33*ridge);
            vec3 lowland=mix(vec3(.14,.085,.043),vec3(.022,.082,.034),land.z);
            vec3 coverColor=mix(lowland,vec3(.19,.136,.092),erosion);
            float exposed=(1.-land.y)*(1.-smoothstep(.18,.42,land.x));
            result=mix(result,coverColor*daylight*(.41+ridge)*(.36+erosion),groundView*exposed*.73);
        }
        opacity*=1.-.66*max(funnel,rain);
        vec3 tint=mix(vec3(.90,.935,1.),vec3(.41,.48,.58),max(rain,funnel));
        float depthNoise=noise3(94.*wind+vapor*3.);
        if(dx<.0009)depthNoise=mix(depthNoise,fbm(wind*1300.+hours*.067),.55);
        result*=1.-.34*cover;
        if(earthLike && foliage>.02 && dx<.00003){
            float crowns=noise3(p*7421.+depthNoise*2.);
            result*=1.+foliage*.72*(crowns-.5);
        }
        vec3 clouds=tint*(.016*f.eventData.w+sunlightPower*(.41+.62*depthNoise)+lightning);
        result=mix(result,clouds,sat(opacity));
        if(rain>.02 && dx<.00021){
            vec2 q=wxTangent(wxAmazon,p-wxAmazon);
            vec2 fall=wxTangent(wxAmazon,slope);
            // The local coordinates follow the rotating body. Above the
            // cloud base resolve only the integrated rain column.
            vec3 eyeLocal=wxLocal(-f.obj[id].pos.xyz/f.obj[id].pos.w,kind,spin);
            vec2 horizontal=wxTangent(wxAmazon,eyeLocal-wxAmazon)*6371000.;
            vec3 origin=vec3(horizontal.x,6371000.*altitude,horizontal.y);
            vec2 along=wxTangent(wxAmazon,localRay);
            vec3 dir=vec3(along.x,dot(wxAmazon,localRay),along.y);
            float distanceM=dx*f.screen.y*3185500./f.eye.w;
            float drops=fallingMatter(origin,dir,distanceM,vec2(-2.2,1.),f.geo.y,
                                       cloudHeight*6371000.,0,false);
            float cloudsAbove=.0;
            for(int j=0;j<4;j++){
                float h=(float(j)+.5)*.25*min(altitude,cloudHeight);
                vec2 at=q+fall*h;
                cloudsAbove+=.25*noise3(vec3(at*2850.,h*870.-f.geo.y*.031));
            }
            float weight=rain*(1.-smoothstep(.00004,.00021,dx));
            result=mix(result,vec3(.17,.24,.32)*daylight,(.12+.41*cloudsAbove)*weight);
            result+=vec3(.41,.57,.73)*drops*weight*(.39*daylight+lightning);
            if(earthLike&&dx<4.e-7){
                result*=1.-.93*wxFlock(q+fall*.000013,hours,dx)*(1.-smoothstep(1.e-7,4.e-7,dx));
            }
        }
        if(funnelDist<.007 && dx<.00016){
            vec2 q=wxTangent(wxPlains,p-wxPlains);
            vec2 path=wxTangent(wxPlains,slope);
            result=wxColumn(result,q,path,hours,daylight+lightning,false,altitude);
        }
    }
    vec3 vent=kind==5?wxOlympus:wxEtna;
    float ventDist=length(p-vent);
    float selected=1.-smoothstep(.08,.4,abs(f.environment.z-4.));
    float eruption=max(land.w,selected);
    if(ventDist<.014 && dx<.00036 && eruption>0.){
        vec2 q=wxTangent(vent,p-vent);
        vec2 path=wxTangent(vent,slope);
        vec3 plume=wxColumn(result,q,path,hours,daylight,true,altitude);
        result=mix(result,plume,eruption*(1.-smoothstep(.00008,.00036,dx)));
    }
    return mix(lit,result,activeWeather);
}
