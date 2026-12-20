// Radiative model for sandbox ejecta. The contact event supplies the evolving
// centre and age. This optical envelope is distinct from massive fragments.
// Expansion begins in free flight and decelerates as surrounding gas is swept up.
vec3 nova(vec3 color,vec3 ray,float nearest){
    float age=f.eventData.x;
    vec3 centre=f.obj[0].pos.xyz;
    float along=dot(centre,ray);
    vec3 offset=ray*along-centre;
    float impact=length(offset);
    if(age<0.){
        if(f.state.x!=9u || along<=0.)return color;
        float rim=max(0.,impact/max(f.obj[0].pos.w,.01)-1.);
        float pulse=.5+.5*sin(6.*f.screen.z);
        return color+vec3(.29,.094,.035)*exp(-2.8*rim)*(.52+.48*pulse);
    }
    float radius=1.3+2.7*(pow(1.+1.85*age,.52)-1.);
    float power=clamp(sqrt(max(.01,f.eventData.y)),.77,1.42);
    float flash=exp(-5.2*age);
    float hot=exp(-1.22*age);
    if(along>0.){
        // Extended scattered radiance at shock breakout, not a full-screen fade.
        float glare=18.*flash/(1.+sq(impact/1.7));
        color+=power*(vec3(.69,.82,1.)*glare+vec3(1.,.62,.27)*2.3*hot*exp(-impact*.7));
    }

    // Clip the volume to the observer and opaque photosphere. Work in expanding
    // coordinates so neighbouring filaments travel together rather than popping.
    offset/=radius;
    float b2=dot(offset,offset);
    float bound=1.19;
    if(b2>=bound*bound)return color;
    float halfChord=sqrt(bound*bound-b2);
    float entry=max(-halfChord,-along/radius);
    float exitPoint=min(halfChord,(nearest-along)/radius);
    if(exitPoint<=entry)return color;
    int steps=10+int(f.state.w)*6;
    float segment=(exitPoint-entry)/float(steps);
    vec3 rnd=fract(gl_FragCoord.xyx*vec3(.1031,.1030,.0973));
    rnd+=dot(rnd,rnd.yzx+33.33);
    float seed=fract((rnd.x+rnd.y)*rnd.z);
    float sampleZ=entry+segment*(.16+.68*seed);
    float ageWarp=log(1.+age);
    float haze=power*(.87+1.8*hot)/(1.+.075*age);
    float transmittance=1.;
    vec3 radiance=vec3(0.);
    const vec3 axis=vec3(.366,.872,-.323);
    for(int j=0;j<steps;j++,sampleZ+=segment){
        vec3 p=offset+ray*sampleZ;
        float r=length(p);
        if(r<.12 || r>1.16)continue;
        vec3 n=p/r;
        float lat=dot(n,axis);
        float fold=noise3(n*3.3+axis*ageWarp*.34);
        // Corrugated shell and radial fingers. Short waves are advected with
        // the contact surface, long waves follow the asymmetric outflow.
        vec3 q=n*(4.3+.94*r)+p*1.14+axis*(1.42*fold-.12*ageWarp);
        float knot=noise3(q);
        float detail=noise3(q*2.77+knot);
        float ripple=knot*.72+detail*.28;
        float flow=fold*.22+ripple*.27+.085*lat*lat;
        float crest=r-.46-flow;
        float mist=exp(-sq(crest*5.));
        float silk=1.-smoothstep(.006,.071,abs(crest+.056*(detail-.5)));
        float finger=exp(-sq((r-.57)*4.))*smoothstep(.51,.79,ripple);
        float shock=exp(-sq((r-.966-.105*fold)*26.))*(.2+ripple);
        float fringe=1.-smoothstep(1.07,1.16,r);
        float fleck=1.;
        if(f.state.w>0u && abs(crest)<.27){
            fleck=.35+1.3*noise3(q*6.+ripple*3.);
        }
        float cloud=(.33*mist+1.04*silk+finger)*fleck;
        float density=cloud*(.31+1.32*fold)+.28*shock;
        float warm=smoothstep(.32,.68,.64*fold+.36*detail+.29*crest+.36*hot);
        vec3 tint=mix(vec3(.023,.316,.46),vec3(.97,.295,.061),warm);
        vec3 gas=tint*cloud*(.23+1.7*ripple*ripple);
        gas+=vec3(.21,.47,.73)*shock*(.25+hot);
        gas+=vec3(1.,.76,.46)*silk*sq(fold)*.92;
        gas+=vec3(.07,.18,.36)*exp(-sq((r-.37)*5.))*sq(knot);
        radiance+=transmittance*gas*segment*fringe;
        transmittance*=exp(-density*segment*fringe*1.26);
    }
    // Sub-step cooling layers are too thin for regular samples. Resolve
    // both shell crossings analytically and advect the bright strands with
    // the same expanding local coordinates. Suppress the grazing singularity.
    if(b2<.81 && f.state.w>0u){
        float crossing=sqrt(.81-b2);
        for(int face=0;face<2;face++){
            float z=face==0?-crossing:crossing;
            if(z<entry||z>exitPoint) continue;
            vec3 p=offset+ray*z;
            float warp=fbm(p*3.3+ageWarp*axis*.29);
            float knots=fbm(p*15.+warp*3.);
            float lace=abs(knots-.49+.11*sin(warp*17.));
            float strands=(1.-smoothstep(.004,.042,lace))*(.04+.42*sq(warp));
            vec3 tint=mix(vec3(.05,.62,.98),vec3(1.3,.54,.16),smoothstep(.39,.54,warp));
            radiance+=tint*strands*smoothstep(.0,.29,crossing)*(face==0?1.:transmittance*.58);
        }
    }
    return color*transmittance+radiance*haze;
}
