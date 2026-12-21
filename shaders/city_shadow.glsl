// Project along the light used to rasterize city_shadows.hpp. Heights use
// two 8-bit channels to keep filtered RGBA8 support on mobile.
layout(binding=14) uniform sampler2D shadowHeight;
const vec3 bakedCitySun=vec3(-.53,.73,.43);
float cityShadow(vec3 world,vec3 normal){
    // Do not reproject static occluders using a moving sun. Fade them out
    // when the azimuth or altitude no longer matches the capture direction.
    float alignment=dot(normalize(bakedCitySun),f.skySun.xyz);
    float weight=smoothstep(.882,.994,alignment);
    if(weight<=0.)return 1.;
    vec2 coord=world.xz-world.y*bakedCitySun.xz/bakedCitySun.y;
    if(max(abs(coord.x),abs(coord.y))>=509.)return 1.;
    vec2 st=coord*2.+1023.5;
    ivec2 i=ivec2(floor(st));
    vec2 w=fract(st);
    float shadow=0.;
    for(int y=0;y<2;y++)for(int x=0;x<2;x++){
        float h=dot(texelFetch(shadowHeight,i+ivec2(x,y),0).rg,vec2(1020.,255./64.))-128.;
        float contact=smoothstep(.08,.45,h-world.y);
        shadow+=contact*(x==0?1.-w.x:w.x)*(y==0?1.-w.y:w.y);
    }
    return 1.-weight*shadow;
}
