// PSR B1509-58 and RCW 89. False-colour X-ray morphology guided by the
// Chandra 2009 portrait. Reflect X into the local spine coordinate frame.
// Filament depth, drift and shock knots are a visual reconstruction.
float mshGas(vec3 p,vec3 c,vec3 radii){
    vec3 s=(p-c)/radii;
    return exp(-dot(s,s));
}

// Bowed flux tubes with a bright spine and a faint, entraining sheath.
float mshStrand(vec3 p,vec4 base,vec4 tip,float curve){
    vec3 axis=tip.xyz-base.xyz;
    float u=sat(dot(p-base.xyz,axis)/dot(axis,axis));
    vec3 v=p-mix(base.xyz,tip.xyz,u);
    v.xz-=vec2(curve,.026)*u*(1.-u)*4.;
    float q=dot(v,v)/sq(mix(base.w,tip.w,u));
    return .87*exp(-q)+.10*exp(-q*.27);
}

vec4 pulsarHand(vec3 ro,vec3 rd,float pixel,float time,int quality){
    ro.x=-ro.x;rd.x=-rd.x;
    float mid=-dot(ro,rd);
    vec3 offset=ro+mid*rd;
    float reach=sqrt(max(0.,1.-dot(offset,offset)));
    float lo=max(-mid,-reach),hi=reach;
    if(abs(rd.z)>.001){
        float plane=-offset.z/rd.z;
        float halfSpan=.50/abs(rd.z);
        lo=max(lo,plane-halfSpan);
        hi=min(hi,plane+halfSpan);
    }
    if(hi<=lo)return vec4(0.);
    const vec3 source=vec3(.047,-.133,.053);
    int steps=28+quality*15;
    float ds=(hi-lo)/float(steps);
    float jitter=.32+.36*fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float age=.061*time;
    float fine=1.-smoothstep(.005,.015,pixel*mid);
    vec3 rgb=vec3(0.);
    float trans=1.;
    for(int i=0;i<steps;++i){
        vec3 p=offset+rd*(lo+(float(i)+jitter)*ds);
        float edge=(1.-smoothstep(.68,.998,dot(p,p)))*(1.-smoothstep(.34,.50,abs(p.z)));
        if(edge<.002)continue;
        vec3 q=p-source;
        // Pulsar frame, local Y pointing upstream. A compressed termination
        // shock feeds a bent collimated outflow on the opposite side.
        q.xy=mat2(.869,-.495,.495,.869)*q.xy;
        float warp=noise3(q*vec3(9.1,6.4,8.2)+vec3(.0,age,7.))-.5;
        float swirl=noise3(q.zxy*17.8+warp*1.8-.47*age)-.5;
        float fold=noise3(p*39.1+swirl*1.68+age)-.5;
        float speckle=(noise3(p.yzx*102.+warp*4.+fold)-.5)*fine;
        vec3 v=p+vec3(.069*warp+.033*swirl,.049*swirl-.018*fold,.041*warp)
                +vec3(.020,-.014,.009)*fold;
        float textureField=warp+.91*swirl+.73*fold+.52*speckle;
        float turbulence=.19+sq(max(.015,.74+textureField));
        float haze=mshGas(v,vec3(.041,-.076,-.019),vec3(.226,.315,.155));
        float palm=mshGas(v,vec3(.043,.065,.026),vec3(.189,.152,.124));
        float cords=0.;
        if(p.y>-.365){
            cords=mshStrand(v,vec4(-.023,-.141,.025,.049),vec4(-.389,-.049,.091,.035),.019);
            cords+=.86*mshStrand(v,vec4(-.093,.008,-.035,.039),vec4(-.410,.311,-.085,.031),.025);
            cords+=1.10*mshStrand(v,vec4(-.005,.063,.017,.043),vec4(-.172,.424,.026,.029),.008);
            cords+=.77*mshStrand(v,vec4(.071,.042,.033,.041),vec4(.034,.446,-.048,.025),.017);
            cords+=.97*mshStrand(v,vec4(.137,-.019,-.022,.032),vec4(.259,.325,-.073,.025),.016);
        }
        float rim=exp(-sq((palm-.43-.19*swirl)*6.6));
        vec3 light=vec3(.002,.017,.081)*haze*(.38+.82*turbulence);
        vec3 tint=mix(vec3(.019,.069,.43),vec3(.036,.394,.415),sat(.61+swirl+fold));
        light+=tint*(.127*palm+.136*rim+4.53*cords)*(.16+.77*turbulence);
        float tau=.24*haze+.72*cords;

        float along=-q.y;
        if(along>-.21){
            float a=max(0.,along);
            vec2 centre=vec2(-.042*sin(8.4*a)+.18*a*a,.031*sin(5.7*a));
            vec2 jet=q.xz-centre+vec2(warp,swirl)*(.006+.066*a);
            float width=.014+.078*a;
            float d=length(jet)/width;
            float gate=(1.-smoothstep(.35,.82,a))*smoothstep(-.035,.021,along);
            float knots=noise3(vec3(q.xz*28.,a*16.-time*1.68));
            float flux=gate*(.27+.63*knots)*exp(-5.1*a)/width;
            light+=vec3(.063,.33,.92)*flux*(exp(-sq(d))+.14*exp(-sq(.48*d)));
            light+=vec3(.004,.041,.16)*mshGas(q,vec3(.01,-.31,.017),vec3(.18,.30,.116))*turbulence;
            // Tilted arcs of synchrotron radiation around the wind source.
            vec3 z=q;
            z.yz=rotate2(.48)*z.yz;
            float radial=length(z.xy*vec2(.78,1.))+swirl*.014;
            float bow=exp(-sq((radial-.073)/.014))+.68*exp(-sq((radial-.131)/.014));
            float shock=bow*exp(-sq(z.z/.047))*smoothstep(-.034,.039,z.y);
            light+=vec3(.24,1.96,3.37)*shock*(.43+turbulence);
        }

        // Lower-energy filaments in RCW 89, heated where the wind reaches
        // dense gas. Broken, hot knots ride on a curved red shock front.
        if(p.y>.195){
            vec3 c=v-vec3(-.186,.628,-.049);
            c.xy=rotate2(-.37)*c.xy;
            c.y+=1.71*sq(c.x)+.027*fold+.013*speckle;
            c.z+=.068*sin(c.x*9.);
            float cloud=mshGas(c,vec3(0.),vec3(.226,.082,.084));
            float skin=mshGas(c,vec3(0.),vec3(.206,.026,.042));
            float hot=mshGas(c,vec3(.042,.007,.011),vec3(.077,.027,.035));
            float ember=sq(max(.02,.73+.83*swirl+1.37*fold+1.18*speckle));
            float burst=pow(sat(.50*ember),3.);
            light+=vec3(.343,.003,.0007)*cloud*sq(turbulence+.07);
            light+=vec3(1.57,.026,.003)*skin*(.20+2.6*ember);
            light+=vec3(6.7,1.85,.156)*hot*(.76+3.1*ember);
            light+=vec3(8.,.26,.021)*cloud*burst;
            float sparks=mshGas(v,vec3(-.086,.731,.029),vec3(.046,.053,.036))
                        +mshGas(v,vec3(-.252,.501,-.066),vec3(.076,.031,.035))
                        +mshGas(v,vec3(-.393,.449,-.039),vec3(.044,.052,.036));
            light+=vec3(4.7,.063,.003)*sparks*(.39+.68*ember);
            light+=vec3(31.,9.,1.25)*burst*(skin+sparks);
            tau+=1.17*cloud;
        }
        float path=ds*edge;
        rgb+=trans*light*path;
        trans*=exp(-tau*path);
    }
    // Analytic subpixel pulsar with a compact scattering halo. Keep its
    // brightness finite on a face-on camera and when zoomed out.
    float t=dot(source-ro,rd);
    if(t>0.){
        float r=length(ro+rd*t-source);
        float width2=sq(.0072)+sq(.67*t*pixel);
        float core=6.2*sq(.0072)/width2*exp(-r*r/width2);
        float scatter=exp(-r*23.)/(1.+sq(r/.024));
        rgb+=vec3(.72,.94,1.)*core+vec3(.39,.73,1.18)*scatter;
    }
    return vec4(rgb,1.-trans);
}
