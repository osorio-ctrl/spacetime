// Emissivity and extinction in units of the catalogue envelope. The colour
// channels describe narrow-band palettes rather than measured photometry.
float plume(float d,float width){return exp(-sq(d/width));}

vec3 centralLight(vec3 ro,vec3 rd,vec3 pos,float pixel,float size,vec3 tint){
    vec3 target=pos-ro;
    float t=dot(target,rd);
    if(t<=0.)return vec3(0.);
    vec3 delta=target-rd*t;
    float b2=dot(delta,delta);
    float width2=sq(size)+sq(pixel*t*.58);
    float flux=sq(size)/width2;
    float core=12.*flux*exp(-b2/width2);
    float scatter=.00019/(b2+.00007)*exp(-sqrt(b2)*27.);
    vec3 side=normalize(cross(abs(rd.y)<.97?vec3(0,1,0):vec3(1,0,0),rd));
    vec2 q=rotate2(.18)*vec2(dot(side,delta),dot(cross(rd,side),delta));
    float spikes=plume(min(abs(q.x),abs(q.y)),sqrt(width2)*.31)*exp(-sqrt(b2)*28.);
    return (core+scatter+.54*spikes)*tint;
}

vec4 bipolarWind(vec3 p,float time,float ripple){
    // Two open bubbles pinched by a much denser equatorial outflow.
    float y=abs(p.y);
    float r=length(p.xz);
    float wall=.144+.353*sqrt(max(.0,1.-sq((y-.48)/.49)));
    float d=r-wall+.093*ripple;
    float curve=plume(y-.53,.37);
    float rim=plume(p.z,.22)+.17*plume(p.z,.46);
    float ridges=plume(y-.538-.087*ripple,.021)+.68*plume(y-.405+.08*ripple,.019);
    float knots=noise3(p*21.+3.*ripple);
    float edge=1.-smoothstep(.52,.83,y+.15*ripple);
    float turbulence=noise3(p*49.+ripple*2.);
    float foam=sq(.47+turbulence+.42*ripple);
    float stripe=plume(d,.021)+.42*plume(d+.052,.015)+.29*plume(d+.108,.02);
    vec3 hue=mix(vec3(1.,.048,.004),vec3(.96,.32,.013),smoothstep(-.06,.17,-d+.12*ripple));
    vec3 rgb=hue*edge*(stripe*foam*.88+.05*plume(d,.075))*(.018+1.05*rim)*(.32+curve);
    rgb+=vec3(1.46,.26,.009)*plume(d,.044)*ridges*(.28+knots)*(.4+1.18*abs(p.x));
    rgb+=vec3(.58,.026,.001)*plume(d,.083)*curve*pow(knots,5.);
    rgb+=vec3(.018,.004,.0003)*edge*plume(d+.10,.19)*(.68+.45*ripple);
    // Molecular waist and concentric ionisation fronts. A tilted inner
    // ellipsoid lets the central star appear slightly off-centre.
    vec3 q=p-vec3(.009,-.009,.0);
    q.yz=rotate2(.19)*q.yz;
    float ring=length(q.xy*vec2(.84,1.025))+.008*ripple;
    rgb+=vec3(.63,.21,.094)*(.16+foam)*plume(ring-.159+.028*ripple,.014)*plume(q.z,.048);
    rgb+=vec3(.06,.086,.019)*plume(length(p),.252);
    return vec4(rgb,.36*edge*plume(d,.038)*foam);
}

vec4 southernWind(vec3 p,float ripple){
    p.xy=rotate2(.24)*p.xy;
    vec3 q=p*vec3(1.24,1.69,1.57);
    float r=length(q);
    float fine=noise3(94.*p+2.5*ripple);
    float d=r-.858+.184*ripple+.019*(fine-.5)+.028*sin(p.y*11.);
    float strand=plume(d,.057)+.34*plume(d-.132,.075)+.15*plume(d-.27,.051);
    float skin=sq(.34+fine+.51*ripple);
    float inner=1.-smoothstep(-.19,.059,d);
    vec3 amber=mix(vec3(.86,.27,.034),vec3(1.64,1.17,.35),smoothstep(-.10,.13,-d+.1*ripple));
    vec3 rgb=amber*(strand*(.07+skin)*.84+.096*plume(d-.045,.13))*(.026+plume(p.z,.264));
    rgb*=.09+1.39*noise3(21.*p+4.*ripple);
    rgb+=vec3(1.26,.87,.24)*plume(d,.022)*pow(fine*1.18,4.)*plume(p.z,.32);
    vec3 oxygen=mix(vec3(.004,.027,.03),vec3(.015,.119,.146),smoothstep(.13,.77,r+.37*ripple));
    rgb+=oxygen*inner*(.51+.46*fine+.91*ripple);
    // A dusty arc in front of the blue chamber.
    float lane=p.x+.137+.059*sin(3.6*p.y)+ripple*.135;
    float soot=inner*plume(lane,.011)*smoothstep(-.35,.14,p.z)*skin;
    return vec4(rgb,.81*strand*skin+3.8*soot);
}

vec4 helixWind(vec3 p,float ripple){
    // Nested tilted tori with cometary knots. Stretch density along the
    // radial direction from the ionising white dwarf, including on the far side.
    p.yz=rotate2(-.29)*p.yz;
    float r=length(p.xy);
    float z=p.z-.064*sin(p.x*6.)-.035*ripple;
    vec2 polar=p.xy/max(length(p.xy),.001);
    float patchiness=noise3(vec3(polar*5.7,r*3.)+ripple*.75);
    float arc=length(vec2(r-.61-.115*ripple,z*1.43));
    vec3 dir=p/max(length(p),.001);
    float spokes=noise3(65.*dir+p*4.);
    float grain=noise3(p*58.+spokes*.85);
    float ridges=noise3(147.*dir+4.*p+spokes);
    float gap=r-.493+.17*ripple+.228*(spokes-.48)+.168*(patchiness-.5);
    float density=plume(arc+.058*ripple,.183)*smoothstep(-.098,.08,gap);
    float teeth=plume(gap,.075)*plume(z,.17)*pow(sat(spokes+.24*ridges),4.);
    float edge=.25+1.53*grain+.79*ripple;
    float clumps=sq(max(0.,edge-.35))*sq(.37+ridges);
    float shell=plume(arc-.14+.18*ripple,.04)+.46*plume(arc-.216+.25*ripple,.026);
    vec3 hue=mix(vec3(.002,.12,.183),vec3(.86,.19,.041),smoothstep(.51,.72,r+.15*ripple));
    vec3 rgb=density*(.13+clumps)*hue*1.05;
    rgb+=vec3(1.38,.46,.131)*shell*(clumps+.11)*smoothstep(.45,.71,r);
    rgb+=vec3(.51,.60,.72)*teeth*(.13+3.6*grain);
    rgb+=vec3(.67,.31,.12)*plume(gap-.084,.027)*plume(z,.17)*sq(ridges*1.32);
    float textureMask=noise3(vec3(polar*18.,p.z*2.)+1.25*ripple);
    rgb*=.011+7.3*pow(sat(.54*textureMask+.46*patchiness+.54*ripple+.28*(grain-.5)),4.)*(.23+spokes);
    rgb+=vec3(.04,.23,.31)*plume(gap+.011,.064)*plume(z,.079)*spokes;
    rgb+=vec3(.002,.028,.062)*plume(r,.39)*plume(z,.34);
    return vec4(rgb,.5*density*clumps+.96*teeth+.22*shell);
}

vec4 planetaryShell(int kind,vec3 ro,vec3 rd,float pixel,float time,int quality){
    if(kind==30){
        ro.xy=rotate2(-.065)*ro.xy; rd.xy=rotate2(-.065)*rd.xy;
        ro.yz=rotate2(-.44)*ro.yz; rd.yz=rotate2(-.44)*rd.yz;
    }
    float mid=-dot(ro,rd);
    vec3 tangent=ro+mid*rd;
    float span=sqrt(max(0.,1.-dot(tangent,tangent)));
    float start=max(-mid,-span);
    int steps=24+quality*16;
    float ds=(span-start)/float(steps);
    float jitter=fract(dot(gl_FragCoord.xy,vec2(.754877666,.569840296))+.5*float(f.state.z&1u));
    vec3 sum=vec3(0.);
    float trans=1.;
    float age=mod(time*.013,128.);
    for(int j=0;j<steps;j++){
        vec3 p=tangent+rd*(start+(float(j)+jitter)*ds);
        float taper=1.-smoothstep(.91,1.,dot(p,p));
        float ripple=fbm(p*8.7+noise3(3.7*p+age)*1.6)-.49;
        ripple+=.26*(noise3(p*32.-age*2.)-.5);
        vec4 density;
        if(kind==30)density=bipolarWind(p,time,ripple);
        else if(kind==31)density=southernWind(p,ripple);
        else density=helixWind(p,ripple);
        float path=ds*taper;
        sum+=trans*density.rgb*path;
        trans*=exp(-path*density.a);
    }
    if(kind==30){
        // Thin, tilted inner ionisation front. Intersect the midplane
        // analytically to avoid skipping the rim at lower step counts.
        vec3 o=ro-vec3(.009,-.009,0.),d=rd;
        o.yz=rotate2(-.11)*o.yz;d.yz=rotate2(-.11)*d.yz;
        if(abs(d.z)>.018){
            float t=-o.z/d.z;
            vec3 q=o+t*d;
            if(t>0.&&dot(q,q)<.09){
                float ring=length(q.xy*vec2(.86,1.056))+.012*(noise3(q*34.)-.5);
                float core=1.-smoothstep(.069,.092,ring);
                float front=plume(ring-.095,.012);
                float pink=plume(ring-.117,.015);
                vec3 tint=mix(vec3(.0,.037,.023),vec3(.003,.68,.50),smoothstep(.0,.084,ring));
                vec3 iris=tint*core+vec3(.95,1.56,1.49)*front+vec3(1.09,.077,.19)*pink;
                float a=smoothstep(.018,.18,abs(d.z))*smoothstep(0.,.014,t);
                sum=mix(sum,iris,a*(1.-smoothstep(.118,.146,ring)));
                trans*=1.-a*core;
            }
        }
    }
    vec3 star=kind==30?vec3(-.023,.002,.0):kind==31?vec3(.046,-.022,.0):vec3(0.);
    vec3 tint=kind==34?vec3(.19,.79,1.94):vec3(1.);
    sum+=centralLight(ro,rd,star,pixel,kind==30?.0026:.006,kind==30?tint*.32:tint);
    if(kind==31)sum+=centralLight(ro,rd,vec3(.011,-.016,.014),pixel,.0014,vec3(.42,.55,.76));
    return vec4(sum,1.-trans);
}
