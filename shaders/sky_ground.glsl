// Local metric panorama. The observer's horizontal position, terrain and
// tree lines use kilometres so nearby objects have the correct parallax.
float fieldNoise(vec2 p){
    vec2 i=floor(p), a=fract(p);
    a=a*a*(3.-2.*a);
    vec4 x=fract((i.x+vec4(0.,1.,0.,1.))*.1031);
    vec4 y=fract((i.y+vec4(0.,0.,1.,1.))*.11369);
    vec4 h=fract((x+19.19)*(y+5.46)*(x+y+17.17));
    return mix(mix(h.x,h.y,a.x),mix(h.z,h.w,a.x),a.y);
}

float fieldDetail(vec2 p){
    mat2 m=mat2(1.73,1.21,-1.21,1.73);
    float a=.57*fieldNoise(p);
    p=m*p+31.;
    a+=.27*fieldNoise(p);
    p=m*p-4.;
    return a+.12*fieldNoise(p)+.04*fieldNoise(m*p);
}

// Rolling relief with a shallow valley in front of the viewing site.
// The amplitude falls off faster than the wavelength at small scales.
float groundHill(vec2 p,float scale){
    vec2 q=mat2(.89,.456,-.456,.89)*p;
    float h=.065*(fieldNoise(q*.77+vec2(7.42,1.7))-.5)
           +.015*(fieldNoise(p*2.3+vec2(.32,9.6))-.5)
           +.0031*(fieldNoise(q*8.2+vec2(3.2,1.1))-.5);
    return scale*h;
}

// Sample the intersections with two families of sparse windbreaks. Crown,
// outer branchlets and trunks are evaluated at their own metric scale.
vec3 groundTrees(vec3 eye,vec3 rd,float maxDist,float hillScale,int profile,vec3 haze,vec3 base){
    if(rd.y<-.062||rd.y>.108)return base;
    vec2 uv=abs(rd.z)>abs(rd.x)?rd.xz:rd.zx;
    vec2 origin=abs(rd.z)>abs(rd.x)?eye.xz:eye.zx;
    float head=sign(uv.y);
    float nearRow=(floor(origin.y/.34+.5)+.5*head)*.34;
    for(int i=2;i>=0;--i){
        float z=nearRow+head*.34*float(i);
        float rowSeed=z*673.;
        float d=(z-origin.y)/uv.y;
        if(d>maxDist+.08||d<.081)continue;
        float x=origin.x+d*uv.x;
        // Undulating hedgerows, with gaps between the copse edges.
        z+=(fieldNoise(vec2(x*4.31+7.2,z*4.82))-.5)*.099;
        d=(z-origin.y)/uv.y;
        if(d>=maxDist||d<.088)continue;
        x=origin.x+d*uv.x;

        // Check both adjacent cells wherever a canopy can overhang a
        // boundary. Randomness belongs to the trunk, never to the ray.
        int cell=int(floor(x*74.));
        for(int j=-1;j<=1;++j){
            float id=float(cell+j)+rowSeed;
            float trunk=(float(cell+j)+.22+.56*hash(id))/74.;
            if(abs(trunk-x)>.008)continue;
            float group=fieldNoise(vec2(trunk*11.1+2.,z*19.));
            if(group+.31*hash(id*1.317)<(profile==1?.40:.57))continue;
            vec2 p=abs(rd.z)>abs(rd.x)?vec2(trunk,z):vec2(z,trunk);
            float foot=groundHill(p,hillScale);
            float height=(.0037+.010*hash(id+31.))*(.61+.57*group);
            float y=(eye.y+rd.y*d-foot)/height;
            if(y<-.05||y>1.16)continue;
            vec2 q=vec2((x-trunk)/height,y);
            float width=.215+.204*hash(id+74.);
            float crown=length(vec2(q.x/width,(q.y-.695)/.314));
            float leaves=fieldDetail(q*vec2(8.2,7.6)+id);
            float silhouette=1.-smoothstep(.92,1.06,crown+.99*(leaves-.49));
            float stem=1.-smoothstep(.011,.027,abs(q.x-.012*sin(y*6.)));
            float occupied=max(silhouette,stem*(1.-smoothstep(.54,.73,y)));
            vec3 color=mix(vec3(.006,.017,.007),vec3(.066,.108,.023),leaves*leaves);
            if(profile<3)color=vec3(.001,.0011,.0016)*(.51+leaves);
            float fog=1.-exp(-d*(profile==1?.001:profile==2?.009:.184));
            if(base.r<0.&&occupied>.33)base=mix(color,haze,fog);
            else if(base.r>=0.)base=mix(base,mix(color,haze,fog),occupied);
        }
    }
    return base;
}

// Wind-driven swell plus capillary waves, attenuated with footprint. The
// derivative of each sinusoid perturbs the reflection in physical metres.
vec3 groundOcean(vec3 eye,vec3 rd,vec3 sun,vec3 haze,int profile,int kind,float time){
    if(rd.y>=-.0005)return vec3(-1.);
    float d=-max(.7,eye.y*1000.+2.5)/rd.y;
    vec2 pos=eye.xz*1000.+d*rd.xz;
    vec3 kx=vec3(.21,-1.1,2.46),kz=vec3(.78,1.63,3.19);
    vec3 waves=pos.x*kx+pos.y*kz-vec3(2.82,4.39,6.29)*time;
    vec3 damp=1.-smoothstep(vec3(84.,48.,19.),vec3(245.,143.,62.),vec3(d));
    vec3 slope=cos(waves)*vec3(.086,.034,.014)*damp;
    float swell=fieldNoise(pos*.13-time*.19);
    float ripple=fieldNoise(pos*vec2(1.43,4.62)+swell+time*.53);
    float rough=fieldNoise(pos*vec2(5.6,8.1)+ripple-time*.77);
    vec2 n=vec2(dot(kx,slope),dot(kz,slope));
    n+=vec2(swell-.5,ripple-.5)*.127+vec2(rough-.5,ripple-.5)*.057;
    vec3 normal=normalize(vec3(-n.x,1.,-n.y));
    vec3 bounce=reflect(rd,normal);
    bounce.y=abs(bounce.y);
    vec3 sky=panoramaAir(bounce,sun,profile,kind);
    float fresnel=.024+.95*pow(1.-sat(dot(-rd,normal)),5.);
    vec3 c=mix(vec3(.004,.018,.031)*(.67+.57*swell),min(sky,vec3(2.9)),fresnel*.383);
    float reflection=sat(dot(bounce,sun));
    float path=sat(dot(normalize(rd.xz+vec2(1.e-6)),normalize(sun.xz+vec2(1.e-6))));
    float streak=pow(reflection,640.)*(1.+8.*rough)+.22*pow(reflection,58.);
    c+=vec3(1.,.47,.132)*streak*(.54+.46*fresnel);
    c+=vec3(.37,.125,.021)*pow(path,41.)*exp(4.*rd.y)*ripple;
    float cap=smoothstep(.81,.97,.48*rough+.28*ripple+.24*swell);
    return mix(c+cap*vec3(.23,.23,.24),haze,.32*smoothstep(375.,1500.,d));
}

float skyGroundDepthM=1.e5;
vec3 skyGround(vec3 ro,vec3 rd,vec3 sun,vec3 haze,int profile,int kind,float seed,float time){
    bool earth=kind==4;
    if(earth&&profile==3)return groundOcean(ro,rd,sun,haze,profile,kind,time);
    if(rd.y>.113)return vec3(-1.);
    float amplitude=earth?(profile==1?.23:profile==2?.89:.75):1.37;
    if(!earth)ro.xz+=vec2(hash(seed),hash(seed+73.))*18.;
    ro.y+=.00172+groundHill(ro.xz,amplitude);
    vec2 az=normalize(rd.xz+vec2(.00001));
    // Distant layered ridgelines beyond the near-ground intersection.
    float peaks=fieldDetail(az*3.7+13.+(earth?vec2(0.):vec2(seed,seed*.318)));
    float distant=(earth?(profile==1?.014:.061):.105)*smoothstep(.18,.88,peaks);
    float skyFade=profile==1?.003:profile==2?.054:.49;
    vec3 color=rd.y>distant?vec3(-1.):mix(vec3(.003,.008,.012),haze,skyFade);

    float dist=.001,previous=0.,gap=.00172,hit=1.e5;
    // Geometrically increasing sample distances keep angular spacing
    // consistent across foreground grass, middle distance and distant hills.
    for(int i=0;i<24;++i){
        vec3 p=ro+rd*dist;
        float next=p.y-groundHill(p.xz,amplitude);
        if(next<=0.){
            hit=mix(previous,dist,sat(gap/max(gap-next,.000001)));
            break;
        }
        previous=dist;gap=next;
        dist=dist*1.44+.001;
        if(dist>6.4||p.y>.068)break;
    }
    skyGroundDepthM=hit*1000.;
    if(hit<8.){
        vec3 p=ro+rd*hit;
        vec2 e=vec2(.0012,.0);
        float dx=groundHill(p.xz+e.xy,amplitude)-groundHill(p.xz-e.xy,amplitude);
        float dz=groundHill(p.xz+e.yx,amplitude)-groundHill(p.xz-e.yx,amplitude);
        vec3 normal=normalize(vec3(-dx,2.*e.x,-dz));
        float sunlit=sat(dot(normal,sun));
        float slope=fieldDetail(p.xz*12.);
        float blades=fieldNoise(p.xz*vec2(404.,167.)+slope*2.);
        float grain=fieldNoise(p.xz*vec2(1773.,973.)+blades+(earth?time*.061:0.));
        float textureGain=(.31+.75*blades+.63*grain)*(1.-smoothstep(.06,.53,hit));
        if(!earth){
            vec3 sand=kind==5?vec3(.46,.142,.054):kind==3?vec3(.42,.223,.056):
                mix(vec3(.154,.117,.104),vec3(.45,.276,.19),hash(seed+21.));
            float rock=fieldDetail(p.xz*64.+slope);
            float chips=fieldNoise(p.xz*vec2(3657.,6025.)+rock);
            float stones=smoothstep(.44,.74,rock+.076*grain+.085*(chips-.5));
            float resolve=1.-smoothstep(.038,.216,hit);
            vec3 crust=mix(sand,sand*.37,mix(.41,stones,resolve));
            color=crust*(.29+sunlit*.91)*(.26+slope+.38*textureGain+.33*resolve*(chips-.5));
        }else if(profile<=2){
            color=(profile==1?vec3(.0028,.0019,.0014):vec3(.0026,.0034,.0083))*(.39+slope+.29*textureGain);
            if(profile==1&&hit>.012){
                float pool=fieldDetail(p.xz*vec2(22.,49.));
                float wet=smoothstep(.594,.679,pool)*smoothstep(.019,.042,hit);
                vec3 bounce=normalize(vec3(rd.x,-rd.y+.022*(grain-.5),rd.z));
                color=mix(color,panoramaAir(bounce,sun,profile,kind)*(.034+.052*grain),wet);
            }
        }else{
            float cloud=fieldDetail(p.xz*1.69+vec2(.003,-.007)*time+sun.xz);
            float shadow=smoothstep(.30,.68,cloud);
            float patches=fieldDetail(p.xz*52.+vec2(.04*time,.3*slope));
            float grassHue=sat(.87*slope+.67*patches-.25);
            vec3 grass=mix(vec3(.042,.109,.030),vec3(.252,.288,.085),grassHue);
            vec3 diffuse=vec3(.32,.42,.51);
            vec3 beam=vec3(1.04,.91,.69)*sunlit*(1.-shadow*(profile==4?.91:.52));
            float grainGain=mix(1.,.26+textureGain*.80,1.-smoothstep(.06,.46,hit));
            float wind=fieldNoise(p.xz*vec2(5.,39.)+vec2(.041*time,.12*time));
            if(hit<.095){
                float tufts=fieldNoise(p.xz*vec2(8804.,2967.)+wind+grain);
                grainGain*=1.+(tufts-.5)*.59*(1.-smoothstep(.008,.095,hit));
            }
            color=grass*(diffuse+beam)*grainGain*(.84+.27*wind);
        }
        float loss=profile==1?.002:profile==2?.021:earth?.269:.28;
        color=mix(color,haze,1.-exp(-hit*loss));
    }
    if(earth)color=groundTrees(ro,rd,hit,amplitude,profile,haze,color);
    return color;
}
