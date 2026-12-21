// Solver coordinates in metres. z grows downstream. Preserve the individual
// conserved columns until interpolation so a wet front can cross a dry bed.
vec4 geoCell(vec2 p, bool detail){
    vec2 uv=clamp(p*.5+47.5,vec2(0.),vec2(94.9999));
    ivec2 ij=ivec2(uv);
    int i=ij.x+ij.y*96;
    vec2 a=fract(uv);
    a=mix(a,a*a*(3.-2.*a),.24);
    if(detail) return mix(mix(water.extra[i],water.extra[i+1],a.x),
                          mix(water.extra[i+96],water.extra[i+97],a.x),a.y);
    vec4 c0=water.cells[i],c1=water.cells[i+1],c2=water.cells[i+96],c3=water.cells[i+97];
    vec4 cell=mix(mix(c0,c1,a.x),mix(c2,c3,a.x),a.y);
    // Reconstruct level only from wet contributors at a shoreline. Direct
    // depth interpolation would spread a film up the vertical cliff.
    vec4 h=vec4(c0.y,c1.y,c2.y,c3.y);
    if(min(min(h.x,h.y),min(h.z,h.w))<.012&&cell.y>.001){
        vec4 w=vec4(1.-a.x,a.x,1.-a.x,a.x)*vec4(1.-a.y,1.-a.y,a.y,a.y);
        w*=smoothstep(.001,.012,h);
        float level=dot(w,h+vec4(c0.x,c1.x,c2.x,c3.x))/max(dot(w,vec4(1.)),1e-6);
        cell.y=clamp(level-cell.x,0.,cell.y);
    }
    return cell;
}

float geoNoise(vec2 p){
    vec2 i=floor(p), u=fract(p);
    u=u*u*(3.-2.*u);
    vec4 x=fract((i.x+vec4(0.,1.,0.,1.))*.1031);
    vec4 y=fract((i.y+vec4(0.,0.,1.,1.))*.11369);
    vec4 q=fract((x+19.19)*(y+5.46)*(x+y+17.17));
    return mix(mix(q.x,q.y,u.x),mix(q.z,q.w,u.x),u.y);
}

float geoField(vec2 p){
    mat2 warp=mat2(1.82,1.02,-1.02,1.82);
    float v=.56*geoNoise(p);
    p=warp*p+3.;
    v+=.27*geoNoise(p);
    p=warp*p-7.;
    return v+.13*geoNoise(p)+.04*geoNoise(warp*p);
}

// Sunlight, a thin layer of broken cloud and receding mountain silhouettes.
// Cheap sky-only version also used by the reflection lobe.
vec3 geoAir(vec3 rd,vec3 sun,bool coast,bool fullSky){
    float h=max(0.,rd.y), mu=sat(dot(rd,sun));
    float glow=pow(mu,12.);
    vec3 horizon=mix(vec3(.43,.58,.70),vec3(1.18,.64,.31),glow);
    vec3 zenith=coast?vec3(.063,.196,.39):vec3(.061,.15,.245);
    int profile=coast?5:4;
    vec3 sky=panoramaAir(rd,sun,profile,4);
    if(fullSky){
        if(rd.y>.012){
            // Match the advection in the local weather grid (m/s to km/s).
            vec3 offset=vec3(.0174-.001*f.meteo.y,0.,.0063+.001*f.meteo.z)*f.geo.y;
            sky=panoramaClouds(offset,rd,sun,profile,4,0.,f.geo.y,min(1,int(f.state.w)));
        }
        // Distant relief outside the simulated patch.
        vec2 r=normalize(rd.xz+vec2(0.,1e-6))*4.;
        for(int i=0;i<2;i++){
            float peak=.694*geoField(r+float(i)*10.)+.276*geoField(r*4.7)+.030*geoNoise(r*61.);
            float crest=(peak-.24)*(coast?.12:.52)*(1.-.32*float(i));
            if(coast)crest*=smoothstep(-.80,.18,rd.z);
            vec3 mountain=mix(zenith,horizon,.48-.26*float(i)+.18*peak+.9*(crest-rd.y));
            sky=mix(sky,mountain,smoothstep(0.,.009,crest-rd.y));
        }
    }
    return sky;
}

// Short wind waves superposed on the finite-volume solution. Each term
// uses the same phase for the height and the analytic horizontal gradient.
// omega = sqrt(g |k|), the deep-water limit. Dampen near the shore.
vec3 geoSwell(vec2 p,float t,vec2 windDir,float power){
    vec2 perp=vec2(-windDir.y,windDir.x);
    vec2 q=vec2(dot(p,windDir),dot(p,perp));
    vec3 kx=vec3(.86,1.56,3.27),kz=vec3(.17,-1.21,2.71);
    vec3 phase=q.x*kx+q.y*kz-vec3(2.933,4.401,6.454)*t;
    vec3 amp=power*vec3(.071,.027,.011);
    vec3 partials=amp*cos(phase);
    return vec3(dot(amp,sin(phase)),windDir*dot(kx,partials)+perp*dot(kz,partials));
}

#include "precipitation.glsl"

vec3 landscape(vec3 ray){
    int mode=int(f.geo.x);
    bool coast=mode==1||mode==3;
    float t=f.geo.y;
    // Orbit focuses on the front, the drop or the landslide deposit.
    vec3 focusPoint=vec3(-23.,2.,-2.);
    vec3 orbit=vec3(1.15,.222,58.); // azimuth, elevation, distance
    if(mode==2){focusPoint=vec3(0.,4.,-13.);orbit=vec3(.23,.159,39.);}
    if(mode==3){focusPoint=vec3(-5.,1.,-6.);orbit=vec3(1.01,.381,71.);}
    if(mode==4){focusPoint=vec3(-26.,4.,1.);orbit=vec3(.73,.27,61.);}
    orbit.x+=f.geo.z;
    orbit.y=clamp(orbit.y+f.geo.w,-.2,1.51);
    orbit.z*=clamp(f.geoView.x,.10,2.3);
    vec3 offset=vec3(sin(orbit.x)*cos(orbit.y),sin(orbit.y),cos(orbit.x)*cos(orbit.y));
    vec3 ro=focusPoint+offset*orbit.z;
    vec4 below=geoCell(ro.xz,false);
    ro.y=max(ro.y,below.x+below.y+1.32);
    vec3 forward=normalize(focusPoint-ro);
    vec3 right=normalize(cross(forward,vec3(0.,1.,0.)));
    vec3 rd=mat3(right,cross(right,forward),-forward)*ray;
    vec3 sun=normalize(coast?vec3(-.75,.28,-.67):vec3(.60,.63,.42));

    vec2 velocity=vec2(f.meteo.y,-f.meteo.z);
    float windSpeed=length(velocity);
    vec2 windDir=windSpeed>.001?velocity/windSpeed:vec2(0.,1.);
    float power=(coast?1.:.39)*clamp(.18*windSpeed,.0,1.62);

    // Find first intersection with the combined height field. One march
    // handles both materials; refine the bracket before evaluating BRDFs.
    float d=.08, front=0.,back=0.,positive=1.,negative=1.;
    bool found=false;
    int quality=int(f.state.w);
    int budget=36+quality*9;
    int remaining=5+quality;
    vec3 p=ro;
    for(int i=0;i<budget;i++){
        p=ro+rd*d;
        vec4 cell=geoCell(p.xz,false);
        float gap=p.y-cell.x-cell.y;
        if(abs(gap)<2.){
            float small=geoSwell(p.xz,t,windDir,power).x*smoothstep(.05,.85,cell.y);
            float rough=(geoNoise(p.xz*1.32)-.5)*.52*smoothstep(.5,4.,cell.x);
            gap-=small+rough;
        }
        if(gap<0.){back=d;negative=-gap;found=true;}
        else {front=d;positive=gap;}
        if(found){
            if(remaining--==0||abs(gap)<.001)break;
            float fraction=positive/max(1.e-6,positive+negative);
            d=mix(front,back,clamp(fraction,.17,.83));
        }else{
            float stepSize=clamp(gap/(.73+abs(rd.y)),.41,8.);
            if(rd.y>.0&&gap>24.)break;
            d+=stepSize;
            if(d>max(149.,orbit.z+94.))break;
        }
    }
    vec3 farColor=geoAir(rd,sun,coast,!found);
    if(coast&&rd.y<0.){
        vec3 sea=geoAir(vec3(rd.x,-rd.y,rd.z),sun,true,false);
        farColor=mix(farColor,mix(sea,vec3(.013,.09,.135),sat(-2.7*rd.y)),smoothstep(0.,.047,-rd.y));
    }
    float shower=coast?0.:smoothstep(.83,.99,f.meteo.w);
    vec3 precipitation=vec3(0.);
    if(shower>.01){
        bool frost=f.meteo.x<.5;
        float amount=fallingMatter(ro,rd,found?d:400.,velocity,t,1000.,frost?1:0,false);
        precipitation=(frost?vec3(.76,.81,.86):vec3(.243,.304,.355))*amount*shower;
    }
    if(!found)return farColor+precipitation;
    vec4 col=geoCell(p.xz,false);
    vec4 ext=geoCell(p.xz,true);
    vec2 e=vec2(.99,0.);
    vec2 l=geoCell(p.xz-e.xy,false).xy,r=geoCell(p.xz+e.xy,false).xy;
    vec2 b=geoCell(p.xz-e.yx,false).xy,a=geoCell(p.xz+e.yx,false).xy;
    vec2 slope=vec2(r.x-l.x,a.x-b.x)*.505;
    vec2 total=slope+vec2(r.y-l.y,a.y-b.y)*.505;
    vec3 n=normalize(vec3(-slope.x,1.,-slope.y));
    float footprint=max(.002,d*2.*f.eye.w/f.screen.y);
    float texel=detailFootprint(footprint,dot(n,rd));
    float details=1.-smoothstep(.10,.43,texel);
    float wet=sat(ext.y+smoothstep(.0,.07,col.y));

    // Soft contact shadows from the evolving relief, plus short-range AO.
    float visibility=1.;
    float distanceToLight=1.3;
    for(int j=0;j<4+quality;j++){
        vec3 samplePos=p+sun*distanceToLight;
        float rise=samplePos.y-geoCell(samplePos.xz,false).x;
        visibility=min(visibility,sat(.32+4.*rise/distanceToLight));
        distanceToLight*=1.85;
    }
    float ao=1.-.48*sat(.47*(l.x+r.x+b.x+a.x-4.*col.x));
    vec3 direction=vec3(1.12,.91,.65)*visibility;
    vec3 ambient=vec3(.17,.216,.265)*ao;

    // Strata follow the vertical coordinate even on the steepest faces.
    vec2 stone=vec2(p.x+.71*p.z,p.y*1.92+.34*p.z-.18*p.x);
    float folds=geoField(stone*.65);
    vec4 grit=microBands(p,texel,.85,4.,vec3(.0));
    float grain=.5+grit.w;
    float veins=abs(geoField(stone*vec2(1.43,.48)+folds)-.52);
    float sand=coast?smoothstep(.72,.96,n.y)*(1.-smoothstep(1.6,6.,col.x)):0.;
    float plants=smoothstep(.54,.94,n.y)*smoothstep(.42,1.8,col.x)
                *smoothstep(.32,.64,geoField(p.xz*.19)+.18*(grain-.5));
    vec3 rock=mix(vec3(.068,.053,.047),vec3(.46,.35,.24),folds*folds*1.42);
    rock*=.49+.51*smoothstep(.004,.062,veins);
    rock=mix(rock,vec3(.58,.395,.223)*(.72+.43*folds),sand);
    rock=mix(rock,vec3(.028,.068,.023)*(.55+grain),plants);
    if(mode==4){
        float disturbed=smoothstep(.04,.59,abs(ext.w));
        vec3 debris=mix(vec3(.167,.076,.034),vec3(.296,.179,.082),step(0.,ext.w));
        rock=mix(rock,debris*(.21+folds+.45*grain)*(.61+veins),disturbed);
    }
    rock*=1.+details*(grain-.5)*mix(.91,.61,sand);
    rock*=1.-.54*wet;
    vec3 tangent=grit.xyz-n*dot(n,grit.xyz);
    n=normalize(n+vec3(folds-.5,0.,veins-.14)*mix(.91,.14,sand)*details
                 -tangent*mix(.34,.13,sand)*(1.-.42*wet));
    vec3 color=rock*(ambient+direction*sat(dot(sun,n)));
    color+=direction*wet*.24*pow(sat(dot(reflect(rd,n),sun)),52.);
    if(col.y>.004){
        float depth=col.y;
        float speed=length(col.zw);
        float fall=0.;
        if(mode==2){
            fall=(1.-smoothstep(7.,10.,abs(p.x)))*(1.-smoothstep(2.,8.,abs(p.z+18.)))
                 *smoothstep(.20,.82,length(total));
        }
        // Wind ripples and velocity-oriented small-scale disturbances.
        vec2 q=p.xz;
        q-=.18*velocity*t;
        vec3 fluidNormal=normalize(vec3(-total.x,1.,-total.y));
        float pixelSize=detailFootprint(footprint,dot(fluidNormal,rd));
        float k=mix(geoNoise(q*1.63+vec2(0.,t*.37)),.5,smoothstep(.065,.24,pixelSize));
        vec4 ripples=microBands(vec3(q.x,p.y,q.y),pixelSize,.64,4.,vec3(.0,t*.32,.0));
        float ripple=.5+ripples.w;
        vec2 wind=geoSwell(p.xz,t,windDir,power).yz*smoothstep(.05,.85,depth);
        wind+=vec2(k-.50,ripple-.5)*(.07+.075*details);
        wind+=ripples.xz*(.045+.058*power);
        vec3 wn=normalize(vec3(-total.x-wind.x,1.,-total.y-wind.y));
        vec3 reflected=reflect(rd,wn);
        vec3 sky=geoAir(reflected,sun,coast,false);
        float occluded=0.,rs=1.8;
        for(int j=0;j<3+quality;j++){
            vec3 test=p+reflected*rs;
            float block=geoCell(test.xz,false).x-test.y;
            occluded=max(occluded,smoothstep(-.07,.09,block/rs));
            rs*=2.08;
        }
        sky=mix(sky,vec3(.035,.054,.049),occluded);
        float fresnel=.022+.978*pow(1.-sat(-dot(wn,rd)),5.);
        vec3 transmittance=exp(-vec3(.82,.31,.22)*depth*(1.22+ext.z*2.3));
        vec3 scatter=mix(vec3(.004,.094,.123),vec3(.16,.117,.063),ext.z);
        vec3 floorLight=color*(1.+.44*ripple);
        vec3 fluid=mix(scatter*(.48+.69*visibility),floorLight,transmittance);
        fluid=mix(fluid,sky,fresnel);
        fluid+=direction*pow(sat(dot(reflected,sun)),340.)*2.6*(1.-occluded);

        // White water is driven by the solver's foam, shallows and shear.
        // Crossfade two advected samples. The reset falls on the zero of
        // each phase so no foam streak snaps backward once per period.
        float phase=fract(.72*t);
        vec2 flow=p.xz-col.zw*.32*phase;
        vec2 stream=mix(flow,vec2(p.x,.19*p.y+1.9*t),fall);
        float froth=geoField(stream*1.4+k*.47);
        vec2 flowNext=p.xz-col.zw*.32*fract(phase+.5);
        vec2 alternate=mix(flowNext,vec2(p.x,.19*p.y+1.9*t),fall);
        froth=mix(froth,geoNoise(alternate*1.4+k*.47),abs(phase*2.-1.));
        float crest=sat(ext.x*1.18+.46*(1.-smoothstep(.04,.49,depth))+
                    .35*smoothstep(1.2,6.,speed)*smoothstep(.07,.49,length(total)));
        float frothy=smoothstep(.64,1.20,crest+.93*(froth-.32));
        frothy=max(frothy,fall*sat(.40+froth));
        vec3 foam=mix(vec3(.34,.55,.62),vec3(.90,.98,1.),froth);
        foam*=(ambient+direction*(.34+.57*sat(dot(wn,sun))))*(.72+.58*ripple);
        if(fall>.01){
            float chute=geoField(vec2(p.x*3.1+.19*k,.27*p.y+t*2.7));
            float spray=1.+.49*ripples.w;
            foam=mix(foam,(vec3(.151,.30,.36)*(.46+chute)+vec3(.82)*sq(chute))*spray,fall);
        }
        fluid=mix(fluid,foam,frothy);
        color=mix(color,fluid,smoothstep(.004,.070,depth));
    }
    // Spray localized to the base of the fall, integrated as a short chord.
    if(mode==2){
        vec3 center=vec3(0.,1.4,-12.);
        vec3 dp=ro+rd*clamp(dot(center-ro,rd),0.,d)-center;
        float mist=exp(-dot(dp*dp,vec3(.011,.14,.026)));
        color=mix(color,vec3(.70,.86,.95),mist*(.18+.46*geoNoise(dp.xy*.72-t)));
    }
    float haze=1.-exp(-(.00047+.00037*f.meteo.w)*d);
    float edge=smoothstep(92.,128.,max(abs(p.x),abs(p.z)));
    if(coast&&col.y>.04)edge=max(edge,smoothstep(82.,134.,d));
    if(shower>.01&&f.meteo.x>=.5&&n.y>.34){
        float splash=impactCrown(p.xz,t,footprint);
        precipitation+=vec3(.30,.38,.445)*splash*shower;
    }
    return precipitation+mix(color,farColor,mix(haze,1.,edge));
}
