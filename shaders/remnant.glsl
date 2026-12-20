// A procedural analogue of the Pa 30 remnant. The stellar wind, the
// shock-heated gas and the thin, faster knots have distinct length scales.
// Each fan is a family of radial ejecta trajectories in the *object* frame.
// Intersect its plane to look up a nearby trajectory in constant time. This
// avoids stepping over very thin streams when sampling the surrounding gas.
const vec3 paPole[10]=vec3[10](
    vec3( .099844, .378987,.92),vec3(-.646244,-.415655,.64),
    vec3( .948971,-.162955,.27),vec3(-.359136, .463596,.81),
    vec3(-.069377,-.838801,.54),vec3( .675852, .625399,.39),
    vec3(-.141066,-.000707,.99),vec3( .549902,-.498707,.67),
    vec3(-.089485, .964102,.25),vec3(-.530267,-.698868,.48));

float paNoise(float x) {
    float u=fract(x);
    return mix(hash(floor(x)),hash(floor(x)+1.),u*u*(3.-2.*u));
}

vec3 paStreams(vec3 ro,vec3 rd,float pixel,float expansion,float time,int quality) {
    vec3 result=vec3(0.);
    int count=6+2*quality;
    for(int j=0;j<count;j++){
        vec3 pole=paPole[j];
        float incidence=dot(pole,rd);
        if(abs(incidence)<.045)continue;
        float t=-dot(ro,pole)/incidence;
        if(t<=0.) continue;
        vec3 p=(ro+rd*t)/expansion;
        float r=length(p);
        if(r>.998 || r<.045) continue;
        vec3 ax=normalize(vec3(pole.y,-pole.x,0.));
        vec3 ay=cross(pole,ax);
        float angle=atan(dot(p,ay),dot(p,ax))/TAU+.5;
        float sectors=39.+float(j)*3.;
        float u=angle*sectors;
        float id=mod(floor(u),sectors)+float(j)*107.;
        float h=hash(id+14.), jet=hash(id+1251.), power=hash(id+2907.);
        float cell=fract(u)-.24-.52*h;
        vec3 n=p/r;
        // Several coherent lobes in the surrounding gas impede the ejecta.
        // Evaluated on the unit sphere so the asymmetry rotates with the cloud.
        float curl=sin(dot(n,vec3(7.2,12.4,4.5)));
        float corrugation=sin(dot(n,vec3(17.3,-11.8,8.5))+curl*1.3);
        float rim=smoothstep(-.65,.15,dot(n,vec3(-.66,.77,.21))+.18*curl);
        float lobe=sat(.56+.31*curl+.29*corrugation);
        float swarm=(.062+.938*rim)*(.18+1.54*lobe);
        float tip=mix(.39+.28*jet,.557+.438*jet,.35*rim+.65*lobe);
        float extent=min(.995,tip+.04+.18*h);
        float base=.065+.24*hash(id+7700.);
        if(r>extent+.005||r<base)continue;
        // Project the distance transverse to the stream onto the image.
        // The extra term limits the footprint for almost end-on views.
        float foreshorten=length(cross(rd,n));
        float lateral=cell*(TAU/sectors)*r*abs(incidence)/max(.12,foreshorten);
        float foot=max(.00010,t*pixel/expansion);
        float sigma=.00062+.0013*power+.00064*r;
        float width=sqrt(sigma*sigma+sq(.49*foot));
        float longitudinal=(r-tip)*foreshorten;
        float impact=longitudinal/(.013+.023*h+foot);
        float wake=exp(-sq(impact*(impact>0.?1.2:.36)));
        float head=exp(-sq(impact*2.4));
        float along=r*18.+id*3.7-time*.041;
        float twist=paNoise(along)-.5;
        float side=lateral-twist*.012*r;
        // Analytic compact condensations remain bright at subpixel scales.
        if(power>.19){
            float seed=hash(id+3104.);
            float rx=mix(base+.022,tip,seed);
            float across=lateral+.009*(hash(id+782.)-.5);
            float gap=sq((r-rx)*foreshorten)+sq(across);
            float psf=sq(.0016)+sq(foot*.48);
            float bright=exp(-gap/psf)*(.000028/psf)+.007*exp(-gap/.00032);
            result+=mix(vec3(1.,.55,.25),vec3(.67,.85,1.),smoothstep(.11,.36,r))
                    *bright*smoothstep(.06,.30,abs(incidence))*(.09+1.36*sq(power))*(.55+.47*swarm);
        }
        float strength=smoothstep(.045,.25,abs(incidence))
                      *smoothstep(.006,.22,min(fract(u),1.-fract(u)))
                      *smoothstep(base,base+.145,r)*(1.-smoothstep(extent-.075,extent+.004,r));
        if(abs(side)>.072+2.*foot)continue;
        float fibre=exp(-sq(side/width))*(sigma/width);
        float split=side-.025*r*(.55+twist)*sin(9.6*r+id);
        float thread=exp(-sq(split/width))*(sigma/width);
        float strand=side+.020*r*(.20+h)+.008*twist;
        float vein=exp(-sq(strand/(width*.79)))*(sigma/width);
        float beads=paNoise(along*3.17);
        float gas=exp(-sq(side/(.005+.009*r+foot*.7)));
        // The brightest knots break up into compact, granular blue heads.
        float sparks=0.;
        if(abs(impact)<6. && gas>.004){
            float knots=noise3(p*142.+id);
            float fine=noise3(p*236.+id);
            sparks=gas*wake*(.031+pow(sat(.61*knots+.62*fine),10.)*2.2);
        }
        float flare=sq(power);
        float density=(.12+.88*flare)*(.19+1.56*beads);
        float rays=(fibre*(.235+.44*head)+thread*(.18+.31*wake)+vein*(.14+.19*beads))*(.48+.47*r);
        float filaments=(rays+gas*(.005+.013*beads))*(.65+.50*twist);
        float knots=sparks*(.22+.59*power)+gas*wake*.015;
        vec3 tint=mix(vec3(1.,.34,.095),vec3(.23,.49,1.),smoothstep(.10,.36,r));
        tint=mix(tint,vec3(.73,.86,1.),flare*.27);
        result+=strength*density*(tint*((.068+.21*swarm)*filaments+1.3*knots*swarm)
                 +vec3(.12,.21,.39)*head*fibre*swarm);
    }
    return result*(10./float(count));
}

vec4 remnant(vec3 ro,vec3 rd,float pixel,float time,int quality) {
    float at=-dot(ro,rd);
    vec3 offset=ro+at*rd;
    float b2=dot(offset,offset);
    if(b2>=1.)return vec4(0.);
    float edge=sqrt(1.-b2);
    float start=max(0.,at-edge),stop=at+edge;
    if(stop<=start)return vec4(0.);
    // Homologous expansion bounded to keep the debris in the local volume.
    float expansion=.998-.044*exp(-max(0.,time)*.044);
    vec3 filaments=paStreams(ro,rd,pixel,expansion,time,quality);
    vec3 gas=vec3(0.);
    float optical=0.;
    int steps=12+5*quality;
    float ds=(stop-start)/float(steps);
    for(int i=0;i<steps;++i){
        float t=start+(float(i)+.5)*ds;
        vec3 p=(ro+rd*t)/expansion;
        float r=length(p);
        if(r>.94)continue;
        vec3 dir=p/max(.053,r);
        vec3 q=dir*3.2+p*2.4;
        float rough=noise3(q+vec3(3.3,.87,1.2));
        float knot=noise3(q*2.1+rough*.93);
        float fine=noise3(q*4.6+1.8*knot);
        float cloud=sat(.75*rough+.51*knot+.20*fine-.33);
        float fold=exp(-sq((rough+.29*knot+.09*fine-.69)*19.));
        float shell=exp(-sq((r-.57+.24*(knot-.5))/.206))*(1.-smoothstep(.8,.94,r));
        float blue=shell*sq(cloud)*(.083+.49*fold+.077*fine);
        float hot=exp(-sq(r/.183))*(.09+2.3*sq(cloud)+1.1*fold*knot);
        gas+=ds*(vec3(.32,.53,.89)*blue+vec3(1.,.32,.086)*hot);
        optical+=ds*(blue*2.5+hot);
    }
    // The source and the inner wind are narrower than a ray-marching step.
    // Use their analytic column profiles, with a filtered point-spread core.
    vec3 wind=vec3(0.);
    if(at>0.){
        float radius=sqrt(b2);
        float footprint=max(.00001,pixel*at);
        float width=sqrt(.000030+sq(.58*footprint));
        float star=exp(-b2/sq(width))*.00046/sq(width);
        float aureole=.00026/(b2+.00011)*exp(-radius*10.);
        wind=star*vec3(1.,.91,.76)+aureole*vec3(1.,.49,.16);
        wind+=vec3(.115,.024,.003)*exp(-sq(radius/.121));
        optical+=star+.3*aureole;
    }
    vec3 color=gas+wind+filaments;
    optical+=dot(filaments,vec3(.17,.26,.11));
    return vec4(color,1.-exp(-optical));
}
