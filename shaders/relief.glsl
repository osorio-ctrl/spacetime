// All lengths in this file are relative to the reference radius. Use the
// same orientation for height samples, surface colours and atmospheric data.
vec3 terrainLocal(uint id,vec3 n,int kind,float spin){
    n=transpose(bodyFrame(id))*n;
    if(kind==4&&f.poles[id].w==0.)n.yz=mat2(.917482,.397777,-.397777,.917482)*n.yz;
    n.xz=rotate2(spin)*n.xz;
    return normalize(n);
}
vec2 terrainUV(vec3 p){
    float lon=dot(p.xz,p.xz)>1.e-16 ? atan(p.z,p.x) : 0.;
    return vec2(.5-lon/TAU,.5-2.*asin(clamp(p.y,-1.,1.))/TAU);
}

float terrainScale(int kind){
    if(kind==4)return 11264./6371000.;
    if(kind==10)return 11264./1737400.;
    if(kind==5)return 23424./3389500.;
    return kind==3?.006:kind==2?.008:.012;
}

// Basins have finite support inside each 3-D cell. The mask reaches zero
// before a cell boundary. There are no poles or longitude seams in this field.
float bowlField(vec3 p){
    vec3 cell=floor(p);
    float rnd=hash(dot(cell,vec3(11.,153.,397.)));
    vec3 q=fract(p)-.5;
    float r=length(q)/(.21+.166*rnd);
    float bowl=1.-smoothstep(.26,1.,r);
    float rim=1.-smoothstep(.005,.21,abs(r-1.));
    return (.24*rim-.51*bowl)*smoothstep(.17,.68,rnd);
}

// Signed altitude relative to the local datum, before filling the oceans.
// Only the sub-texel detail is synthetic for the three measured maps.
// Excavation and rim growth share contact locations with the mass solver
// and ejecta emitter. Sizes use chord length, heights use local DEM units.
float excavation(vec3 p,vec3 localCentre,float radius,float age){
    if(radius<=0.||age<0.)return 0.;
    float d2=dot(p-localCentre,p-localCentre);
    if(d2>2.25*radius*radius)return 0.;
    float reach=smoothstep(0.,.11+.18*radius,age);
    float x=sqrt(d2)/max(.00001,radius*(.22+.78*reach));
    float ejecta=exp(-sq((x-.94)/.15));
    float hollow=1.-smoothstep(.06,.91,x);
    return (.32*ejecta-.83*hollow)*reach*min(1.,radius*6.);
}
float terrainField(vec3 p,int kind,vec3 key,float footprint,uint id,float spin){
    bool mapped=kind==4||kind==5||kind==10;
    float h;
    float rough=1.;
    if(mapped){
        vec2 uv=terrainUV(p);
        float level=clamp(log2(max(1.,footprint*326.)),0.,7.);
        float border=exp2(ceil(level))/2048.;
        uv.y=clamp(uv.y,border,1.-border);
        float value;
        if(level<=0.){
            // Explicit floating interpolation avoids fixed-point rounding of
            // adjacent UNORM samples when evaluating sub-texel normal offsets.
            vec4 heights;
            if(kind==4)heights=textureGather(reliefMap,uv,0);
            else if(kind==10)heights=textureGather(reliefMap,uv,1);
            else heights=textureGather(reliefMap,uv,2);
            vec2 w=fract(uv*vec2(2048.,1024.)-.5);
            vec2 rows=mix(heights.wx,heights.zy,w.x);
            value=255.*mix(rows.x,rows.y,w.y);
        }else{
            vec3 sampleBytes=textureLod(reliefMap,uv,level).rgb*255.;
            value=kind==4?sampleBytes.r:kind==10?sampleBytes.g:sampleBytes.b;
        }
        h=kind==5?(value-72.)/183.:(value-128.)/128.;
        if(kind==4 && footprint<.0006){
            // atan is substantially more accurate than asin on some GPUs.
            vec2 geo=vec2(-atan(p.z,p.x),-atan(p.y,length(p.xz)))*(360./TAU);
            bool west=geo.x<0.;
            vec2 tile=geo-(west?vec2(-122.,-37.):vec2(86.,-28.));
            float edge=.5-max(abs(tile.x-.5),abs(tile.y-.5));
            if(edge>0.){
                vec4 high,low;
                if(west){high=textureGather(siteMap,tile,2);low=textureGather(siteMap,tile,3);}
                else {high=textureGather(siteMap,tile,0);low=textureGather(siteMap,tile,1);}
                vec4 samples=high*65280.+low*255.-12000.;
                vec2 w=fract(tile*512.-.5);
                vec2 rows=mix(samples.wx,samples.zy,w.x);
                float blend=smoothstep(.002,.044,edge)*(1.-smoothstep(.00007,.0006,footprint));
                h=mix(h,mix(rows.x,rows.y,w.y)/11264.,blend);
            }
        }
        rough=kind==4?.035*smoothstep(0.,.07,h):.082;
    }else{
        float plate=noise3(p*2.95+key);
        float fault=noise3(p.zxy*7.3+key.yzx+plate*1.54);
        float range=noise3(p*15.1+key+fault*2.1);
        float ridges=sq(1.-abs(2.*range-1.));
        float uplift=smoothstep(.33,.74,fault);
        float valley=1.-smoothstep(.0,.099,abs(fault-.48));
        h=1.05*(plate-.50)+.34*(fault-.52)+.44*uplift*ridges-.087*valley;
        // Wet continents, eroded terraced badlands, old cratered satellites.
        if(kind==12)h-=.072+.19*(key.x/37.-.5);
        else if(kind==14){
            float terrace=sin(h*38.)*(1.-smoothstep(.002,.014,footprint));
            h+=.017*terrace+.11*ridges;
        }else if(kind==2||kind==11||kind==13){
            h=.70*h+bowlField(p*5.7+key);
            if(footprint<.018)h+=.39*bowlField(p*19.2+key.zxy)*(1.-smoothstep(.006,.018,footprint));
        }
        h+=.112*(noise3(p*56.+key+range*2.)-.5)*(1.-smoothstep(.004,.015,footprint));
    }
    // Continuous octave fade as the sampling footprint grows. Keep the same
    // underlying geography at every quality setting and viewing distance.
    if(footprint<.004 && rough>0.){
        float small=noise3(p*231.+key);
        float micro=.039*(small-.5)*(1.-smoothstep(.0008,.004,footprint));
        if(footprint<.0009){
            float crag=noise3(p*974.+key.yzx+small);
            micro+=.009*(crag-.5)*(1.-smoothstep(.00019,.0009,footprint));
            if(footprint<.0002)
                micro+=.0023*(noise3(p*3921.+key.zxy+crag)-.5)*(1.-smoothstep(.00004,.0002,footprint));
        }
        h+=rough*micro;
    }
    // Ridged octaves from ~420 m to ~9 m on Earth. Limit amplitudes
    // at the waterline and band-limit each octave before shading normals.
    if(footprint<.00004 && (kind!=4||h>.00002)){
        vec3 q=p*15343.+key;
        float amplitude=kind==4?mix(.00037,.004,smoothstep(.01,.38,h)):.0025;
        float wavelength=.00004;
        for(int j=0;j<4;j++){
            if(footprint>=wavelength)break;
            float ridge=.32-abs(2.*noise3(q)-1.);
            h+=ridge*amplitude*(1.-smoothstep(.18,1.,footprint/wavelength));
            q=3.62*(q.yzx-.6666667*dot(q,vec3(1.)));
            wavelength*=.276; amplitude*=.31;
        }
    }
    if(id==1u&&f.impact.w==1.&&f.eventData.x>=0.){
        h+=excavation(p,terrainLocal(id,f.impact.xyz,kind,spin),f.damage.z,f.eventData.x);
        for(int j=0;j<min(int(f.damage.w),8);++j)
            h+=excavation(p,terrainLocal(id,f.scars[j].xyz,kind,spin),f.scars[j].w,f.scarAge[j].x);
        for(int j=2;j<10;++j)if(f.wake[j].w>0.)
            h+=excavation(p,terrainLocal(id,f.wake[j].xyz,kind,spin),.024,f.wake[j].w);
    }
    return clamp(h,-1.,1.);
}

float solidAltitude(float height,bool wet){
    return wet?max(height,0.):height;
}

// Solve |ro + hit * rd| = 1 + height(direction). The impact parameter frame
// keeps the small intersection coordinates independent of camera distance.
bool terrainHit(uint id,int kind,vec3 ro,vec3 rd,float spin,float dx,
                out float hit,out vec3 geometric,out vec3 normal,out vec4 land){
    hit=0.; geometric=normal=vec3(0.,1.,0.); land=vec4(0.);
    float seed=f.surface[id].x;
    vec3 key=37.*vec3(hash(seed+11.3),hash(seed+51.91),hash(seed+103.82));
    bool wet=kind==4||kind==12;
    float height=terrainScale(kind);
    float eyeRadius=length(ro);
    if(eyeRadius<.987)return false;
    // Near the surface the nominal camera can be below a mountain. Raise
    // this ray origin along the radial direction without changing the view.
    if(eyeRadius<1.+height+.00005){
        vec3 vertical=ro/eyeRadius;
        float floorZ=terrainField(terrainLocal(id,vertical,kind,spin),kind,key,0.,id,spin);
        float safe=1.+height*solidAltitude(floorZ,wet)+.00004;
        if(eyeRadius<safe){ ro=vertical*safe; eyeRadius=safe; }
    }
    float mid=-dot(ro,rd);
    vec3 closest=ro+mid*rd;
    float b2=dot(closest,closest);
    if(b2>sq(1.+height))return false;
    float meanChord=sqrt(max(0.,1.-b2));
    float pixelAngle=2.*f.eye.w/max(1.,f.screen.y);
    float footprint=max(1.e-7,min(dx,pixelAngle*max(.0001,mid-meanChord)));
    // Never filter away the silhouette while standing on the terrain.
    float lod=1.-smoothstep(.007,.036,footprint);
    height*=lod;
    float outer=sq(1.+height)-b2;
    if(outer<0.)return false;
    float entry=max(-mid,-sqrt(outer));
    float inner=sq(1.-(wet?0.:height))-b2;
    // Looking uphill from inside the shell, the chord of the
    // sea-level sphere can lie entirely behind the observer.
    float exitT=inner>0.&&mid>0.?-sqrt(inner):sqrt(outer);
    if(exitT<entry)return false;
    bool detailed=f.geo.x>=11.&&eyeRadius<1.003;
    bool grazing=meanChord<.28||detailed;
    if(detailed)footprint=.0000015;
    int profile=int(min(f.state.w,2u));
    int samples=6+profile*4;
    if(detailed)samples+=18+profile*8;
    float above=0.,below=0.;
    float t=grazing?entry:clamp(-meanChord,entry,exitT);
    float lower=entry,upper=exitT;
    float h=0.;
    bool bracket=false;
    int refinements=0;
    vec3 local;
    float epsilon=clamp(.085*footprint,2.e-7,.00005);
    // Near the limb a simple radial lookup misses peaks. Search front to
    // back, then refine the first crossing. Steeper rays converge directly
    // by projecting onto successive displaced spheres within a bracket.
    int limit=grazing?samples+7:4+profile;
    for(int j=0;j<limit;j++){
        vec3 point=closest+t*rd;
        float radius=length(point);
        geometric=point/max(radius,.000001);
        local=terrainLocal(id,geometric,kind,spin);
        h=terrainField(local,kind,key,footprint,id,spin);
        float surface=1.+height*solidAltitude(h,wet);
        float gap=radius-surface;
        if(abs(gap)<epsilon || height==0.){bracket=true;break;}
        if(gap>0.){lower=t;above=gap;}
        else {upper=t;below=-gap;bracket=true;}
        if(grazing){
            if(!bracket){
                if(t>=exitT)break;
                float u=min(float(j+1)/float(samples),1.);
                if(detailed){
                    // Consistent sample distances across the horizon. Intersect
                    // outgoing rays with the outer shell before terminating.
                    t=min(exitT,entry+.00011*(exp2(11.*u)-1.));
                    continue;
                }else if(eyeRadius<1.025)u*=u;
                t=mix(entry,exitT,u);
                continue;
            }
            if(++refinements>=(detailed?6:4) || j+1==limit)break;
            t=mix(lower,upper,clamp(above/max(1.e-10,above+below),.04,.96));
        }else{
            if(j+1==limit)break;
            float guess=-sqrt(max(0.,surface*surface-b2));
            t=guess<lower || guess>upper ? .5*(lower+upper) : guess;
        }
    }
    // An outgoing ray that never entered the terrain must remain sky.
    // A radial estimate alone is insufficient above the local horizon.
    if(!bracket&&(grazing||mid<=0.))return false;
    hit=mid+t;
    if(hit<=0.)return false;
    normal=geometric;
    float sea=wet?1.-smoothstep(-.002,.002,h):0.;
    float rainfall=noise3(local*5.41+key.zxy);
    float latitude=abs(local.y);
    float biota=(1.-sea)*smoothstep(.18,.64,rainfall)*(1.-smoothstep(.53,.88,latitude))
                  *(1.-smoothstep(.16,.52,h));
    float vents=(kind==12||kind==14||kind==3)?
        smoothstep(.48,.78,h)*smoothstep(.58,.82,noise3(local*24.+key)):0.;
    land=vec4(h,wet?sea:0.,wet?biota:0.,vents);
    if(lod<=0. || sea>=1.)return true;
    vec3 east=normalize(cross(abs(local.y)<.96?vec3(0.,1.,0.):vec3(1.,0.,0.),local));
    vec3 north=cross(local,east);
    float e=clamp(.72*footprint,.0000015,.022);
    if(kind==5||kind==10)e=max(e,.000012);
    vec2 grad=vec2(0.);
    bool centred=profile==2 && footprint<.004;
    int taps=centred?4:2;
    for(int k=0;k<taps;k++){
        vec3 dir=(k%2==0?east:north)*(k<2?1.:-1.);
        float hd=terrainField(normalize(local+e*dir),kind,key,footprint,id,spin);
        grad[k%2]+=(k<2?1.:-1.)*(solidAltitude(hd,wet)-solidAltitude(h,wet));
    }
    grad*=height/(e*(centred?2.:1.));
    vec3 slope=normalize(local-east*grad.x-north*grad.y);
    slope.xz=rotate2(-spin)*slope.xz;
    slope=bodyFrame(id)*slope;
    if(kind==4&&f.poles[id].w==0.)slope.yz=mat2(.917482,-.397777,.397777,.917482)*slope.yz;
    normal=normalize(slope);
    return true;
}
