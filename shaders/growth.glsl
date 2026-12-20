// Scattering from the finite feeding disk. The reservoir drains on the CPU.
// Gas below the jet is self-absorbed and occluded by the seed.
vec3 feedingDisk(vec3 base,vec3 ray,float nearest){
    vec3 origin=-f.obj[0].pos.xyz;
    float t=-dot(ray,origin);
    float chord=26.-dot(origin+t*ray,origin+t*ray);
    if(chord<=0.)return base;
    float start=max(0.,t-sqrt(chord)),end=min(nearest,t+sqrt(chord));
    if(abs(ray.y)>.001){
        float mid=-origin.y/ray.y,h=.66/abs(ray.y);
        start=max(start,mid-h);end=min(end,mid+h);
    }
    if(end<=start)return base;
    int count=7+4*int(f.state.w);
    float stepSize=(end-start)/float(count);
    float u=hash(dot(gl_FragCoord.xy,vec2(13.231,59.67)));
    float trans=1.;
    vec3 glow=vec3(0.);
    for(int j=0;j<count;j++){
        vec3 p=origin+ray*(start+(u+float(j))*stepSize);
        float r=length(p.xz), edge=f.obj[0].pos.w;
        float dy=p.y/(.055+.055*r);
        if(abs(dy)>2.8||r<edge)continue;
        vec2 spiral=rotate2(-2.23*log(r)+f.screen.z*2.8*pow(r,-1.5))*p.xz/r;
        float knots=fbm(vec3(spiral*5.,r*5.)+p.y);
        float filaments=.27+1.3*sq(sq(spiral.y));
        float density=exp(-dy*dy)*filaments*sq(knots+.07)*(1.-smoothstep(3.5,5.,r));
        float opacity=1.-exp(-stepSize*5.*density*f.damage.z);
        vec3 tint=mix(vec3(.17,.23,.31),vec3(1.8,.72,.29),exp(-max(0.,r-edge)*.84));
        if(f.state.x==20u)tint*=1.5+f.damage.y;
        glow+=trans*opacity*tint;trans*=1.-opacity;
    }
    return glow+base*trans;
}
