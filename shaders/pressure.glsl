// Cloud-in-cell transfer. Integer atomics avoid requiring VK_EXT_shader_atomic_float.
// Bound each velocity component to 16. With <= 524288 active donor samples,
// each momentum accumulator fits in a signed 32-bit integer even at one node.
layout(std430,set=0,binding=2) GRID_ACCESS buffer PressureGrid { ivec4 cells[]; };
const float cellWidth = 0.153;
const float fixedScale = 128.;
vec3 donorCentre() { return f.obj[1].pos.xyz - f.obj[0].pos.xyz; }
vec3 cellCoord(vec3 x) { return (x - donorCentre()) / cellWidth + 15.5; }
bool outsideGrid(vec3 g) {
    return any(lessThan(g,vec3(0.))) || any(greaterThanEqual(g,vec3(31.)));
}
int gridIndex(ivec3 c) { return c.x + 32*(c.y + 32*c.z); }
ivec3 corner(int i) { return ivec3(i,i>>1,i>>2) & ivec3(1); }
