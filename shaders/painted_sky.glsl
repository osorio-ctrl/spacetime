// One painted cloud field for both rays and their reflections. The lower
// deck is foreshortened, the taller cumulus lobes use spherical directions.
float wash(vec2 q){
    vec2 a=floor(q),t=fract(q);
    t=t*t*(3.-2.*t);
    float k=a.x+317.*a.y;
    return mix(mix(hash(k),hash(k+1.),t.x),mix(hash(k+317.),hash(k+318.),t.x),t.y);
}
float curls(vec2 p){
    mat2 brush=mat2(1.73,1.27,-1.27,1.73);
    float n=wash(p)*.51;
    p=brush*p+7.;n+=.27*wash(p);
    p=brush*p;n+=.13*wash(p);
    p=brush*p;n+=.066*wash(p);
    return n+.024*wash(brush*p);
}
vec3 paintedSky(vec3 origin,vec3 rd,vec3 sun){
    float y=max(rd.y,.001);
    float day=smoothstep(.014,.39,sun.y);
    float dusk=smoothstep(-.24,.03,sun.y);
    float light=sat(dot(rd,sun));
    float peach=pow(light,4.);
    vec3 noon=mix(vec3(.32,.872,1.13),vec3(.008,.143,.788),smoothstep(.0,.56,y));
    vec3 evening=mix(vec3(1.25,.379,.213),vec3(.067,.112,.42),smoothstep(.0,.54,y));
    evening+=peach*exp(-7.*y)*vec3(2.46,1.08,.22);
    vec3 sky=mix(evening,noon,day);
    vec2 wind=vec2(.019,.006)*f.sky.w;
    vec2 offset=origin.xz*.001-wind;
    float loft=max(.23,1.32-origin.y*.001);
    vec2 p=rd.xz*(loft/(.097+y))+offset;
    float high=curls(p*vec2(1.41,2.6)+vec2(31.,9.));
    float mass=curls(p*1.23+vec2(.87,5.16)+.24*high);
    float detail=curls(p*5.6+mass);
    float ink=mass+.16*(high-.5)+.134*(detail-.5);
    float opacity=smoothstep(.485,.537,ink)*smoothstep(.007,.139,y);
    float ridge=wash(2.76*p+mass)+.28*high;
    float sunlit=1.-smoothstep(.49,.71,ink-.080*ridge+.079*(detail-.5));
    float edge=1.-smoothstep(.479,.53,ink);
    vec3 indigo=mix(vec3(.212,.119,.319),vec3(.198,.311,.649),day);
    vec3 tops=mix(vec3(1.81,.49,.285),vec3(1.68,1.73,1.97),day);
    vec3 cloud=mix(indigo,tops,sunlit*(.52+.41*ridge)+.19*detail);
    cloud+=edge*vec3(1.62,1.15,.84)*(.24+peach);
    sky=mix(sky,mix(tops,indigo,.38),smoothstep(.58,.74,high)*.48);
    sky=mix(sky,cloud,opacity);
    sky+=vec3(1.,.64,.34)*(1.-day*.65)*(.69*pow(light,28.)+3.*pow(light,513.)+
                           9.*smoothstep(.99976,.99995,light))*(1.-.74*opacity);
    return mix(vec3(.009,.015,.037),sky,dusk);
}
