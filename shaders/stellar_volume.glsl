// Luminous tracers of unresolved stellar populations. All positions are in
// the parent object's frame. No pixel coordinates or clocks seed the field.
uvec4 stellarCell(ivec3 cell,uint salt){
    uvec4 x=uvec4(uvec3(cell),salt)*1664525u+1013904223u;
    x.x+=x.y*x.w; x.y+=x.z*x.x; x.z+=x.x*x.y; x.w+=x.y*x.z;
    x^=x>>16;
    x.x+=x.y*x.w; x.y+=x.z*x.x; x.z+=x.x*x.y; x.w+=x.y*x.z;
    return x;
}

// Each layer has its own fixed metric grid. Intersect rays with the cells
// using a 3D DDA, evaluating knots and emission only near a candidate star.
// Fine level is a sphere around the observer with a soft distance cutoff.
vec3 volumeStars(vec3 ro,vec3 rd,float pixel,int kind,float seed,int quality,float opacity){
    float distance2=dot(ro,ro);
    if(distance2>81.||kind==32)return vec3(0.);
    float centre=-dot(ro,rd);
    vec3 closest=ro+rd*centre;
    float span2=1.-dot(closest,closest);
    if(span2<=0.)return vec3(0.);
    float halfLength=sqrt(span2);
    float start=max(0.,centre-halfLength),stop=centre+halfLength;
    if(stop<=start)return vec3(0.);
    bool disc=kind==19||kind==20;
    // Preserve angular size and distance in the observer's frame when
    // flattening the proposal distribution along a galaxy's rotation axis.
    vec3 stretch=vec3(1.,disc?3.6:1.,1.);
    if(disc&&abs(rd.y)>.00001){
        float middle=-ro.y/rd.y,reach=.324/abs(rd.y);
        start=max(start,middle-reach);
        stop=min(stop,middle+reach);
        if(stop<=start)return vec3(0.);
    }
    float weight=(1.-smoothstep(4.7,9.,sqrt(distance2)));
    vec3 result=vec3(0.);
    int layers=quality>0&&start<.246?2:1;
    for(int octave=0;octave<layers;octave++){
        bool fine=octave==1;
        float scale=fine?68.:17.;
        float endT=fine?min(stop,.246):stop;
        vec3 metric=scale*stretch;
        vec3 origin=ro*metric+vec3(5.41,9.28,-8.76);
        vec3 velocity=rd*metric;
        vec3 cell=floor(origin+velocity*start);
        vec3 stepDir=sign(velocity);
        vec3 advance=1./max(abs(velocity),vec3(.000001));
        vec3 boundary=(.5+stepDir*(cell+.5-origin))*advance;
        boundary=mix(boundary,vec3(1.e12),equal(velocity,vec3(0.)));
        uint salt=uint(kind)*204131u+uint(abs(seed)*23.)+uint(octave)*7253u;
        float t=start;
        // Normally 8..42 steps. Bound work on long glancing traversals.
        for(int i=0;i<78&&t<endT;++i){
            uvec4 bits=stellarCell(ivec3(cell),salt);
            vec4 h=vec4(bits>>8)*(1./16777216.);
            vec3 relative=(cell+.09+.82*h.xyz-origin)/metric;
            float along=dot(relative,rd);
            vec3 miss=relative-rd*along;
            float impact=dot(miss,miss);
            float rank=h.w*h.w;
            // Limit apparent size during a fly-through. A tracer is
            // unresolved even as the observer enters the same grid cell.
            float intrinsic=min((.0043+.0098*rank*rank)/scale,.0055*max(0.,along));
            float sigma=max(intrinsic,.54*pixel*along);
            float width2=sigma*sigma;
            if(along>0.&&impact<13.*width2){
                vec3 p=ro+relative;
                float radius=length(p);
                float shape=1.-smoothstep(.65,.97,radius);
                if(fine)shape*=1.-smoothstep(.094,.24,along);
                float clouds=noise3(p*8.73+float(kind)*1.32);
                float knots=smoothstep(.45,.85,clouds+.31*(noise3(p*21.36)-.5));
                float cluster=.23+2.52*knots*knots;
                float warm=float(bits.x&255u)/255.;
                if(disc){
                    float r=length(p.xz);
                    float wind=kind==19?-4.18*log(max(.02,r*1.975)):-5.*log(.14+r);
                    vec2 lane=rotate2(wind)*p.xz;
                    float arm=kind==19?min(abs(lane.x),abs(lane.y)):abs(lane.y);
                    float dust=exp(-sq(arm*7.2)-abs(p.y)*15.);
                    float bulge=exp(-radius*9.3);
                    cluster*=.036+2.7*dust+5.2*bulge;
                    warm=mix(warm,.96,.81*bulge);
                }else if(kind==22)cluster*=.08+6.*exp(-radius*6.);
                else if(kind==43||kind<35&&kind!=21)cluster*=.32;
                vec3 spectral=mix(vec3(.43,.64,1.),vec3(1.,.94,.85),smoothstep(.21,.62,warm));
                spectral=mix(spectral,vec3(1.,.52,.25),smoothstep(.72,1.,warm));
                // Approximate the extinction in front of this star from
                // the fraction of the gas column between it and the eye.
                float fraction=sat((along-start)/max(.00001,stop-start));
                float transmission=exp(log(max(.002,1.-sat(opacity)))*fraction);
                float z=impact/max(1.e-34,width2);
                float psf=exp(-z)+.042*exp(-.31*z);
                float flux=.028+.44*rank*rank+3.51*sq(sq(rank*rank));
                float coverage=intrinsic/sigma;
                float gain=coverage*(.28+.72*coverage);
                result+=spectral*(shape*cluster*psf*flux*transmission*gain);
            }
            t=min(boundary.x,min(boundary.y,boundary.z));
            vec3 crossed=step(boundary,vec3(t));
            cell+=stepDir*crossed;
            boundary+=advance*crossed;
        }
    }
    return result*weight;
}
