#pragma once
#include <cstdint>
struct Star {float x,y,z,lum;float r,g,b,size;};
struct Object {float pos[4], info[4], vel[4];};
struct alignas(16) Frame {
    float eye[4], right[4], up[4], forward[4], screen[4];
    uint32_t counts[4], state[4];
    float params[4], focus[4];
    Object obj[32];
    float eventData[4],impact[4];
    float primary[32][4],bounce[32][4];
    float damage[4], scars[8][4], scarAge[8][4], rings[4], bound[8][4];
    float gas[4], wake[16][4];
    float surface[32][4], environment[4];
};
static_assert(sizeof(Frame)==144+32*48+32+32*32+76*16);
