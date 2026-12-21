#pragma once
#include <cstdint>
struct Star {float x,y,z,lum;float r,g,b,size;};
struct Object {float pos[4], info[4], vel[4];};
struct alignas(16) UniformFrame {
    float eye[4], right[4], up[4], forward[4], screen[4];
    uint32_t counts[4], state[4];
    float params[4], focus[4];
    Object obj[32];
    float eventData[4],impact[4];
    float primary[32][4],bounce[32][4];
    float damage[4], scars[8][4], scarAge[8][4], rings[4], bound[8][4];
    float gas[4], wake[16][4];
    float surface[32][4], environment[4];
    float geo[4],geoView[4],meteo[4],rotors[8][4];
    float nebula[4], sky[4], skySun[4], poles[32][4];
    float storm[4],energy[4][4],transit[4],shifts[128][4],centres[64][4];
};
struct WaterGrid {
    float cells[96*96][4],extra[96*96][4];
};
// Samples are borrowed until the next World::step. Only uniform data reaches the UBO.
namespace city {struct Mesh;}
namespace atelier {struct Draw;}
struct Frame : UniformFrame {
    const WaterGrid* water=nullptr;
    const city::Mesh* cityMesh=nullptr;
    const atelier::Draw* portrait=nullptr;
};
static_assert(sizeof(UniformFrame)==144+32*48+32+32*32+320*16);
