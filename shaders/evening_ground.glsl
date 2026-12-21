// Local dusk and night studies. Distances in metres. Each group of distant
// houses, trees and lights occupies its own cylindrical layer around the site.
float duskRange(vec3 eye,vec3 ray,float radius){
    float a=max(.000001,dot(ray.xz,ray.xz));
    float b=dot(eye.xz,ray.xz);
    return (sqrt(max(0.,b*b+a*(radius*radius-dot(eye.xz,eye.xz))))-b)/a;
}

vec3 duskLight(float id){
    return mix(vec3(1.,.48,.11),vec3(.78,.89,1.),smoothstep(.26,.81,hash(id+41.)));
}

vec3 duskTown(vec3 color,vec3 eye,vec3 ray,float radius,float rows,float day,bool houses){
    float t=duskRange(eye,ray,radius);
    vec3 p=eye+ray*t;
    if(p.y>radius*.31||p.y<0.)return color;
    if(houses&&p.y<1.12+.77*fieldNoise(p.xz*.36))
        color=mix(vec3(.003,.004,.005),vec3(.039,.072,.022),day);
    float a=atan(p.x,-p.z)/TAU;
    float q=a*rows;
    float id=mod(floor(q),rows)+rows;
    float u=fract(q);
    float h=hash(id*31.);
    float span=radius*TAU/rows;
    float top=houses?3.7+3.1*h:radius*(.022+.112*h*h+.038*hash(id+3.));
    float pitch=houses?max(0.,.5-abs(u-.5))*4.9:0.;
    float roof=top+pitch;
    if(!houses&&u>.37&&u<.64)roof+=2.6;
    if(houses&&h>.6&&u>.16&&u<.22)roof=top+2.5;
    bool solid=u>(houses?.089:.015)&&u<.965&&p.y<roof;
    vec3 wall=mix(vec3(.002,.003,.005),vec3(.13,.135,.136),day)*(.51+.69*h);
    if(p.y>top-.18)wall*=.42;
    vec2 uv=vec2(u*span/2.65,p.y/3.18);
    vec2 pane=abs(fract(uv)-.5);
    float room=hash(id*9.2+floor(uv.x)+floor(uv.y)*17.);
    if(room>.77&&p.y>.91&&p.y<top-.35){
        float lit=1.-smoothstep(.09,.24,max(pane.x,pane.y));
        wall+=lit*duskLight(id+99.*room)*(.32+1.35*hash(739.*room))*(1.-day);
    }
    if(solid)color=wall;
    return color;
}

// Broken outline of foliage, in a closer layer than the town.
vec3 duskCanopy(vec3 color,vec3 eye,vec3 ray,float radius,float day,float scale){
    vec3 p=eye+ray*duskRange(eye,ray,radius);
    if(p.y<0.||p.y>16.*scale)return color;
    float x=atan(p.x,-p.z)*radius;
    float field=fieldDetail(p.xz*.16);
    float cell=floor(x/6.);
    float h=scale*(1.9+9.*hash(cell+9.))*smoothstep(.22,.56,field);
    vec2 q=vec2(mod(x,6.)-3.,p.y-.68*h);
    float leaf=fieldDetail(p.xy*1.56+p.zy*.68);
    float crown=length(q*vec2(1.14,1.))-.37*h+.96*(leaf-.5);
    if((crown<.0||(abs(q.x)<.11&&q.y<0.))&&h>.84)
        color=mix(vec3(.00052,.001,.0011),vec3(.024,.066,.017),day)*(.4+leaf);
    return color;
}

// Signed distance in the plane through each post. The globe itself is
// intersected as a sphere, retaining its silhouette at oblique angles.
vec3 parkLamp(vec3 color,vec3 eye,vec3 ray,vec3 center,float r,bool pendant,float day){
    vec3 v=center-eye;
    float t=dot(v,ray);
    if(t<=0.)return color;
    float d=length(v-ray*t)/r;
    float pixel=max(.008,t*(2.*f.eye.w/f.screen.y)/r);
    float shaft=center.x+(pendant?1.85*r:0.);
    float st=dot(vec2(shaft,center.z)-eye.xz,ray.xz)/max(.00001,dot(ray.xz,ray.xz));
    vec3 foot=eye+ray*st;
    float lateral=length(foot.xz-vec2(shaft,center.z))/r;
    float up=(foot.y-center.y)/r;
    float metal=.003+.051*day;
    float postWidth=pendant?.174:.21;
    if(st>0.&&foot.y>0.&&up<(pendant?1.57:-.76)&&lateral<postWidth)
        color=vec3(.70,.78,.88)*metal*(.52+1.1*lateral/postWidth);
    if(pendant&&abs(ray.z)>.001){
        vec2 local=(eye.xy+ray.xy*(v.z/ray.z)-center.xy)/r;
        if((local.x>-.57&&local.x<2.06&&abs(local.y-1.45)<.108)
          ||(abs(local.x)<.105&&local.y<1.48&&local.y>.87)
          ||(abs(local.x)<.56&&abs(local.y-.96)<.11))
            color=vec3(.71,.77,.82)*metal;
    }
    if(d<1.+pixel){
        float shade=sqrt(max(.0,1.-d*d));
        vec3 globe=mix(vec3(.95,.59,.15),vec3(4.95,3.11,.55),shade);
        globe=mix(globe,vec3(.41,.431,.402)*(.65+shade),day);
        color=mix(color,globe,1.-smoothstep(1.-.48*pixel,1.+.48*pixel,d));
    }
    return color+(1.-day)*vec3(.39,.22,.037)*exp(-.88*d)/(1.+pixel);
}

vec3 duskPark(vec3 eye,vec3 ray,float day,bool pendant,vec3 sky){
    vec3 color=duskTown(sky,eye,ray,pendant?117.:89.,40.,day,true);
    color=duskCanopy(color,eye,ray,pendant?83.:65.,day,pendant?.76:.89);
    if(ray.y<-.0001){
        vec2 p=eye.xz-eye.y/ray.y*ray.xz;
        if(length(p)<(pendant?117.:89.)){
            float grit=fieldNoise(p*14.);
            float grass=fieldDetail(p*1.3);
            float path=1.-smoothstep(1.43,1.71,abs(p.x+.12*p.y+.14*grass));
            float breaks=.26+.57*grit+.73*grass;
            breaks*=.36+1.23*fieldNoise(p*.45+.3*grit);
            breaks*=.36+.91*smoothstep(0.,11.,24.-length(p));
            vec3 turf=mix(vec3(.037,.017,.006),vec3(.094,.121,.028),day);
            vec3 stones=mix(vec3(.054,.038,.028),vec3(.28,.241,.19),day);
            color=mix(turf,stones,path)*breaks;
        }
    }
    if(!pendant){
        for(int i=3;i>=0;--i){
            float z=-11.2-17.*float(i);
            color=parkLamp(color,eye,ray,vec3(-2.21-.12*z,4.,z),.25,false,day);
            color=parkLamp(color,eye,ray,vec3(2.17-.12*z,3.73,z+3.1),.25,false,day);
        }
    }else color=parkLamp(color,eye,ray,vec3(-.132,3.51,-4.13),.316,true,day);
    return color;
}

vec3 quayLights(vec3 p,float r,float day,bool water,float rough){
    float u=atan(p.x,-p.z)*r/13.;
    float id=floor(u);
    float h=1.7+hash(id+14.)*4.2;
    vec2 q=vec2((fract(u)-.5)*13.,p.y-h);
    q.y*=water?.104:1.;
    float d=dot(q,q);
    float lamp=.081+sq(hash(id*37.))*4.;
    float shape=exp(-d*(water?.39:1.63))+.052*exp(-d*.036);
    return duskLight(id)*lamp*shape*(1.-day)*(water?.225*rough:1.);
}

vec3 duskRiver(vec3 eye,vec3 ray,float day,float time,vec3 sky){
    const float radius=347.;
    vec3 bank=eye+ray*duskRange(eye,ray,radius);
    vec3 color=duskTown(sky,eye,ray,radius,85.,day,false);
    if(bank.y>0.){
        if(bank.y<1.8)color=vec3(.004,.005,.006)+.062*day;
        color+=quayLights(bank,radius,day,false,1.);
    }else{
        vec3 hit=eye-ray*(eye.y/ray.y);
        float swell=fieldNoise(hit.xz*vec2(.13,.37)+vec2(time*.12,time*.19));
        float ripple=fieldNoise(hit.xz*vec2(.53,2.71)+swell-time*.41);
        float rough=fieldNoise(hit.xz*vec2(1.93,6.4)+ripple+time*.36);
        vec3 mirrored=bank;
        mirrored.y=abs(bank.y)*(.39+.53*ripple);
        mirrored.xz+=vec2(ripple-.5,swell-.5)*(.69+.106*mirrored.y);
        vec3 skyLight=mix(vec3(.021,.030,.044),vec3(.42,.48,.56),day);
        vec3 reflection=duskTown(skyLight,eye,normalize(mirrored-eye),radius,85.,day,false);
        float glints=sq(.17+.88*rough+.61*ripple);
        float attenuation=exp(-.02*mirrored.y);
        color=vec3(.001,.002,.004)+reflection*(.047+.16*attenuation)*glints;
        color+=quayLights(mirrored,radius,day,true,glints)*attenuation;
        color+=skyLight*sq(swell)*(.046+.35*sq(ripple));
    }
    // Tubular parapet, one metre above the bridge deck.
    float t=ray.z<-.0001?(-3.65-eye.z)/ray.z:-1.;
    if(t>0.){
        vec3 p=eye+ray*t;
        float h=p.y-(eye.y-.91)+.023*p.x;
        bool rail=abs(h)<.048||abs(h+.67)<.034;
        if(rail||(h<0.&&abs(mod(p.x+1.18,2.36)-1.18)<.048))
            color=vec3(.006,.007,.009)*(.47+1.74*smoothstep(.006,.047,h)+14.*day);
    }
    return color;
}

// Evaluate one paired front or rear light, with finite pixel footprint.
vec3 roadLamps(vec2 q,float pixel,bool red,float day){
    vec2 local=vec2(abs(q.x)-.62,q.y);
    float w=.112+pixel*.50;
    float d=dot(local,local);
    float lens=exp(-d/(w*w))*.012/(w*w);
    float halo=.009/(d+.047)*exp(-.33*d);
    return (red?vec3(6.,.052,.009):vec3(6.8,6.3,5.49))*(lens+halo)*(1.-day*.91);
}

vec3 expressway(vec3 eye,vec3 ray,float day,float time,vec3 sky){
    vec3 color=duskTown(sky,eye,ray,675.,179.,day,false);
    color=duskCanopy(color,eye,ray,182.,day,1.19);
    float groundDistance=ray.y<-.0001?-eye.y/ray.y:1.e5;
    float pixel=2.*f.eye.w/f.screen.y;
    float bridge=ray.z<-.0001?(-53.-eye.z)/ray.z:-1.;
    bool overpass=bridge>0.&&bridge<groundDistance;
    if(ray.y<-.001){
        vec3 hit=eye+ray*groundDistance;
        float x=abs(hit.x);
        if(length(hit.xz)<675.){
            float noise=fieldNoise(hit.xz*4.);
            vec3 road=mix(vec3(.009,.010,.013),vec3(.102,.107,.113),day)*(.67+.59*noise);
            float lane=abs(mod(x-.85+1.73,3.46)-1.73);
            if((lane<.088&&mod(hit.z,10.)<4.)||abs(x-11.27)<.12||abs(x-.85)<.12)
                road+=vec3(.124,.122,.103)*(.4+day);
            if(x<.83||x>11.46)road=vec3(.024,.023,.024)*(.38+day);
            if(x>13.)road=vec3(.007,.011,.009)*(.22+fieldNoise(hit.xz*.58)*.85+day*7.);
            if(abs(x-12.6)<.28)road=vec3(.05,.053,.057);
            // Streaks of specular reflection in damp tracks on the asphalt.
            float track=1.-smoothstep(.04,.56,abs(lane-.97));
            if(x<11.5)road+=vec3(.008,.009,.012)*track*noise;
            float pool=mod(hit.z+4.,40.)-20.;
            road+=vec3(.026,.024,.021)*exp(-sq(pool/9.)-sq(x/9.))*(1.-day);
            color=road;
        }
    }
    // Cars travel in six independent lanes. Intersect the chassis and
    // cabin separately, keeping only the nearest surface along the ray.
    float nearest=groundDistance;
    if(ray.y<0.&&abs(ray.z)>.001){
        vec3 inverseRay=1./mix(ray,vec3(.000001),lessThan(abs(ray),vec3(.000001)));
        for(int lane=0;lane<6;lane++){
            bool rear=lane>=3;
            float x=(rear?1.:-1.)*(2.58+3.46*float(lane%3));
            float seed=float(lane)*711.3;
            float speed=(rear?-1.:1.)*(19.+7.*hash(seed+38.));
            float spacing=39.+9.*hash(seed+9.);
            float phase=speed*time+spacing*hash(seed+74.);
            float block=floor((eye.z-phase)/spacing);
            for(int j=8;j>=0;--j){
                float k=block+(ray.z<0.?-float(j):1.+float(j));
                float z=k*spacing+phase+7.*hash(k+seed);
                float t=(z-eye.z)/ray.z;
                if(t<0.||t>groundDistance*1.37)continue;
                vec3 center=vec3(x,0.,z);
                vec3 pos=eye+ray*t-center;
                if(abs(pos.x)>4.8||pos.y< -2.9||pos.y>5.1)continue;
                bool truck=hash(k*431.+seed+17.)>.90;
                float len=truck?3.54:2.11;
                float paint=.49+.84*hash(k*117.+seed);
                for(int part=0;part<2;part++){
                    vec3 pivot=center;
                    pivot.y=part==0?.55:(truck?1.96:1.155);
                    vec3 size=part==0?vec3(.94,.36,len):
                        (truck?vec3(.97,1.06,len-.35):vec3(.795,.285,1.14));
                    vec3 reach=(pivot-eye)*inverseRay;
                    vec3 halfT=size*abs(inverseRay);
                    vec3 lo=reach-halfT,hi=reach+halfT;
                    float face=max(lo.x,max(lo.y,lo.z));
                    if(face>nearest||face>min(hi.x,min(hi.y,hi.z)))continue;
                    float lit=face==lo.y?2.2:(face==lo.z?.84:.58);
                    if(part==1&&face!=lo.y&&!truck)lit=.29;
                    color=vec3(.015,.018,.023)*paint*lit*(1.+7.*day);
                    nearest=face;
                }
                float lampT=t-len/abs(ray.z);
                vec2 q=eye.xy+ray.xy*lampT-vec2(x,.62);
                if(lampT>0.&&lampT<nearest+.02&&abs(q.x)<2.5&&abs(q.y)<2.1)
                    color+=roadLamps(q,t*pixel,ray.z<0.?rear:!rear,day);
            }
        }
    }
    if(overpass&&bridge<nearest){
        vec3 p=eye+bridge*ray;
        bool column=abs(abs(p.x)-13.5)<.98&&p.y<6.;
        bool rail=abs(p.y-7.75)<.09||(p.y<7.75&&p.y>6.82&&mod(p.x,2.2)<.12);
        if(column||rail||(p.y>5.32&&p.y<6.94)){
            color=vec3(.008,.009,.012)*(.38+smoothstep(5.6,6.9,p.y)+day*12.);
            nearest=bridge;
            if(abs(p.y-5.6)<.11)
                color+=vec3(.034,.033,.03)*exp(-sq(p.x/7.));
        }
    }
    for(int j=6;j>=0;j--){
        float z=16.-40.*float(j+1);
        if(ray.z>0.)z+=320.;
        float t=(z-eye.z)/(ray.z<0.?min(ray.z,-.00001):max(ray.z,.00001));
        if(t<0.||t>nearest)continue;
        vec3 p=eye+t*ray;
        float w=max(.053,t*pixel*.48);
        if(abs(p.x)<w&&p.y<11.8&&p.y>0.)color=vec3(.004,.006,.008)+day*.074;
        vec2 q=vec2(abs(p.x)-3.21,p.y-11.8);
        if(abs(q.y)<w&&q.x<0.)color=vec3(.012,.013,.016)+day*.062;
        color+=vec3(1.,.89,.71)*(1.-day)*(4.*exp(-dot(q,q)/(.044+w*w))+.114/(.084+dot(q,q)));
    }
    // Date palms interleaved with the light standards. Propagate
    // occlusion through the near branches and overpass.
    if(abs(ray.z)>.001)for(int j=3;j>=0;--j){
        float z=(ray.z<0.?-1.:1.)*(36.+40.*float(j));
        float t=(z-eye.z)/ray.z;
        if(t<0.||t>nearest)continue;
        vec3 p=eye+t*ray;
        float w=max(.129,pixel*t*.6);
        float crown=8.33+2.*hash(z);
        float bend=.31*sin(p.y*.28+z);
        float x=p.x-bend;
        if(abs(p.x)>12.){
            x=abs(p.x)-15.5-bend;
            crown+=1.3*sin(z*3.)+.72;
        }
        bool tree=abs(x)<w*(1.23-.037*p.y)&&p.y<crown&&p.y>0.;
        float y=p.y-crown;
        if(abs(x)<3.4&&abs(y)<2.24){
            float noise=fieldNoise(p.xy*9.);
            for(int k=0;k<5;k++){
                float r=hash(z+51.*float(k)+sign(x)*12.);
                float u=abs(x)/(.91+1.83*r);
                float arc=(3.3+1.32*r)*u*(1.-u)+(.62*float(k)-1.36)*u;
                if(u<1.&&abs(y-arc)<(.22+.19*noise)*(1.-u*u))tree=true;
            }
        }
        if(tree)color=mix(vec3(.002,.003,.003),vec3(.031,.068,.021),day);
    }
    return color;
}

vec3 eveningGround(vec3 ro,vec3 rd,vec3 sun,int profile,float time,vec3 sky){
    float day=smoothstep(.018,.24,sun.y);
    if(profile==7){
        if(rd.y>.12)return sky;
        vec3 base=skyGround(ro,rd,sun,panoramaAir(rd,sun,5,4),5,4,0.,time);
        return base.r<0.?sky:base*(.03+.97*smoothstep(-.15,.035,sun.y));
    }
    vec2 shift=tanh(ro.xz*50.);
    if(profile==6||profile==8)
        return duskPark(vec3(0.,1.66,0.)+vec3(shift.x,0.,shift.y)*(profile==6?5.:2.),rd,day,profile==8,sky);
    if(profile==9)return duskRiver(vec3(shift.x*27.,7.8,shift.y*1.6),rd,day,time,sky);
    return expressway(vec3(shift.x*11.,10.3,shift.y*11.),rd,day,time,sky);
}
