// All lengths in the rest frame of an illustrative active nucleus. A thin
// radiating photosphere splits the thick, dusty torus and jets into two
// ordered intervals. RGB is already premultiplied, alpha is extinguished light.
void agnLayer(inout vec4 sum,vec3 source,float opticalDepth){
    float absorbed=(1.-sum.a)*(1.-exp(-max(0.,opticalDepth)));
    sum+=vec4(source,1.)*absorbed;
}

// The radial derivative of angular velocity winds the short-lived knots. Two
// persistent logarithmic arms remain continuous across the angular seam.
void agnPlane(inout vec4 sum,vec3 p,vec3 ray,float footprint,float time){
    float r=max(length(p.xz),.001);
    if(r>.795)return;
    vec2 radial=p.xz/r;
    float pitch=5.9*log(r+.032)-.39*time;
    vec2 spiral=rotate2(pitch)*radial;
    float arm=2.*spiral.x*spiral.y;
    vec2 gas=rotate2(-.42*time-1.8*pitch)*radial;
    float knot=noise3(vec3(gas*4.6,r*14.-.21*time));
    float bend=.014*arm+.012*(knot-.5);
    float annulus=r+bend;
    float streak=noise3(vec3(radial*5.1,annulus*96.+.31*time));
    float fine=noise3(vec3(gas*8.3,annulus*263.+streak*.61));
    float blur=smoothstep(.002,.013,footprint);
    float bands=mix(.14+1.9*sq(streak)+1.35*sq(fine),.86,blur);
    float light=(.58+.67*knot+.24*arm)*bands;
    float fade=1.-smoothstep(.43,.79,annulus);
    float shift=1.-.29*dot(ray.xz,vec2(radial.y,-radial.x));
    vec3 temp=mix(vec3(1.,.38,.112),vec3(1.,.82,.55),exp(-1.92*r));
    temp=mix(temp,vec3(.88,.951,1.),1.-smoothstep(.02,.20,r));
    float flux=(.058+3.8/(1.+sq(8.6*r)))*sq(shift)*light;
    agnLayer(sum,temp*flux,fade*(1.10+1.5*knot)/max(.08,abs(ray.y)));
}

// A pair of outward-travelling, widening magnetised plumes. Their radiating
// spines and hollow sheaths have different opening angles and knot spacing.
void agnJet(inout vec4 sum,vec3 p,vec3 ray,float time,float ds,float edge){
    float h=abs(p.y);
    float side=p.y>=0.?1.:-1.;
    float w=.047+.229*h;
    float phase=15.*h-2.2*time;
    vec2 q=p.xz/w;
    q-=.064*vec2(cos(phase),sin(phase))*(.06+.94*h*h);
    float r=length(q);
    if(r>1.38)return;
    float u=h-.264*time;
    vec2 blade=rotate2(.87*h-.23*time)*q;
    float fold=noise3(vec3(blade*4.1,u*6.2+side*7.));
    float threads=noise3(vec3(blade*15.+fold*.81,11.*u));
    float veil=exp(-3.5*r*r);
    float sheath=exp(-sq((r-.74-.18*(fold-.5))*8.));
    float taper=(1.-smoothstep(.63,.968,h+.047*(fold-.46)))*edge;
    float pulse=.72+.5*fold+.18*sin(phase+fold*3.);
    float density=(1.58*veil+.26*sheath+.12*exp(-1.6*r*r))*taper;
    float strands=.15+1.48*sq(threads)+.84*sq(fold);
    float toward=-side*ray.y;
    float boost=clamp(1.04+.84*toward,.26,1.81);
    float heat=sat(1.14-h-.25*r+.23*(fold-.5));
    vec3 color=mix(vec3(1.,.213,.038),vec3(1.,.77,.38),heat);
    color=mix(color,vec3(.98,.97,.91),smoothstep(.64,1.,heat));
    float power=(.64+2.4*exp(-4.1*h))*sq(boost)*pulse*strands;
    agnLayer(sum,color*power,ds*density/w);
}

// Wisps bent up out of the disk and a darker, puffed-up outer torus.
// Vertical density is integrated over the ray segment, including at grazing
// incidence where the analytic midplane can be completely out of sight.
void agnCorona(inout vec4 sum,vec3 p,vec3 ray,float time,float ds){
    float r=length(p.xz);
    if(r>.849)return;
    float h=abs(p.y);
    float thick=.017+.083*r;
    float z=h/thick;
    vec2 swirl=rotate2(4.7*log(.032+r)-time*.32)*p.xz;
    float filaments=noise3(vec3(swirl*10.,r*31.+p.y*15.));
    float billows=noise3(vec3(p.xz*6.+swirl*1.4,p.y*11.+filaments));
    float wing=smoothstep(.03,.29,r)*(1.-smoothstep(.50,.85,r));
    float clump=.22+1.7*billows*billows;
    float tau=.47*exp(-1.21*z*z)*wing*clump*ds/thick;
    // Streamers curve inward from the two arms. A finite width along
    // each ray segment resolves them even in the low sample profile.
    vec2 foot=rotate2(-.18*time)*p.xz/max(.001,r);
    float base=.315+.074*foot.y+.024*foot.x*foot.y;
    float drift=h-.31*sqrt(max(0.,base-r))-.012*filaments;
    float width=sqrt(.000061+.18*sq(ds*ray.y));
    float plume=exp(-sq(drift/width))*(.011/width)*smoothstep(.058,.108,r)*(1.-smoothstep(base-.024,base+.017,r));
    vec3 dust=mix(vec3(.21,.051,.016),vec3(.98,.64,.34),filaments);
    vec3 hot=dust*(.097+.55*sq(1.-r)+.40*sq(filaments))*(.36+billows);
    agnLayer(sum,hot,tau);
    sum.rgb+=(1.-sum.a)*ds*plume*sq(billows)*vec3(4.1,2.93,1.88);
}

vec4 quasar(vec3 ro,vec3 rd,float pixel,float time,int quality){
    float t0=-dot(ro,rd);
    vec3 closest=ro+t0*rd;
    float miss2=dot(closest,closest);
    if(miss2>=.98)return vec4(0.);
    float chord=sqrt(.98-miss2);
    float start=max(-chord,-t0);
    if(start>=chord)return vec4(0.);
    float footprint=max(.0001,pixel*max(.04,t0));
    // The blue streak lives in the plane normal to the optical axis, with
    // its initial horizontal orientation independent of the torus tilt.
    float transverse=length(closest);
    float vertical=rd.y*rd.y<.99?closest.y*inversesqrt(1.-rd.y*rd.y):closest.z;
    mat2 roll=rotate2(-.12217),incline=rotate2(-.445);
    closest.xy=roll*closest.xy;
    rd.xy=roll*rd.xy;
    closest.yz=incline*closest.yz;
    rd.yz=incline*rd.yz;
    float plane=abs(rd.y)>.00001?-closest.y/rd.y:chord+1.;
    float divide=clamp(plane,start,chord);
    vec4 sum=vec4(0.);
    float jitter=.13*(fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5);
    float resolution=1./(1.+.45*float(quality));
    int count=13+quality*7;
    for(int part=0;part<2;part++){
        float a=part==0?start:divide;
        float b=part==0?divide:chord;
        if(a<b){
            for(int i=0;i<count;i++){
                vec3 q=closest+a*rd;
                float radius=length(q.xz),h=abs(q.y);
                float empty=min(h-.163,radius-.32*h-.066);
                float stepSize=min(.029+.091*radius,.024+.19*h)*resolution;
                float ds=max(max(stepSize,.82*empty),(b-a)/float(count-i));
                ds=min(ds,b-a);
                vec3 p=q+rd*ds*(.5+jitter);
                float d=length(p);
                if(abs(p.y)<.17)agnCorona(sum,p,rd,time,ds);
                if(length(p.xz)<.066+.32*abs(p.y))
                    agnJet(sum,p,rd,time,ds,1.-smoothstep(.902,.989,d));
                // White, optically thick core rather than a dark silhouette.
                if(d<.16){
                    float core=exp(-sq(length(p-vec3(0.,.021,0.))*21.));
                    agnLayer(sum,vec3(9.,8.4,7.6),26.*core*ds);
                }
                a+=ds;
                if(a>=b-.00001||sum.a>.998)break;
            }
        }
        if(part==0&&plane>start&&plane<chord)
            agnPlane(sum,closest+rd*plane,rd,footprint,time);
        if(sum.a>.998)break;
    }
    if(t0>0.){
        float line=exp(-abs(vertical)/max(.0021,footprint*.74));
        float glow=exp(-sq(vertical/.027));
        float blur=1.-smoothstep(.46,.92,transverse);
        float lens=(.69*line+.054*glow)*blur*exp(-2.8*transverse);
        sum.rgb+=vec3(.118,.47,1.36)*lens;
        sum.rgb+=vec3(.43,.30,.188)*exp(-transverse*9.)*blur;
    }
    return sum;
}
