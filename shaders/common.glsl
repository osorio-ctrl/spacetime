// Vulkan: origin top left; Y up in world. All lengths in scene units.
struct Object {
    vec4 pos; // camera-relative xyz, radius
    vec4 info; // type, mass (solar or sandbox units), visual spin angle radians, spare
    vec4 vel; // world velocity xyz, spare
};
layout(std140,set=0,binding=0) uniform Frame {
    vec4 eye; // absolute scene camera xyz, tan(vertical fov/2)
    vec4 right; // xyz unit axes
    vec4 up;
    vec4 forward;
    vec4 screen; // render width,height, sim time seconds (days for solar), sim dt
    uvec4 counts; // particles, stars, grid enabled, visible object count
    uvec4 state; // mode 0 TDE 1 Solar 2 atlas 3..21 physics, reset particles flag, frame index, quality 0..2
    vec4 params; // disruption [0,1], grid scale, exposure, real elapsed time
    vec4 focus; // camera-relative target xyz, orbit distance
    Object obj[32];
    vec4 eventData; // age in simulation seconds (-1 until event), energy, target, night gain
    vec4 impact;    // impact normal at contact in world coordinates, original radius
    vec4 primary[32]; // unit vector to primary, irradiance relative to reference flux
    vec4 bounce[32]; // direction and diffuse reflected flux of strongest neighbor
    vec4 damage; // latest local heat, mean heat, crater radius, older impact count
    vec4 scars[8], scarAge[8]; // unit normal + radius, age + local heat
    vec4 rings; // planet slot, seconds, dt seconds, proximity
    vec4 bound[8]; // flags for instantaneous bound-orbit candidates
    vec4 gas; // projectile heat, current deposition glow, mass fraction, sample count
    vec4 wake[16]; // newest first, planet-relative position and current thermal energy
    vec4 surface[32]; // stable landscape seed, temperature in K
    vec4 environment; // weather days, climate enabled, guided event, guided sky scale
    vec4 geo, geoView, meteo;
    vec4 rotors[8]; // inverse spherical plate transformations
    vec4 nebula; // slot + 1, volume LOD, near-field background dimming, reserved
    vec4 sky; // local sky profile, atmosphere class, seed and local seconds
    vec4 skySun; // solar direction in horizon basis and relative irradiance
    vec4 poles[32]; // north pole and signed sidereal days
    vec4 storm,energy[4],transit;
    vec4 shifts[128],centres[64]; // dynamic instances, xyz metres and rotation in radians
} f;
mat3 bodyFrame(uint id){
    vec3 north=f.poles[id].xyz;
    if(dot(north,north)<.5)return mat3(1.);
    north=normalize(north);
    vec3 east=normalize(cross(north,vec3(0.,0.,1.)));
    return mat3(east,north,cross(east,north));
}
// Complementary samples on opposite sides of the pixel centre. The ray
// marcher and the rasterized mesh must use the same displaced pixel grid.
vec2 jitter() {
    if (f.state.w==0u) return vec2(0.);
    return ((f.state.z&1u)==0u ? .22 : -.22)*vec2(1.,-.75)/f.screen.xy;
}
vec3 centreRay(vec2 uv) {
    vec2 p=(uv*2.-1.)*vec2(f.screen.x/f.screen.y,-1.);
    return normalize(f.forward.xyz+(p.x*f.right.xyz+p.y*f.up.xyz)*f.eye.w);
}
vec3 viewRay(vec2 uv) { return centreRay(uv+jitter()); }
vec4 projectPoint(vec3 relative) {
    float d=dot(relative,f.forward.xyz);
    return vec4(dot(relative,f.right.xyz)*f.screen.y/f.screen.x/f.eye.w,
        -dot(relative,f.up.xyz)/f.eye.w,d*.5,d)-vec4(2.*d*jitter(),0.,0.);
}
