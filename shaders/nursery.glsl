// Young disk in sandbox units. The optical clock is illustrative; the seeds
// themselves move and merge under the local N-body solver.
float ignition(){
    return smoothstep(4.30,4.97,f.screen.z);
}
float flashStrength(){
    return exp(-sq((f.screen.z-4.94)*2.4));
}
vec3 youngDisk(vec3 sky,vec3 ray){
    vec3 eye=-f.obj[0].pos.xyz;
    float age=f.screen.z;
    float young=1.-smoothstep(4.7,8.1,age);
    float front=4.45*max(0.,age-4.45);
    // Extend the scattered background beyond the finite integration sphere.
    // Computing it before the early returns prevents a hard rim in the sky.
    vec3 backlight=vec3(.095,.11,.14)*exp(-sq((ray.y+.18)*3.6)-sq((ray.x+.24)*3.7));
    sky+=backlight*(.66+.2*young);
    float along=-dot(eye,ray);
    float chord=225.-dot(eye+ray*along,eye+ray*along);
    if(chord<=0.)return sky;
    float nearT=max(0.,along-sqrt(chord)),farT=along+sqrt(chord);
    if(abs(ray.y)>.0001){
        float mid=-eye.y/ray.y, halfDepth=2.9/abs(ray.y);
        nearT=max(nearT,mid-halfDepth);
        farT=min(farT,mid+halfDepth);
    }
    if(farT<=nearT)return sky;
    int steps=f.state.w==0u?5:(f.state.w==1u?8:12);
    float ds=(farT-nearT)/float(steps);
    float column=0.,shine=0.;
    // Soft blue backlight comes from one side of the cloud.
    float side=1.-smoothstep(-.38,.27,ray.x);
    for(int j=0;j<steps;j++){
        vec3 p=eye+ray*(nearT+ds*(float(j)+.5));
        float r=length(p.xz);
        float width=.44+.04*r;
        float h=p.y/width;
        float density=exp(-h*h*1.3)*(1.-smoothstep(11.,15.,r));
        // Differential phase advection, sampled in Cartesian coordinates
        // to keep the seam continuous at all viewing angles.
        vec2 q=rotate2(age*4.*pow(2.+r*r,-.75))*p.xz;
        float cloud=noise3(vec3(.84*q,p.y*.7));
        float ridge=sin(r*4.3+1.4*cloud-age*2.1);
        float wave=sin((r-front)*4.3)*exp(-sq((r-front)*.29))*ignition();
        float lane=1.+young*(.33*ridge+.74*wave);
        float light=.33+.67*side;
        float opacity=density*max(.03,lane)*(.53+.72*cloud)*ds;
        column+=opacity*(.23+light*.77)*(.26+.74*smoothstep(1.,5.,r));
        shine+=opacity*exp(-.67*r);
    }
    vec3 dust=vec3(.068,.083,.116)*(.23+.44*young)*column;
    dust+=vec3(.082,.058,.041)*shine*(.39+ignition());
    return sky*exp(-column*.44)+dust;
}
