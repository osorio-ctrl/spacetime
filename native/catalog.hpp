#pragma once
#include "math3.hpp"
#include "frame.hpp"
#include <functional>
#include <string>
#include <vector>

// p, radius and velocity in AU and AU/day (solar) or pc and pc/day (atlas).
// Masses are kg; a zero denotes unavailable information. Origin describes p.
enum class Provenance { Ephemeris, Catalog, Estimated, Procedural };
struct BodyData {
    Vec3 p;
    double radius, mass;
    int type;
    std::string name;
    Vec3 velocity{};
    Provenance origin = Provenance::Catalog;
    double kelvin = 0;
    std::string host{};
    uint32_t hostIndex=0;
};

class Catalog {
public:
    using Reader = std::function<std::vector<uint8_t>(const char*)>;
    void load(Reader readAsset);
    // Days since 2026-01-01 00 TDB. Inclusive domain [-9497, 9131].
    std::vector<BodyData> solar(double days) const;
    std::vector<BodyData> exoplanets(double days) const;
    std::vector<BodyData> atlas;
    std::vector<Star> stars;
    // DR3 source_id or DR18 specObjID. First gaiaCount points belong to Gaia.
    std::vector<uint64_t> ids;
    struct Photometry { float parallax, g, bpRp, pmRA, pmDec, rv; };
    std::vector<Photometry> gaia;
    size_t gaiaCount = 0;
    // Closest point to ray in angle inside a cone (radians); -1 if absent.
    int pickStar(Vec3 eyePc, Vec3 direction, double angle, bool cosmic = false) const;
private:
    struct Segment {
        double start, step;
        uint32_t count, coeffs;
        std::vector<double> data;
        std::pair<Vec3, Vec3> sample(double days) const;
    };
    std::vector<Segment> segments;
    std::vector<BodyData> system;
    struct Orbit {
        BodyData body;
        uint32_t host;
        double axis, period, e, phase, rate;
        Vec3 pericenter, transverse;
    };
    std::vector<Orbit> orbits;
    struct Cell { Vec3 center; double radius; int begin,end,next; };
    std::vector<Cell> tree;
    std::vector<int> indices;
    void subdivide(int begin, int end, int depth);
    int cosmicNode = 0;
};
