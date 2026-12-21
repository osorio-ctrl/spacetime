#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "noise.glsl"
#include "landscape_micro.glsl"
layout(location=0) in vec3 p;
layout(location=1) in vec3 tint;
layout(location=2) in vec2 uv;
layout(location=3) flat in uint mat;
layout(location=4) flat in uint groupId;
layout(location=5) in vec3 sheet;
layout(location=0) out vec4 radiant;
layout(binding=15) uniform sampler2D photo;
#include "city_shadow.glsl"
layout(binding=4) uniform sampler2D eveningGlobe;
#include "arrival.glsl"
#include "painted_sky.glsl"

// All dimensions in metres. Derivatives are evaluated once on entry, before
// branching on material or distance. Use the same thresholds for both edges
// of a feature, even when they fit entirely within a pixel.
float stripe(float x,float halfSize,float pixel){
    return sat(.5+(halfSize+x)/pixel)-sat(.5+(x-halfSize)/pixel);
}
float panel(vec2 q,vec2 extent,vec2 pixel){
    return stripe(q.x,extent.x,pixel.x)*stripe(q.y,extent.y,pixel.y);
}
float periodic(float x,float pitch,float width,float pixel){
    float d=(fract(x/pitch+.5)-.5)*pitch;
    return mix(stripe(d,width*.5,pixel),width/pitch,smoothstep(.28,.88,pixel/pitch));
}
vec4 dice(vec2 key,float salt){
    uvec2 k=uvec2(ivec2(key));
    uint h=k.x*0x9e3779b1u+k.y*0x85ebca77u+uint(salt*15371.0)*0xc2b2ae3du;
    return microValues(h+uvec4(37u,113u,1013u,8693u))+.5;
}
float cloudlet(vec2 q){
    vec2 d=fract(q); d=d*d*(3.-2.*d);
    uvec2 c=uvec2(ivec2(floor(q)));
    const uint x=0x9e3779b1u,y=0x85ebca77u;
    vec4 z=microValues(c.x*x+c.y*y+uvec4(0u,x,y,x+y));
    vec2 row=mix(z.xz,z.yw,d.x);
    return mix(row.x,row.y,d.y);
}

#include "stock.glsl"

// The sky and low skyline are an approximation for glossy surfaces. The
// view-dependent horizon rolls across panes as the observer passes the wall.
vec3 mirrorSky(vec3 r,vec3 sun,float day){
    float y=sat(r.y);
    float mu=sat(dot(r,sun));
    vec3 sky=mix(vec3(.46,.57,.68),vec3(.055,.155,.32),sqrt(y));
    sky+=vec3(1.,.83,.59)*(.21*pow(mu,9.)+2.4*pow(mu,490.));
    return mix(vec3(.035,.041,.05),sky,smoothstep(-.19,.1,r.y))*(.025+.975*day);
}

// Trace the reflected sightline through the vertical height field of the
// current neighbourhood. It resolves building silhouettes outside the
// camera frustum. Wall colour and window interiors are a lighting proxy.
vec3 waterView(vec3 dir,vec3 sun,float day,float wet,float foot){
    vec3 sky=mirrorSky(dir,sun,day);
    if(dir.y>.0&&sun.y>-.20){
        float tint=smoothstep(-.20,-.055,sun.y)*(1.-smoothstep(.06,.87,wet));
        sky=mix(sky,paintedSky(p,dir,sun)*vec3(.66,.85,.96),tint);
    }
    if(!poweredCity())return sky;
    float cloud=.46+cloudlet(dir.xz*4.7-f.sky.w*.003);
    sky=mix(sky,vec3(.27,.306,.35)*(.71+.41*cloud)*(.045+.955*day),wet*.81);
    if(dir.y>.94||foot>2.7)return sky;
    float d=.86;
    vec3 q=p;
    int steps=5+int(f.state.w)*2;
    for(int i=0;i<steps;i++){
        float stepM=.97+d*.62;
        d+=stepM;
        q=p+dir*d;
        float h=roofAt(q.xz);
        if(q.y+.52>h)continue;
        // Refine the first hit for a sharper, more stable reflected edge.
        for(int k=0;k<2;k++){
            stepM*=.5;
            vec3 test=q-dir*stepM;
            if(roofAt(test.xz)>test.y+.52)q=test;
        }
        float along=abs(dir.x)>abs(dir.z)?q.z:q.x;
        vec2 block=vec2(along*.4,q.y/3.2);
        float lit=step(.62,dice(floor(block),.42).y);
        float frame=panel(fract(block)-.5,vec2(.31,.28),vec2(.062+foot*.34));
        vec3 room=vec3(1.,.613,.265)*frame*lit*districtPower(q.xz);
        vec3 wall=vec3(.119,.105,.099)*(.52+.35*cloud);
        wall*=1.-.44*frame;
        vec3 surface=wall*(.085+day)+room*(1.03-.98*day);
        return mix(surface,sky,.085+.66*smoothstep(48.,156.,d));
    }
    return sky;
}

// The expanding ring vanishes before the next droplet in the cell. Its
// radial slope distorts specular and environment reflections together.
vec2 rainRipple(float foot){
    if(foot>.089)return vec2(0.);
    vec2 grid=p.xz*1.41;
    vec4 random=dice(floor(grid),.267);
    float age=fract(f.sky.w*(1.3+.38*random.x)+random.y);
    vec2 q=fract(grid)-.5+(random.zw-.5)*.38;
    float d=length(q);
    float ring=d-age*.32;
    float slope=sin(97.*ring)*exp(-185.*ring*ring)*(1.-age);
    return q/max(.001,d)*slope*(1.-smoothstep(.011,.078,foot));
}

// Staggered masonry, with thin courses fading into their mean coverage.
float blocks(vec2 st,vec2 size,vec2 dp,float joint,float stagger,float seed){
    vec2 q=st/size;
    q.x+=stagger*mod(floor(q.y),2.);
    float mortar=max(periodic(q.x,1.,joint/size.x,dp.x/size.x),
                     periodic(q.y,1.,joint/size.y,dp.y/size.y));
    float finite=1.-smoothstep(.22,.88,max(dp.x/size.x,dp.y/size.y));
    float brick=dice(floor(q),seed).x-.5;
    return (1.-mortar*.41)*(1.+brick*finite*.27);
}
void facade(inout vec3 base,inout vec3 emit,vec2 dp,vec3 reflected,vec3 axis,vec3 sun,float day,float seed,float power){
    const vec2 bay=vec2(2.50,3.20);
    vec2 cell=floor(uv/bay);
    vec2 q=uv-cell*bay;
    float foot=max(dp.x,dp.y);
    float detail=1.-smoothstep(.20,1.65,foot);
    float fine=1.-smoothstep(.035,.32,foot);
    bool office=mat==2u;
    bool shop=mat!=18u&&cell.y==0.;
    float height=max(0.,uv.y);
    float grime=exp(-height*1.38);
    base*=1.-.48*grime;
    if(mat==3u&&fine>0.){
        float masonry=blocks(uv,vec2(.245,.078),dp,.009,.5,seed);
        base*=mix(1.,masonry+.07,fine);
    }else if(mat==1u||mat==2u){
        float seam=max(periodic(uv.x,2.5,.035,dp.x),periodic(uv.y,.8,.012,dp.y));
        base*=1.-.37*seam;
    }
    if(fine>0.){
        float stain=cloudlet(uv*vec2(2.3,.21)+seed*13.);
        base*=1.+(.19+.25*grime)*stain*fine;
    }
    vec4 variation=dice(cell,seed);
    vec2 size=shop?vec2(1.13,1.215):office?vec2(1.12,1.10):
                   mat==3u?vec2(.6,.90):vec2(.73,.9);
    vec2 local=q-vec2(1.25,shop?1.42:1.75);
    float glass=panel(local,size,dp);
    float frame=panel(local,size+.075,dp);
    float reveal=panel(local+vec2(.035,.037),size+.13,dp);
    float frameEdge=frame-glass;
    base*=1.-detail*(.30*reveal+.49*frameEdge);
    // Recess, projected sill contact and a narrow bright upper chamfer.
    if(fine>0.){
        float sill=stripe(local.y+size.y+.087,.049,dp.y)*stripe(local.x,size.x+.17,dp.x);
        float drop=stripe(local.y+size.y+.215,.081,dp.y)*stripe(local.x+.026,size.x+.115,dp.x);
        base*=1.-.43*drop*fine;
        base=mix(base,base*1.12+.058,sill*fine);
    }
    float band=periodic(uv.y-.03,3.20,office?.48:.12,dp.y);
    base*=1.-(office?.43:.19)*band;
    if(shop){
        float sign=stripe(q.y-2.90,.187,dp.y);
        vec3 accent=mix(vec3(.019,.051,.051),vec3(.191,.048,.027),seed);
        base=mix(base,accent,sign*detail);
    }
    float stile=stripe(local.x,office?.023:.032,dp.x);
    float transom=stripe(local.y-size.y*.52,.033,dp.y);
    float frameBar=max(stile,transom)*fine;
    // Fine leaded-glass transoms, with a printed bevel around the frame.
    if(!office && fine>0.){
        float diamond=max(periodic(local.x+.63*local.y,.36,.034,dp.x+.63*dp.y),
                          periodic(local.x-.63*local.y,.36,.034,dp.x+.63*dp.y));
        frameBar=max(frameBar,diamond*smoothstep(.47,.54,local.y)*fine);
    }
    float chamfer=panel(local,size+.113,dp)-frame;
    base=mix(base,vec3(.92,.706,.446),.64*chamfer*fine);
    vec3 trim=office||shop?vec3(.021,.033,.044):mix(vec3(.064,.051,.039),vec3(.46,.43,.38),seed);
    base=mix(base,trim,clamp(frameEdge+glass*frameBar,0.,1.)*fine);
    float pane=glass*(1.-frameBar);
    float fraction=4.*size.x*size.y/(bay.x*bay.y);
    pane=mix(fraction,pane,detail);
    // Reflection, partial blinds, warm room lights. Reflections change with
    // viewing angle while occupancy and blind height remain fixed per bay.
    vec3 gleam=mirrorSky(reflected,sun,day);
    float tilt=reflected.y+(.5-variation.y)*.07;
    float horizon=.025+.11*cloudlet(floor(reflected.xz*27.));
    float reflectance=mix(.08,.46,smoothstep(horizon-.03,horizon+.055,tilt));
    reflectance*=office?1.17:.84;
    float cover=smoothstep(variation.x*2.4-.6,variation.x*2.4-.52,local.y);
    cover*=.81*step(.54,variation.z)*detail;
    if(fine>0.)cover*=1.-.32*periodic(local.y,.052,.019,dp.y);
    float indoor=(.012+.083*variation.y)*(1.-.81*smoothstep(.63,.90,local.y));
    vec3 room=mix(vec3(.31,.89,1.44)*indoor,vec3(.25,.217,.18),cover);
    // A stable mixture of lit and dark rooms. Occupancy varies by floor,
    // and each light has its own switch-on threshold during twilight.
    float floorUse=dice(vec2(cell.y,17.),seed).z;
    float openingTime=.055+.116*(variation.y-.5);
    float artificial=1.-smoothstep(openingTime-.142,openingTime+.036,sun.y);
    float threshold=shop?.23:office?.48+floorUse*.37:.54+floorUse*.32;
    float lit=step(threshold,variation.x);
    vec3 glow=mix(vec3(1.,.427,.115),vec3(1.,.78,.48),variation.w);
    if(office)glow=mix(glow,vec3(.57,.79,1.),smoothstep(.42,.75,variation.z));
    float lamp=lit*(.20+.71*sq(variation.y)+.21*variation.w);
    float distant=shop?.20:office?.088:.074;
    float strength=mix(distant,lamp,detail)*artificial;
    if(detail>0.){
        // Recess into a virtual room. Front bands track the facade while the
        // back wall shifts independently with the viewing direction.
        float lateral=abs(axis.x)>abs(axis.z)?reflected.z:reflected.x;
        vec2 rear=local-vec2(lateral,reflected.y)*(shop?1.16:.54);
        float opening=panel(rear,size*.93,dp+.045);
        float recess=mix(.46,1.,opening);
        room*=recess;
        strength*=mix(1.,recess,detail);
        float brow=smoothstep(.0,.19,size.y-local.y);
        reflectance*=mix(1.,.42+.58*brow,detail);
        if(shop){
            float shelf=periodic(rear.y,.425,.054,dp.y);
            float light=stripe(rear.y-.96,.035,dp.y)*stripe(rear.x,.83,dp.x);
            float display=dice(floor(rear*vec2(4.,2.35)),variation.w).x;
            room+=opening*vec3(.19,.127,.064)*(.29+.44*display-.25*shelf);
            emit+=power*glow*pane*detail*opening*(.76*light+.026*display);
        }
    }
    room=mix(vec3(.028,.069,.114),room,detail);
    base=mix(base,room,pane);
    // Reflected light band and a warm stripe of paper along the sill.
    float ribbon=periodic(uv.x-.69*uv.y,9.3,1.22,dp.x+.69*dp.y);
    emit+=day*pane*vec3(.064,.144,.175)*ribbon*(.21+.79*fine);
    emit+=glow*(shop?.106:.048)*lit*power*pane;
    float drape=1.-.50*cover;
    float shade=1.-.48*smoothstep(.67,1.12,local.y)*detail;
    emit+=pane*(gleam*mix(.22,reflectance*(1.-.57*cover),detail)
       +glow*(mix(.17,lit,detail)*.015+strength*shade*(shop?1.52:1.04))*drape*power);
    emit+=glow*strength*.021*frame*detail*power;
}

// Match Block::lamp in street.hpp. The two lamps on each side of the
// block sit 18 m from its midpoint, 2.215 m in from the poles. Local
// two-dimensional coordinates are across the street and along the road.
vec3 lampRow(vec2 xz,vec2 reflected,float offset,float avenueIndex,
             float vertical,float normalY,float blur,float foot){
    vec2 block=floor((xz-offset)/90.+.5);
    vec2 center=block*90.+offset;
    if(dot(center,center)>=175.*175.)return vec3(0.);
    vec2 q=xz-center;
    float curb=mod(block.x+avenueIndex,3.)<.5?7.5:5.;
    float spacing=curb+.65-2.215;
    float along=18.*(q.y<0.?-1.:1.);
    if(abs(q.x)>spacing+19.||abs(q.y-along)>20.)return vec3(0.);
    float total=0.;
    vec2 aim=reflected*vertical;
    for(int side=-1;side<=1;side+=2){
        vec2 delta=vec2(spacing*float(side),along)-q;
        float d2=dot(delta,delta);
        float beam=1./(1.+d2*.019);
        float pool=beam*beam*(1.-smoothstep(148.,343.,d2));
        vec2 highlight=delta-aim;
        float glint=exp(-dot(highlight,highlight)/(blur+.65*foot*foot));
        vec2 lamp=xz+delta;
        float energy=districtPower(offset==0.?lamp:lamp.yx);
        float streak=exp(-dot(highlight,highlight)/(.58+.18*blur+foot*foot));
        total+=energy*(pool*(.77+normalY*.21)+glint*.29*beam+streak*f.storm.x*2.4);
    }
    float led=.5+.5*sin(dot(center,vec2(.0163,.0481)));
    return total*mix(vec3(1.,.52,.175),vec3(1.,.82,.59),led);
}

vec3 groundLights(vec3 reflection,vec3 base,vec3 n,float foot,float night){
    // Do not project the procedural road grid onto surveys, parks outside
    // a city, or mapped streets whose lamps were not surveyed.
    bool planned=f.geo.w>0.&&f.geo.w<100000.;
    bool painted=mat==10u;
    bool pavement=mat==5u||mat==6u||painted;
    vec3 illumination=vec3(0.);
    if(planned && max(abs(p.x),abs(p.z))<199.){
        float rayLength=7.92/max(.19,reflection.y);
        float blur=6.+.04*rayLength*rayLength;
        vec3 pools=lampRow(p.xz,reflection.xz,0.,0.,rayLength,n.y,blur,foot)
                  +lampRow(p.zx,reflection.zx,45.,1.,rayLength,n.y,blur,foot);
        float height=pavement?1.:1.-smoothstep(1.,10.,p.y);
        illumination+=pools*height*(.46*base+(mat==5u?.018:.004));
    }
    if(pavement){
        float patches=.5+cloudlet(p.xz*.059);
        vec3 spill=mix(vec3(.28,.54,.95),vec3(1.,.52,.23),patches);
        illumination+=districtPower(p.xz)*base*spill*(.052+.066*patches);
        // Retroreflective road paint under low ambient and vehicle light.
        if(painted)illumination+=base*vec3(.12,.125,.13)*districtPower(p.xz);
    }
    return illumination*night;
}

// Centred inside each tile so the height field vanishes before a tile edge.
void asphalt(inout vec3 base,inout vec3 emit,vec3 reflected,vec3 sun,float day,float foot){
    vec2 q=p.xz;
    float oil=cloudlet(q*.48)+.36*cloudlet(q*1.14);
    base*=.92+.37*oil;
    if(foot>.23)return;
    float lod=1.-smoothstep(.047,.23,foot);
    vec2 tile=floor(q/3.8);
    vec4 pick=dice(tile,.817);
    if(pick.x>.67){
        vec2 delta=q-3.8*(tile+.33+.34*pick.yz);
        delta=rotate2(pick.w*TAU)*delta;
        float r=length(delta*vec2(1.,1.42))/(.22+.32*pick.z);
        if(r<1.75){
            float coarse=cloudlet(q*6.);
            float d=r+.68*coarse+.28*cloudlet(q*17.);
            float w=.024+foot*2.22;
            float rim=1.-smoothstep(.012,.081+w,abs(d-.96));
            float hole=1.-smoothstep(.81-w,.96+w,d);
            base*=1.+lod*(.43*rim-.61*hole);
            if(pick.y>.55&&f.storm.x>.01){
                float pool=1.-smoothstep(.47-w,.58+w,d);
                emit+=mirrorSky(reflected,sun,day)*(.105*pool*lod*f.storm.x);
            }
        }
    }
    float joint=abs(cloudlet(q*.85)+.16*cloudlet(q*7.));
    float crack=1.-smoothstep(.001,.009+foot*.66,joint);
    base*=1.-.54*crack*lod*sat(.012/foot);
}

vec3 atmosphere(vec3 col,vec3 dir,float dist,vec3 sun,float day){
    float low=exp(-max(0.,p.y+f.eye.y)*.00116);
    float aerosol=(.000091+.000203*low)*max(dist-24.,0.);
    float haze=1.-exp(-aerosol-.00161*max(min(dist,470.)-15.,0.));
    haze*=.51+.49*day;
    float beam=pow(sat(dot(dir,sun)),7.);
    vec3 air=vec3(.285,.414,.66)+beam*vec3(.51,.36,.23);
    vec3 dusk=vec3(.64,.195,.185)*(.54+beam)*exp(-sq(sun.y/.155));
    return mix(col,mix(vec3(.012,.021,.043),air,day)+dusk,haze);
}

void main(){
    vec3 dv=p-f.eye.xyz;
    float distanceM=max(.001,length(dv));
    vec3 ray=dv/distanceM;
    vec3 sun=f.skySun.xyz;
    float day=smoothstep(-.185,.162,sun.y);
    vec3 du=dFdx(p),dvScreen=dFdy(p);
    vec2 fw=max(fwidth(sheet.xy),vec2(.000001));
    vec2 dp=max(fwidth(uv),vec2(.0003));
    // Fade passing traffic along the short camera boom, including the
    // inside of a vehicle when it crosses the third-person camera.
    if(f.geoView.w>0. && groupId>0u && groupId<=48u){
        float fade=smoothstep(f.focus.w-.2,f.focus.w+1.4,dot(dv,f.forward.xyz));
        float threshold=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
        if(fade<=threshold)discard;
    }
    float foot=max(.0003,max(length(du),length(dvScreen)));
    vec3 n=cross(du,dvScreen);
    n=dot(n,n)>1.e-25?normalize(n):vec3(0.,1.,0.);
    if(dot(n,ray)>0.)n=-n;
    if(mat==14u||mat==19u){
        // Photogrammetry and scans retain their baked illumination.
        sun=normalize(bakedCitySun);
        vec3 rgb=mat==19u?texture(photo,uv).rgb:tint;
        vec3 color=.80*pow(clamp(rgb,0.,1.),vec3(2.2));
        if(f.geoView.x>0.){
            // A nadir photograph contains roof and ground but has no
            // texels for vertical facades. Fade to synthetic cladding.
            float vertical=1.-smoothstep(.08,.45,abs(n.y));
            vec2 wall=vec2(abs(n.z)>abs(n.x)?p.x:p.z,p.y);
            vec3 siding=vec3(.32,.303,.263)*(.82+.18*sat(dot(n,sun)));
            siding*=1.-.32*periodic(wall.y,.22,.014,foot);
            float glass=panel(vec2(2.8,3.1)*(fract(wall/vec2(2.8,3.1))-.5),vec2(.49,.66),vec2(foot));
            siding=mix(siding,vec3(.055,.097,.14),glass*(1.-smoothstep(.5,1.7,foot)));
            float ground=f.geo.w==100001.?9.:f.geo.w==100002.?1.:1.;
            if(f.geo.w==100007.||f.geo.w==100008.){
                float across=dot(p.xz,vec2(.615,-.7885));
                vec2 wallUV=vec2(dot(p.xz,vec2(.7885,.615))/72.+.5,p.y/36.);
                vec4 samples=texture(shadowHeight,wallUV);
                siding=mix(siding,.8*pow(samples.rgb,vec3(2.2)),samples.a);
                // At ground level, street furniture occupies only a few
                // samples. Limit vertical streaks outside measured walls.
                float facade=smoothstep(6.,9.,across);
                vec3 muted=.56*pow(textureLod(photo,uv,4.).rgb,vec3(2.2));
                color=mix(color,muted,vertical*(1.-facade));
                vertical*=facade;
            }else vertical*=smoothstep(ground+1.35,ground+2.5,p.y);
            color=mix(color,siding,vertical);
        }
        float y=dot(color,vec3(.21,.72,.07));
        color=mix(vec3(y),color,1.21)*(.91+.18*smoothstep(.14,.21,y));
        if(foot<.075)color*=1.+.14*cloudlet(p.xz*vec2(19.,47.)+p.y*31.)*(1.-smoothstep(.01,.075,foot));
        radiant=vec4(atmosphere(color,ray,distanceM,sun,1.),.0);
        return;
    }
    vec3 base=pow(clamp(tint,0.,1.),vec3(2.2));
    float power=groupId>0u&&groupId<64u?1.:districtPower(p.xz);
    if(groupId>=64u&&abs(f.shifts[groupId].w)>.001)power=0.;
    float wet=poweredCity()&&f.transit.x==0.?sat(f.storm.x):0.;
    vec3 emit=vec3(0.);
    vec3 reflection=reflect(ray,n);
    if(wet>.01&&groupId==0u&&n.y>.55&&foot<.089){
        float cover=smoothstep(-.47,-.02,p.y-roofAt(p.xz));
        wet*=cover;
        float splash=impactCrown(p.xz,f.sky.w,foot)*wet;
        emit+=vec3(.47,.66,.81)*splash*(.096+.48*day);
    }
    float visibility=cityShadow(p,n)*(1.-.73*wet);
    float ao=1.;
    float spec=.018;
    float gloss=22.;
    float fine=1.-smoothstep(.029,.24,foot);
    bool wall=mat==1u||mat==2u||mat==3u||mat==18u;
    bool rough=wall||mat==4u||mat==5u||mat==6u||mat==7u||mat==8u||mat==11u||mat==16u;
    float seed=fract(dot(tint,vec3(1.63,6.73,4.27)));
    if(rough&&fine>0.){
        vec4 grit=microBands(p,foot,1.67,4.,vec3(seed));
        float bump=wall?.012:mat==6u?.018:.027;
        vec3 gradient=grit.xyz-n*dot(grit.xyz,n);
        n=normalize(n-bump*gradient);
        base*=1.+(wall?.12:.22)*grit.w;
    }
    if(mat==31u){
        // Pigment printed on folded paper, lit by the same sky as the town.
        vec3 dye=mix(vec3(dot(tint,vec3(.25,.65,.10))),tint,1.36);
        vec3 paint=mix(dye,floor(dye*9.+.5)/9.,.55);
        base=pow(clamp(paint*.93+vec3(.105,.078,.053),.05,1.),vec3(1.88));
        base*=1.+.19*cloudlet(uv*vec2(63.,18.))*(1.-smoothstep(.006,.04,foot));
        spec=.001;
    }else if(mat==32u){
        // Bound spines on the recessed shelf backing. Dividers are physical.
        vec2 cell=uv*vec2(10.,2.5);
        vec2 st=fract(cell);
        float k=fract(dot(floor(cell),vec2(.618,.337)));
        float h=.64+.29*fract(k*37.);
        vec3 dye=mix(vec3(.042,.133,.13),vec3(.36,.076,.03),step(.44,k));
        dye=mix(dye,vec3(.57,.31,.126),step(.83,k));
        float foil=stripe(st.y-h+.108,.022,dp.y*2.5)+stripe(st.y-.115,.026,dp.y*2.5);
        dye+=vec3(.47,.31,.105)*foil;
        float fillBook=panel(st-vec2(.5,.5*h),vec2(.45,.5*h),dp*vec2(10.,2.5));
        base=mix(vec3(.029,.012,.011),dye*(.63+.56*k),mix(fillBook,.64,smoothstep(.02,.11,foot)));
    }else if(wall){
        facade(base,emit,dp,reflection,n,sun,day,seed,power);
        ao*=.63+.37*smoothstep(-.1,2.1,uv.y);
    }else if(mat==4u){
        float seams=periodic(uv.x,.66,.017,dp.x);
        float pitch=periodic(uv.y,.33,.023,dp.y);
        float joint=periodic(uv.y,4.,.034,dp.y);
        float shingle=smoothstep(.09,.34,tint.r-tint.b);
        base*=(1.-.21*seams-.19*mix(joint,pitch,shingle))*(1.+.24*cloudlet(uv*.67));
        spec=.041;
    }else if(mat==5u){
        asphalt(base,emit,reflection,sun,day,foot);
        base=base*vec3(.94,1.02,1.09)+vec3(.025,.023,.027);
        float joint=max(periodic(uv.x,3.75,.028,dp.x),periodic(uv.y,5.,.025,dp.y));
        base*=1.-.62*joint;
        spec=.029;
        gloss=48.;
    }else if(mat==6u){
        base*=blocks(uv,vec2(.60,.45),dp,.013,.5,.718);
        float seam=max(periodic(uv.x,3.,.019,dp.x),periodic(uv.y,2.7,.019,dp.y));
        base*=1.-.53*seam;
    }else if(mat==7u||mat==8u){
        float patches=cloudlet(p.xz*.34)+.42*cloudlet(p.xz*1.76);
        base*=1.+patches*vec3(.88,.56,.61);
        spec=.002;
        if(mat==7u&&fine>0.){
            float blades=cloudlet(p.xz*vec2(28.,13.));
            base*=1.+blades*fine*vec3(.72,.62,.32)*(1.-smoothstep(.009,.023,foot));
        }
    }else if(mat==9u){
        float leaf=microLattice(p*2.18).w;
        base*=.83+leaf*vec3(.86,.67,.48);
        if(foot<.08)base*=1.+.82*microBands(p,foot,5.,2.,vec3(0.)).w;
        ao*=.73+.27*sat(n.y);
        emit+=base*vec3(1.16,.89,.31)*sat(-dot(n,sun))*.53*visibility*day;
        spec=.009;
    }else if(mat==10u){
        spec=.06;
        gloss=87.;
    }else if(mat==11u){
        base*=.94+.24*cloudlet(uv*.71);
        base*=1.-.24*periodic(uv.y,1.41,.017,dp.y);
    }else if(mat==12u){
        float fresnel=pow(1.-sat(-dot(n,ray)),5.);
        emit+=mirrorSky(reflection,sun,day)*(.043+.154*fresnel);
        spec=.19;
        gloss=177.;
    }else if(mat==13u){
        vec3 wave=vec3(p.x,.47*f.sky.w,p.z);
        vec3 ripples=microBands(wave,foot,.27,4.,vec3(.0)).xyz;
        vec2 wind=ripples.xz*(.047+.21*f.transit.z)+rainRipple(foot)*wet*.082;
        n=normalize(n+vec3(wind.x,0.,wind.y));
        float fresnel=.034+.82*pow(1.-sat(-dot(n,ray)),4.);
        if(poweredCity())fresnel=.23+.65*pow(1.-sat(-dot(n,ray)),2.3);
        emit+=waterView(reflect(ray,n),sun,day,wet,foot)*fresnel;
        base*=1.-fresnel;
        spec=.60;
        gloss=260.;
    }else if(mat==15u){
        float knots=cloudlet(uv*.79);
        float fiber=cloudlet(uv*vec2(26.,1.2)+knots);
        base*=1.+.37*knots+.45*fiber*(1.-smoothstep(.004,.025,foot));
        spec=.023;
    }else if(mat==16u){
        base*=blocks(uv,vec2(.52,.32),dp,.021,.5,seed);
        base*=1.+.22*cloudlet(uv*3.);
    }else if(mat==17u){
        float light=1.-smoothstep(-.061,.117,sun.y);
        emit+=power*base*(1.3+light*(tint.g>.85&&tint.r>.85?9.7:3.8));
        base*=mix(.023,1.,power);
    }
    if(wet>.001&&groupId==0u&&(mat==5u||mat==6u||mat==10u)&&n.y>.72){
        float field=cloudlet(p.xz*.55)+.24*cloudlet(p.xz*2.03)+.11*cloudlet(p.xz*9.);
        float pond=wet*smoothstep(.34-.51*wet,.425-.51*wet,field);
        if(mat==6u)pond*=.42;
        base*=1.-.36*wet-.28*pond;
        if(pond>.018){
            vec2 slope=rainRipple(foot)*.104;
            vec3 mirrorNormal=normalize(mix(n,vec3(0.,1.,0.),.91)+vec3(slope.x,0.,slope.y));
            reflection=reflect(ray,mirrorNormal);
            float sheen=.072+.73*pow(1.-sat(-dot(ray,mirrorNormal)),3.);
            emit+=pond*sheen*waterView(reflection,sun,day,wet,foot);
            n=normalize(mix(n,mirrorNormal,pond));
            gloss=mix(gloss,347.,pond);
            spec+=.38*pond;
        }
    }
    float night=1.-smoothstep(-.083,.147,sun.y);
    if(night>.001 && !wall && mat!=17u && mat!=13u && mat!=4u)
        emit+=groundLights(reflection,base,n,foot,night);
    float direct=sat(dot(n,sun))*visibility;
    if(mat!=13u&&mat!=28u){
        direct=mix(direct,.13*smoothstep(.012,.10,direct)+.38*smoothstep(.16,.24,direct)
                        +.49*smoothstep(.57,.67,direct),.74);
        printStock(base,emit,fw,dp,foot,direct,day,seed);
    }
    float skylight=.52+.48*n.y;
    vec3 fill=mix(vec3(.188,.119,.137),vec3(.255,.383,.634),skylight);
    fill*=ao*(.73+.27*visibility);
    vec3 sunlight=mix(vec3(1.,.53,.22),vec3(1.19,.988,.702),smoothstep(.08,.61,sun.y));
    vec3 halfVec=sun-ray;
    float specular=spec*pow(sat(dot(n,halfVec)*inversesqrt(max(1.e-6,dot(halfVec,halfVec)))),gloss);
    // Preserve separation between trees, masonry and the road at night.
    vec3 moon=normalize(vec3(-sun.x,.47,-sun.z));
    vec3 lunar=vec3(.028,.047,.085)*(.50+.75*skylight+.51*sat(dot(n,moon)));
    if(f.geo.w<0.)lunar*=vec3(2.05,2.14,2.76); // Dark forests receive stronger sky fill.
    float solar=smoothstep(-.04,.143,sun.y);
    vec3 color=base*mix(lunar,fill,day)+(base+specular)*sunlight*direct*solar+emit;
    if(mat==28u)color=vec3(.025,.019,.041)*(.17+day);
    if(f.geo.w>0.&&f.geo.w<100000.){
        // Warm pools of light on both levels of the reading room.
        vec3 room=p-vec3(-45.,f.gas.x,180.);
        if(abs(room.x)<10.9&&abs(room.z)<12.84&&room.y>-.02&&room.y<10.6){
            float dz=room.z+1.25-clamp(round((room.z+1.25)/5.75),-1.,1.)*5.75;
            vec3 l=vec3(3.57-abs(room.x),1.44-room.y,-dz);
            float dist=dot(l,l);
            vec3 warm=vec3(1.,.584,.262);
            color+=base*warm*power*(.215+1.17/(.62+dist)+.54/(1.+abs(room.y-6.)));
            color+=base*vec3(1.,.78,.48)*day*1.16/(1.+.19*max(0.,room.z+12.));
        }
        if(f.shifts[59].w>.5&&distanceM<20.){
            for(int i=59;i<=61;i++){
                vec3 l=f.shifts[i].xyz-p;
                float dist=dot(l,l);
                float light=(.35+.65*sat(dot(n,l)*inversesqrt(.01+dist)))/(1.+dist);
                color+=power*base*vec3(1.32,.77,.38)*light*4.6*f.shifts[i].w;
            }
        }
    }
    // Pendant lights in the two bays of the furnished house. Soft falloff
    // on the folded walls, the rug and the furniture under each shade.
    if(f.geo.w>0.&&f.geo.w<100000.&&abs(p.x-45.)<8.85&&abs(p.z-90.)<6.79){
        if(p.y<f.geoView.z+.05){
            vec2 t=abs(p.xz-vec2(43.19,92.59));
            float shadow=length(max(t-vec2(.37,.88),0.));
            float sofa=length(max(abs(p.xz-vec2(41.4,92.59))-vec2(.52,1.66),0.));
            base*=.41+.59*smoothstep(.0,.31,min(shadow,sofa));
            color*=.53+.47*smoothstep(.0,.38,min(shadow,sofa));
        }
        vec3 l=vec3(45.+sign(p.x-45.)*3.45,f.geoView.z+2.1,92.56)-p;
        float d2=dot(l,l);
        float spot=.15+.85*smoothstep(.12,.68,l.y*inversesqrt(.001+d2));
        color+=power*base*vec3(1.72,.811,.263)*spot*(.29+.71*sat(dot(n,l)*inversesqrt(.001+d2)))
               *4.65/(1.+d2)*smoothstep(-1.,0.,p.y-f.geoView.z);
    }
    color=atmosphere(color,ray,distanceM,sun,day);
    color=cityWeather(color,ray,distanceM);
    if(f.transit.y>700.){
        float outside=smoothstep(570.,2100.,length(p.xz));
        float altitude=smoothstep(1150.,6900.,f.transit.y);
        float alpha=mix(altitude,1.,outside*smoothstep(700.,1100.,f.transit.y));
        if(alpha>0.)color=mix(color,descentSurface(f.eye.xyz,ray,sun,color),alpha);
    }
    float defocus=f.geoView.w>0.?smoothstep(f.focus.w+1.,f.focus.w+23.,distanceM):0.;
    radiant=vec4(max(vec3(0.),color),.81*defocus);
}
