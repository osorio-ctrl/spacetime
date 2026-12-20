// All physical TDE positions/velocities are relative to the moving hole.
// Other modes reuse the same storage for visual tracers.
struct Particle {
    vec4 xT; // xyz position, w normalized temperature
    vec4 vL; // xyz velocity, w life (zero means inactive)
};
layout(std430,set=0,binding=1) PARTICLE_ACCESS buffer Particles { Particle p[]; };

uint mixBits(uint x) {
    x ^= x >> 16; x *= 0x7feb352du;
    x ^= x >> 15; x *= 0x846ca68bu;
    return x ^ (x >> 16);
}
float uniformSample(uint x) {
    return float(mixBits(x) >> 8) * (1.0/16777216.0);
}
// Interleave donor gas and disk so changing the active count need not reassign roles.
bool donor(uint id) { return (id & 1u) == 0u; }
