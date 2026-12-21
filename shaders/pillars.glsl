// M16. Illustrative depth and narrow-band colour, guided by the silhouettes
// in the NIRCam portrait. These are volumes, not a projected photograph.
// Each tapered spine supplies signed distance, incidence of the exciting
// radiation and a rough measure of shielding by the parent molecular cloud.
void eagleSpine(inout vec3 surface,vec3 p,vec4 a,vec4 b){
    vec3 axis=b.xyz-a.xyz;
    float u=sat(dot(p-a.xyz,axis)/dot(axis,axis));
    vec3 delta=p-a.xyz-u*axis;
    float r=length(delta);
    float d=r-mix(a.w,b.w,u);
    if(d<surface.x){
        vec3 outward=delta/max(.00001,r);
        surface=vec3(d,dot(outward,vec3(.702,.657,-.272)),mix(a.w,b.w,u));
    }
}

vec3 eagleWalls(vec3 p){
    vec3 surface=vec3(2.,0.,0.);
    // Lower ridge in the foreground, eroded into a hooked spur.
    if(p.y<.23){
        eagleSpine(surface,p,vec4(-.526,-.621,.177,.329),vec4(-.318,-.308,.101,.268));
        eagleSpine(surface,p,vec4(-.317,-.273,.134,.197),vec4(-.252,.034,.20,.019));
        eagleSpine(surface,p,vec4(-.390,-.624,.331,.124),vec4(-.224,-.403,.396,.038));
        eagleSpine(surface,p,vec4(-.443,-.366,.084,.164),vec4(.068,-.238,.147,.048));
        eagleSpine(surface,p,vec4(-.321,-.803,.231,.131),vec4(-.097,-.564,.152,.093));
    }
    // The large, receding wall and its neck, globules and overhanging head.
    if(p.y>-.65){
        eagleSpine(surface,p,vec4(-.436,-.36,-.216,.301),vec4(-.071,.219,-.132,.136));
        eagleSpine(surface,p,vec4(-.072,.012,-.169,.127),vec4(.049,.325,-.108,.064));
        eagleSpine(surface,p,vec4(-.025,.205,-.113,.10),vec4(.258,.560,-.096,.081));
        eagleSpine(surface,p,vec4(.25,.592,-.095,.076),vec4(.416,.576,-.060,.046));
        eagleSpine(surface,p,vec4(-.008,.215,-.091,.058),vec4(.159,.303,-.064,.023));
    }
    if(p.y<.56){
        // Two thinner trunks, separated in depth and sharing a common base.
        eagleSpine(surface,p,vec4(-.23,-.443,.028,.164),vec4(.083,.045,.053,.071));
        eagleSpine(surface,p,vec4(.087,.036,.049,.064),vec4(.271,.194,.076,.049));
        eagleSpine(surface,p,vec4(.262,.192,.074,.051),vec4(.443,.311,.092,.039));
        eagleSpine(surface,p,vec4(-.12,-.439,-.173,.18),vec4(.325,-.098,-.205,.064));
        eagleSpine(surface,p,vec4(.321,-.099,-.207,.050),vec4(.394,.048,-.188,.018));
        eagleSpine(surface,p,vec4(.389,.051,-.188,.025),vec4(.489,.109,-.217,.035));
    }
    return surface;
}

// Small embedded shocks in the compressed tips. Their extinction follows
// the same front-to-back ordering as the surrounding gas.
float eagleShock(vec3 p,vec3 centre,float size){
    vec3 q=(p-centre)/size;
    return exp(-dot(q,q));
}

vec4 pillars(vec3 ro,vec3 rd,float pixel,float time,int quality){
    float centre=-dot(ro,rd);
    vec3 closest=ro+rd*centre;
    float span=sqrt(max(0.,1.-dot(closest,closest)));
    float lo=max(-centre,-span),hi=span;
    // Only trace the molecular ridge and nearby ionised gas. The slab is
    // clipped in the rotated object frame, including when seen edge-on.
    if(abs(rd.z)>.001){
        float mid=-closest.z/rd.z;
        float reach=.61/abs(rd.z);
        lo=max(lo,mid-reach);
        hi=min(hi,mid+reach);
    }
    if(hi<=lo)return vec4(0.);
    int steps=30+quality*18;
    float ds=(hi-lo)/float(steps);
    float phase=.009*time;
    float jitter=.41+.18*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float transmission=1.;
    vec3 rgb=vec3(0.);
    float fineWeight=1.-smoothstep(.005,.017,pixel*max(.1,centre));
    float skinWidth=sqrt(.000053+.11*ds*ds);
    for(int i=0;i<steps;++i){
        vec3 p=closest+rd*(lo+(float(i)+jitter)*ds);
        float taper=(1.-smoothstep(.70,1.,dot(p,p)))*(1.-smoothstep(.445,.61,abs(p.z)));
        if(taper<.001)continue;
        vec3 q=p;
        // Correlated eddies and stretching down the photoevaporative flow.
        vec3 gas=vec3(.71*(p.x-p.y),.48*(p.x+p.y),.645*p.z);
        float wake=noise3(gas*6.7+vec3(2.7,phase,1.9))-.5;
        float swirl=noise3(gas.zxy*13.1+vec3(phase,-2.,4.1)+wake*1.4)-.5;
        q+=vec3(wake*.086+swirl*.042,swirl*.060-wake*.019,.047*wake);
        vec3 wall=eagleWalls(q);
        float front=wall.x;
        // Emission in the more tenuous O III cavity, visible between trunks.
        float blue=eagleShock(p,vec3(.292,.225,-.275),.438);
        blue+=.66*eagleShock(p,vec3(-.045,-.148,-.084),.268);
        vec3 light=vec3(.002,.0041,.014)*(1.+wake);
        light+=vec3(.012,.046,.131)*blue*sq(.73+.94*wake+.81*swirl);
        float extinction=.013;
        float ionised=eagleShock(p,vec3(.408,.590,.007),.083)
                     +eagleShock(p,vec3(.420,.296,-.113),.077)
                     +eagleShock(p,vec3(-.04,-.158,.14),.123);
        light+=vec3(.14,.60,1.46)*ionised*sq(.83+swirl+wake);
        if(front<.188){
            vec3 shear=gas*vec3(43.,29.,19.)+swirl*1.35;
            float fold=noise3(shear)-.5;
            float ridge=noise3(2.97*shear.yzx+2.4*fold)-.5;
            float fine=(noise3(gas*vec3(224.,146.,75.)+ridge*1.8)-.5)*fineWeight;
            float lacy=abs(fold+.47*ridge+.21*fine);
            float fiber=exp(-sq(lacy*14.));
            float billow=.46*wake+.7*swirl+fold+.68*ridge+.39*fine;
            float d=front+.058*fold+.029*ridge+.013*fine;
            float column=1.-smoothstep(-.030,.011,d);
            float skin=exp(-sq((d-.003)/skinWidth))*.010/skinWidth;
            float halo=exp(-sq((d-.009)/.029));
            float head=smoothstep(.129,.216,wall.z);
            float uv=sat(.41+.65*wall.y+.26*billow);
            float shoulder=eagleShock(p,vec3(-.030,.251,-.041),.119);
            float exposed=sq(uv)*(.28+.72*sat(1.-head+.28))+.64*shoulder;
            float ridgeLine=exp(-sq((d+.006+.013*fold)*117.));
            float clumps=.25+1.83*sq(max(.025,.69+billow));
            float tau=column*(14.+11.*clumps)+halo*(.76+.52*clumps);
            float dust=smoothstep(.06,.42,billow+.63*ridge);
            // Thin, partially transparent streamers below the ridge.
            float under=1.-smoothstep(-.795,-.376,p.y);
            float erosion=sat(.61+swirl*.69+.46*wake+.44*ridge);
            float diffuse=mix(1.,sq(erosion),under);
            tau*=diffuse;
            float gap=exp(-sq((d+.031)/.016));
            tau*=.65+.85*dust;
            tau+=18.*dust*gap*diffuse;
            vec3 amber=mix(vec3(.008,.0025,.003),vec3(.275,.108,.021),sat(uv*.85+.37*billow));
            amber*=(.17+.49*clumps+.63*fiber)*(1.-.86*dust);
            light+=tau*amber;
            vec3 edge=mix(vec3(1.,.082,.014),vec3(1.,.687,.194),sat(uv+.48*shoulder));
            float knots=.36+.49*clumps+.56*fiber;
            light+=edge*(.097+exposed*7.36)*knots*(skin*.83+halo*.038+.47*ridgeLine)*diffuse;
            light+=vec3(.015,.044,.117)*halo*sq(uv)*knots;
            extinction+=tau;
            float shock=eagleShock(q,vec3(.433,.312,.108),.033)
                       +eagleShock(q,vec3(.480,.110,-.198),.037)
                       +eagleShock(q,vec3(-.237,-.415,.415),.039);
            light+=vec3(13.6,.071,.011)*shock*sq(ridge+fold+.61);
        }
        float opacity=1.-exp(-extinction*ds*taper);
        rgb+=transmission*light*(opacity/extinction);
        transmission*=1.-opacity;
        if(transmission<.008)break;
    }
    return vec4(rgb,1.-transmission);
}
