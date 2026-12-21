// Synthetic unresolved field behind the giant clouds. Three overlapping
// tangent charts avoid longitude seams and polar stretching. Each cell
// has one jittered source with an integrated, pixel-limited optical core.
vec3 dustStars(vec2 xy,float freq,float pixel,float salt){
    vec2 p=xy*freq;
    vec2 cell=floor(p);
    vec3 q=fract(vec3(cell.xyx+salt)*vec3(.1031,.1030,.0973));
    q+=dot(q,q.yzx+33.33);
    vec3 h=fract((q.xxy+q.yzz)*q.zyx);
    vec2 offset=fract(p)-.5-.68*(h.xy-.5);
    float bright=h.z*h.z;
    bright*=bright;
    float r2=dot(offset,offset);
    float sigma=max(.00128*freq*(.38+bright*.64),.52*freq*pixel);
    float energy=min(1.,sq(.00142*freq/sigma));
    float core=exp(-r2/sq(sigma))*energy;
    float peak=bright*bright;
    float power=(freq<50.?3.9:1.)*core*(.009+.125*bright+1.16*sq(sq(peak)));
    if(h.z>.965 && freq<50.){
        float spike=min(abs(offset.x),abs(offset.y));
        power+=sq(peak)*(.087*exp(-r2*56.)+.26*exp(-r2*21.-sq(spike/.016)));
    }
    vec3 spectral=mix(vec3(.39,.57,1.),vec3(1.,.69,.39),h.x);
    return (spectral+.42*peak)*power*(1.-smoothstep(.135,.27,r2));
}
vec3 stellarBackdrop(vec3 ray,float pixel,int kind,float seed){
    vec3 d=abs(ray);
    float salt=float(kind)+seed*.47;
    vec3 density=d*d;
    vec3 faint=density.z*dustStars(ray.xy,136.,pixel,salt)
             +density.x*dustStars(ray.yz,127.,pixel,salt+7.)
             +density.y*dustStars(ray.zx,142.,pixel,salt+19.);
    vec3 luminous=density.z*dustStars(ray.xy,32.,pixel,salt+5.)
                 +density.x*dustStars(ray.yz,38.,pixel,salt+8.)
                 +density.y*dustStars(ray.zx,35.,pixel,salt+6.);
    float dust=fbm(ray*8.+salt);
    vec3 mist=kind==37?vec3(.047,.028,.020):vec3(.005,.009,.030);
    vec3 field=mist*(.32+sq(dust)*3.)+faint*(.24+dust*.51)+luminous;
    if(kind==37){
        field+=vec3(1.,.83,.66)*dustStars(ray.xy,214.,pixel,salt)*(.28+.89*dust);
    }
    return field*(kind==35?1.26:kind==37?1.:kind==43?.115:kind>=36?.53:.095);
}
