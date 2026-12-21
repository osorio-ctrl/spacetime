// Artist's three-dimensional reconstructions. The catalogue supplies scale
// and position, not a measured volume or a calibrated emission-line cube.
float cloudG(float d,float width){return exp(-sq(d/width));}
float cloudBlob(vec3 p,vec3 radii){p/=radii;return exp(-dot(p,p));}

// A warped cascade shared by the ionisation front and the absorbing dust.
// Each octave has a different orientation. Fine structure is attenuated
// when its wavelength falls below the current cone footprint.
vec4 cloudWeather(vec3 p,vec3 drift,float foot,int quality){
    const mat3 turn=mat3(.00,.80,.60, -.80,.36,-.48, -.60,-.48,.64);
    vec3 q=p*3.24+drift;
    float a=noise3(q)-.5;
    q=turn*q*2.19+vec3(7.,-5.,2.)+a*1.26;
    float b=noise3(q)-.5;
    q=turn*q*2.17+vec3(1.,7.,-3.)+b*1.36;
    float c=noise3(q)-.5;
    q=turn*q*2.07+vec3(3.,1.,8.)+c*.86;
    float d=noise3(q)-.5;
    q=turn*q*2.11+vec3(-5.,2.,3.)+d;
    float e=(noise3(q)-.5)*(1.-smoothstep(.007,.020,foot));
    if(quality>0 && foot<.011)
        e+=(noise3(q.yzx*2.22+e)-.5)*.64*(1.-smoothstep(.003,.011,foot));
    return vec4(a+.63*b+.36*c+.21*d+.135*e,
                b+.67*c+.43*d+.26*e,c+.76*d+.61*e,d+e);
}

// M42. The hot central cavity opens towards the observer. Two dark
// filaments curl past the Trapezium and a separate bright lobe sits above.
vec4 cloudOrion(vec3 p,vec4 w){
    vec3 q=p-vec3(-.092,.016,.045);
    float z=p.z+.095*w.y;
    float d=length(q*vec3(1.,.92,1.25));
    float wing=abs(q.x+.11*q.y);
    float wall=q.y-.64*wing+.14+z*.43+.27*w.x;
    float ridges=cloudG(wall,.028)+.39*cloudG(wall+.078,.036);
    float light=cloudG(d,.254);
    float hue=smoothstep(.04,.45,d+.12*w.y);
    float arc=d-.44+.26*w.x+.11*q.y;
    float knots=sq(max(.06,.80+w.y*1.7+w.w*.72));
    float fold=cloudG(arc,.027)+.52*cloudG(arc-.126,.033);
    float zone=cloudG(z,.36);
    float bay=q.x-.48*q.y+.011+.074*sin(8.1*q.y)+.25*w.y;
    float mask=smoothstep(-.016,.33,q.y);
    float soot=cloudG(bay,.019+.093*mask)*mask*cloudG(z-.17,.129);
    float streak=q.y-.44*q.x+.212+.218*w.x+.123*w.z+.045*sin(14.*q.x);
    float branch=streak+.096+.18*w.y;
    soot+=.38*cloudG(branch,.027)*cloudG(z-.21,.147)*cloudG(q.x+.287,.258);
    soot+=cloudG(streak,.038)*cloudG(z-.126,.132)*(1.-smoothstep(-.27,.12,q.x));
    float opacity=soot*(2.9+12.*knots)+.45*zone*knots;
    float grain=max(.04,.72+1.5*w.x+.71*w.z);
    vec3 base=mix(vec3(.044,.097,.153),vec3(.084,.073,.140),sat(.49-q.y+.67*w.x));
    vec3 gas=base*zone*(.19+.71*grain);
    vec3 rose=mix(vec3(.22,.12,.34),vec3(.96,.235,.326),sat(.53+q.y+.46*q.x));
    float ochre=smoothstep(.02,.41,q.x-.45*q.y+.19*w.y);
    rose=mix(rose,vec3(.64,.351,.22),ochre*smoothstep(-.2,.23,w.x));
    rose=mix(rose,vec3(.084,.204,.36),ochre*(1.-smoothstep(-.19,.16,w.x)));
    gas+=rose*(fold*.39+ridges*(.17+.76*hue))*zone*knots;
    gas+=mix(vec3(.67,.17,.255),vec3(.046,.121,.244),ochre)*zone*cloudG(arc,.18)*grain*.122;
    float body=cloudG(d,.118);
    vec3 amber=mix(vec3(1.62,.84,.216),vec3(.847,.272,.133),hue);
    gas+=light*amber*(.36+knots*.82+ridges*1.96);
    gas+=vec3(1.,.77,.47)*body*(.98+2.55*grain);
    gas+=vec3(.98,.29,.27)*cloudBlob(p-vec3(.162,.329,.09),vec3(.135,.154,.105))*knots*2.;
    gas+=vec3(.133,.038,.093)*cloudG(abs(bay)-.096,.021)*zone*mask;
    return vec4(gas/(1.+1.74*soot),opacity);
}

// B86. The intervening cold cloud mainly removes background starlight.
vec4 cloudInk(vec3 p,vec4 w){
    vec3 q=p;
    q.xy=rotate2(-.52)*q.xy;
    q+=vec3(.16*w.x,.18*w.y,.125*w.z);
    float body=cloudBlob(q,vec3(.317,.43,.32));
    body+=.72*cloudBlob(q-vec3(-.147,.265,.12),vec3(.175,.15,.26));
    body+=.53*cloudBlob(q-vec3(.191,-.265,.04),vec3(.206,.219,.172));
    body+=.38*cloudBlob(q-vec3(-.21,-.15,-.07),vec3(.28,.123,.156));
    float plume=cloudG(q.x+.25+.085*sin(8.*q.y),.061)*cloudG(q.y-.19,.374)*cloudG(q.z,.16);
    float mass=max(0.,body+.29*plume+.119*w.x+.064*w.z-.107);
    float veil=smoothstep(.03,.47,mass);
    float extinction=58.*mass*mass+2.3*veil;
    vec3 dust=vec3(.065,.031,.012)*cloudG(mass-.122,.114)*sat(.64+w.y);
    dust*=smoothstep(.0,.041,mass);
    return vec4(dust+vec3(.00071,.00043,.00039)*extinction,extinction);
}

// NGC 3372. Backlit molecular ridges and pillars protruding into a cavity.
vec4 cloudCarina(vec3 p,vec4 w){
    vec3 q=p;
    q.xy=rotate2(-.24)*q.xy;
    float x=q.x+.093*w.y;
    float cliff=q.y+.225+.19*sin(5.9*q.x+.34)+.102*sin(9.*q.z)+.31*w.x;
    float pillars=.39*cloudG(x-.12*q.y-.061,.066)+.17*cloudG(x+.34,.051)
                  +.26*cloudG(x-.205,.047);
    float edge=cliff-pillars+.04*w.w;
    float ridge=cloudG(q.z-.156,.218);
    float wall=(1.-smoothstep(-.096,.026,edge))*ridge;
    float clumps=sq(max(.04,.69+w.y*1.7+.89*w.z));
    float line=cloudG(edge,.022)+.28*cloudG(edge+.115,.036);
    float dust=wall*(2.7+10.*clumps);
    vec3 gold=mix(vec3(.53,.078,.008),vec3(1.64,.79,.215),smoothstep(-.17,.081,edge));
    vec3 gas=gold*(.22+clumps)*(line*1.38+.24*cloudG(edge,.21))*ridge;
    gas+=vec3(.253,.046,.009)*wall*(.06+clumps*.46);
    float inner=cloudG(q.z+.214,.31);
    float wisps=cloudG(q.y-.347+.37*w.x-q.z*.31,.048);
    vec3 cold=mix(vec3(.016,.061,.19),vec3(.057,.383,.49),sat(.55+w.x-q.y*.34));
    gas+=cold*inner*(.34+.49*clumps+wisps*1.5);
    gas+=vec3(.774,.216,.046)*cloudG(q.y-.56+w.z*.14+q.z*.45,.12)*inner*clumps;
    return vec4(gas,dust+.19*inner);
}

// M8. A broad diagonal dust rift separates two differently excited lobes.
vec4 cloudLagoon(vec3 p,vec4 w){
    vec3 q=p;
    q.xy=rotate2(-.36)*q.xy;
    float gap=q.x+.088*sin(7.3*q.y)+.173*w.x+.084*w.z;
    float channel=cloudG(gap,.072+.063*sat(.45-q.y));
    float ink=channel*cloudG(q.z-.14,.161);
    float d1=length((q+vec3(.237,-.031,.031))*vec3(1.,.77,1.12));
    float d2=length((q-vec3(.263,-.09,.09))*vec3(.88,1.2,1.4));
    float clumps=sq(max(.02,.81+w.y*1.43+.67*w.w));
    float rim=cloudG(min(d1,d2)-.344+.206*w.x,.031);
    float arc=cloudG(abs(gap)-.134,.021)*cloudG(q.z-.053,.156);
    float fire=cloudG(d1,.452)+.72*cloudG(d2,.391);
    vec3 gas=vec3(.58,.018,.081)*fire*(.30+.93*clumps);
    gas+=vec3(.99,.26,.17)*(arc+rim*.71)*clumps;
    gas+=vec3(.12,.45,.72)*cloudG(d2,.227)*(1.+clumps);
    gas+=vec3(1.35,.61,.22)*cloudG(d1,.126)*(1.+2.3*clumps);
    gas+=vec3(.13,.044,.16)*cloudG(q.z,.32)*sat(w.x+.36);
    return vec4(gas/(1.+ink),ink*(12.+25.*clumps)+.54*fire);
}

// NGC 2237. A tilted, hollow emission shell viewed through petal-like knots.
vec4 cloudRosette(vec3 p,vec4 w){
    p.yz=rotate2(.26)*p.yz;
    float r=length(p.xy);
    vec2 a=p.xy/max(.013,r);
    float petal=noise3(vec3(5.2*a,p.z*1.68));
    float edge=r-.46+.15*(petal-.51)+.185*w.x;
    float d=length(vec2(edge,p.z*1.44+.097*w.y));
    float knots=sq(max(.02,.79+1.9*w.y+.54*w.z));
    float rind=cloudG(d-.16,.034)+.46*cloudG(d-.262,.035);
    float rose=cloudG(d,.271);
    float mouth=cloudG(edge+.133,.052)*cloudG(p.z,.177);
    float finger=cloudG(edge+.019,.09)*smoothstep(.39,.69,petal)*cloudG(p.z-.15,.14);
    vec3 gas=vec3(.82,.028,.081)*(rose*.56+rind*.74)*(.21+knots);
    gas+=vec3(1.41,.336,.16)*mouth*(.12+knots);
    gas+=vec3(.043,.119,.29)*cloudG(length(p),.396)*(.31+knots*.43);
    return vec4(gas*(1.-.69*finger),.71*rose+finger*13.);
}

// 30 Doradus. Intersections of successive wind bubbles and dense, broken
// streamers near a young stellar association, with cool oxygen-rich interiors.
vec4 cloudWeb(vec3 p,vec4 w){
    float a=length((p-vec3(.172,.071,.054))*vec3(1.,1.4,1.))-.359+.276*w.x;
    float b=length((p+vec3(.247,.184,.11))*vec3(1.4,.96,1.))-.375+.266*w.y;
    float d=min(abs(a),abs(b));
    float knots=sq(max(.04,.69+1.83*w.y+.92*w.w));
    float thin=cloudG(d,.019)+.47*cloudG(d-.055,.014);
    float thick=cloudG(d,.093);
    float z=cloudG(p.z,.454);
    float web=cloudG(w.x+.43*w.y+p.z*.58,.045)*z;
    float dark=cloudG(a-.117,.043)*smoothstep(.032,.202,p.z);
    vec3 blue=vec3(.015,.084,.157)*(.16+knots*.64)*z;
    vec3 gas=blue+vec3(.36,.49,.73)*(web*.384+thick*.238)*knots;
    gas+=vec3(1.08,.44,.093)*thin*(.16+knots)*1.73;
    gas+=vec3(.78,.32,.25)*web*thick*(.1+knots);
    gas+=vec3(.49,.58,.92)*cloudG(length(p),.19)*(1.+2.*knots);
    return vec4(gas,.65*z+6.*dark*(.28+knots));
}

// A seed identifies only an invented cloud. Its orientation, aspect, spatial
// frequencies, turbulence and palette are independent deterministic draws.
float cloudRandom(uint k){
    k=k*747796405u+2891336453u;
    k=((k>>((k>>28u)+4u))^k)*277803737u;
    return float((k>>22u)^k)*(1./4294967296.);
}
vec3 cloudHue(float h){
    vec3 wave=.5+.5*cos(TAU*(vec3(h)+vec3(0.,.6666667,.3333333)));
    return .024+.89*wave*wave;
}
struct CloudStyle{
    int form;
    vec3 base,edge,scale,shift;
    vec4 shape;
};
CloudStyle cloudPalette(uint seed){
    CloudStyle s;
    uint k=seed*31u;
    s.form=int(seed%8u);
    float hue=cloudRandom(k);
    s.base=cloudHue(hue);
    s.edge=cloudHue(hue+.105+.55*cloudRandom(k+1u));
    s.scale=vec3(.79,.82,1.09)+vec3(.84,1.08,1.34)*
        vec3(cloudRandom(k+2u),cloudRandom(k+3u),cloudRandom(k+4u));
    s.shift=vec3(cloudRandom(k+5u),cloudRandom(k+6u),cloudRandom(k+7u))*29.;
    s.shape=vec4(cloudRandom(k+8u),cloudRandom(k+9u),cloudRandom(k+10u),cloudRandom(k+11u));
    return s;
}
vec4 cloudFantasy(CloudStyle s,vec3 p,vec4 w){
    vec3 q=p*s.scale;
    q+=w.yzx*vec3(.07,.09,.12);
    float boost=.087+.26*s.shape.x;
    float radius=.39+.27*s.shape.y;
    float d=0.;
    float r=length(q);
    if(s.form==0){
        // Hollow volume with a partial second shell.
        d=min(abs(r-radius),abs(length(q-vec3(.31,.08,.0))-radius*.69));
    }else if(s.form==1){
        q.y=abs(q.y)-.464;
        d=length(q*vec3(1.48,.78,1.01))-.76*radius;
    }else if(s.form==2){
        d=length(vec2(length(q.xy)-.84*radius,q.z))-.17;
    }else if(s.form==3){
        vec2 axis=q.xy/max(.024,length(q.xy));
        float twist=sin(q.z*7.+dot(axis,vec2(5.,7.)));
        d=length(q.xy)-radius*.63+.197*twist+.39*q.z;
    }else if(s.form==4){
        q.xz=rotate2(q.y*(3.+7.3*s.shape.w))*q.xz;
        q.x=abs(q.x)-.29;
        d=length(q.xz)-.197+.13*q.y;
    }else if(s.form==5){
        q.xy=rotate2(6.*length(q.xy))*q.xy;
        d=length(vec2(min(abs(q.x),abs(q.y)),q.z))-.15;
    }else if(s.form==6){
        float a=length(q-vec3(-.26,.15,.08))-radius;
        float b=length(q-vec3(.27,-.169,.18))-.69*radius;
        d=max(a,-b);
    }else{
        d=q.y+.19*sin(8.*q.x)+.23*sin(4.5*q.z);
    }
    d+=boost*w.x;
    float grain=sq(max(.02,.71+1.7*w.y+.81*w.w));
    float ridge=cloudG(d,.019)+.48*cloudG(d+.063,.021);
    float aura=cloudG(d,.164+.16*s.shape.z);
    float wisps=cloudG(w.x+.33*d,.036);
    float dark=cloudG(d-.131,.084)*smoothstep(.04,.32,q.z)*s.shape.w;
    vec3 gas=s.base*(.27*aura+.092*wisps)*(.21+grain);
    gas+=s.edge*(ridge*.59+wisps*.29)*grain;
    gas+=mix(s.base,s.edge,.63)*cloudG(r,.56)*(.15+.64*grain);
    return vec4(gas,.75*aura+12.*dark*grain);
}

// Integrate emission through the extinction of all foreground samples. The
// stellar group has fixed object-space positions and a pixel-filtered PSF.
vec3 cloudGroup(vec3 ro,vec3 rd,vec3 source,float pixel,int members,float spread,uint salt){
    vec3 light=vec3(0.);
    for(int j=0;j<members;++j){
        uint k=uint(4*j)+salt;
        vec3 shift=vec3(cloudRandom(k),cloudRandom(k+1u),cloudRandom(k+2u))-.5;
        vec3 star=source-ro+shift*(j==0?0.:spread);
        float t=dot(rd,star);
        if(t<=0.)continue;
        vec3 delta=star-rd*t;
        float r2=dot(delta,delta);
        if(r2>.027)continue;
        float power=cloudRandom(k+3u);
        float sigma=mix(.00082,.0021,power);
        float psf=sq(sigma)+sq(pixel*.51*t);
        float core=exp(-r2/psf)*sq(sigma)/psf;
        float glow=.000011/(r2+.000022)*exp(-r2*277.);
        vec3 tint=mix(vec3(.46,.61,1.),vec3(1.,.75,.55),power);
        light+=tint*(9.7*core+glow)*(.29+.89*power);
    }
    return light;
}

// Very thin ionisation fronts fall between samples of a coarse volume.
// Intersect nested curved fronts analytically and evaluate the fragmented
// dust on them in object space. The observer may also pass through a front.
vec4 cloudFront(int kind,CloudStyle style,vec3 p,float foot,int level){
    vec3 q=p;
    q.xy=rotate2(level==1?.51:-.29)*q.xy;
    q*=level==1?vec3(1.39,1.04,.82):vec3(.91,1.86,1.23);
    vec3 salt=kind==42?style.shift:vec3(float(kind-35),float(level),2.);
    vec4 f1=cloudWeather(q,salt,foot,2);
    vec3 v=q*4.1+f1.x*1.23;
    vec4 f2=cloudWeather(v,salt.zxy,foot*4.,1);
    float depth=f1.x+.18*f2.x+.092*f2.y;
    float dust=smoothstep(.062,.426,depth);
    float silk=cloudG(depth-.079,.043)+.42*cloudG(depth+.025,.017);
    float veil=sq(sat(.6+f1.y+.49*f2.x));
    float grit=sq(sat(.64+.49*f1.z+.44*f2.z));
    float weight=sat(.66+.84*f1.x+.44*f1.y);
    vec3 hue=vec3(.77,.162,.327);
    float energy=.4;
    if(kind==36){
        hue=mix(vec3(.227,.111,.287),vec3(.93,.236,.34),sat(.5+p.x+.86*p.y));
        energy=(.16+.75*smoothstep(-.17,.21,p.x+p.y));
        hue=mix(hue,vec3(.83,.434,.215),smoothstep(.11,.38,p.x-.47*p.y+.126*f1.z));
        dust*=.54;
    }else if(kind==37){
        hue=vec3(.28,.127,.048);
        energy=.09;
        dust*=.34;
    }else if(kind==38){
        hue=mix(vec3(1.,.346,.044),vec3(.104,.47,1.),smoothstep(-.16,.15,p.y));
        energy=.60;
    }else if(kind==39){
        hue=vec3(.97,.134,.132);
        energy=.38;
    }else if(kind==40){
        hue=vec3(1.,.108,.044);
        energy=.42*smoothstep(.084,.39,length(p.xy));
    }else if(kind==41){
        hue=mix(vec3(.14,.46,.57),vec3(1.,.36,.047),sat(.74+f1.x));
        energy=1.12;
    }else if(kind==42){
        hue=style.edge;
        energy=.33;
    }
    vec3 scatter=energy*hue*grit*(.27*veil+.54*silk)*weight;
    return vec4(scatter,(.34+veil)*dust);
}

vec4 luminousCloud(int kind,float seed,vec3 ro,vec3 rd,float pixel,float time,int quality){
    float mid=-dot(ro,rd);
    vec3 offset=ro+rd*mid;
    float delta=1.-dot(offset,offset);
    if(delta<=0.)return vec4(0.);
    float edge=sqrt(delta);
    float start=max(-edge,-mid);
    if(start>=edge)return vec4(0.);
    uint key=kind==42?uint(clamp(seed,1.,9999.)):uint(kind);
    CloudStyle style=cloudPalette(key);
    vec3 drift=vec3(.063*sin(time*.069),.041*sin(time*.052),.032*cos(time*.087));
    float scale=1.;
    if(kind==42){
        float turn=TAU*cloudRandom(key*31u+12u);
        float tilt=(cloudRandom(key*31u+13u)-.5)*1.78;
        offset.xy=rotate2(turn)*offset.xy;
        offset.yz=rotate2(tilt)*offset.yz;
        rd.xy=rotate2(turn)*rd.xy;
        rd.yz=rotate2(tilt)*rd.yz;
        ro=offset-rd*mid;
        drift+=style.shift;
        scale=.71+1.26*style.shape.x;
    }
    vec3 source=kind==36?vec3(-.092,.016,.045):kind==38?vec3(.174,.215,-.18):
                kind==39?vec3(-.232,-.041,-.01):vec3(0.);
    float starDepth=dot(rd,source-offset);
    float starsThrough=1.;
    int steps=19+13*quality;
    float ds=(edge-start)/float(steps);
    float phase=quality==0?0.:.5*float(f.state.z&1u);
    float shift=.28+.44*fract(dot(gl_FragCoord.xy,vec2(.75487766,.56984029))+phase);
    vec3 total=vec3(0.);
    float trans=1.;
    for(int j=0;j<steps;++j){
        float t=start+(float(j)+shift)*ds;
        vec3 p=offset+rd*t;
        float fade=1.-smoothstep(.56,1.,dot(p,p));
        vec4 w=cloudWeather(p*vec3(1.,1.,.49)*scale,drift,pixel*(mid+t),quality);
        vec4 medium;
        if(kind==36)medium=cloudOrion(p,w);
        else if(kind==37){
            medium=cloudInk(p,w);
            // In the opaque core allow the eye to adapt to faint, diffuse
            // scattered starlight. Keep extinction against the Milky Way.
            float adapt=1.-smoothstep(.36,.98,length(ro));
            float side=.34+.66*sq(.5+.5*dot(rd,vec3(.48,.80,.36)));
            float clumps=sq(sat(.51+.51*w.y+.42*w.w));
            medium.rgb+=adapt*medium.a*side*clumps*vec3(.17,.103,.071);
        }
        else if(kind==38)medium=cloudCarina(p,w);
        else if(kind==39)medium=cloudLagoon(p,w);
        else if(kind==40)medium=cloudRosette(p,w);
        else if(kind==41)medium=cloudWeb(p,w);
        else medium=cloudFantasy(style,p,w);
        float lengthStep=ds*fade;
        float optical=lengthStep*medium.a;
        float absorb=exp(-optical);
        float emission=optical>.0001?(1.-absorb)/optical:1.;
        total+=trans*lengthStep*emission*medium.rgb;
        trans*=absorb;
        if(t<starDepth)starsThrough=trans;
        if(trans<.001)break;
    }
    for(int level=1;level<=2;++level){
        float radius=level==1?.575:.931;
        vec3 centre=level==1?vec3(.102,.097,-.033):vec3(-.061,.009,-.014);
        float t=dot(centre,rd);
        vec3 tangent=offset+t*rd-centre;
        float disc=radius*radius-dot(tangent,tangent);
        if(disc<=0.)continue;
        t-=sqrt(disc);
        if(t<=start)continue;
        vec3 p=offset+rd*t;
        vec4 front=cloudFront(kind,style,p,pixel*(mid+t),level);
        float depth=smoothstep(.0,.12,mid+t)*smoothstep(.0,.39,disc);
        float tFront=exp(-depth*front.w);
        float lit=sat(4.*length(total));
        total=total*tFront+front.rgb*depth*(kind==37?.34:lit);
        trans*=tFront;
        if(t<starDepth)starsThrough*=tFront;
    }
    if(kind!=37){
        int members=kind==36?5:kind==41?21:kind==42?5+int(style.shape.y*9.):11;
        float spread=kind==36?.058:kind==41?.236:.343;
        total+=starsThrough*cloudGroup(ro,rd,source,pixel,members,spread,key*29u);
    }
    return vec4(total,1.-trans);
}
