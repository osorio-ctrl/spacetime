const float TAU=6.28318530718;
float sat(float a){return clamp(a,0.,1.);}
float sq(float x){return x*x;}
mat2 rotate2(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}

// Local value noise. No textures are required for the gas or plasma.
float hash(float p){
    p=fract(p*.1031); p*=p+33.33;
    return fract(p*(p+p));
}
float noise3(vec3 p){
    vec3 i=floor(p),t=fract(p);
    t=t*t*(3.-2.*t);
    float n=i.x+i.y*157.+i.z*389.;
    return mix(mix(mix(hash(n),hash(n+1.),t.x),mix(hash(n+157.),hash(n+158.),t.x),t.y),
               mix(mix(hash(n+389.),hash(n+390.),t.x),mix(hash(n+546.),hash(n+547.),t.x),t.y),t.z);
}
float fbm(vec3 p){
    return noise3(p)*.56+noise3(p*2.11+15.)*.27+noise3(p.yzx*4.23)*.13+noise3(p*8.43)*.04;
}
