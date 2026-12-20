#pragma once
#include "math3.hpp"
#include <array>
#include <cstddef>
#include <vector>

namespace physics {
// Dimensionless, G = 1. These bodies never enter the observational catalog.
struct Body {
    Vec3 p{}, v{};
    double mass = 1, radius = 0;
    int type = 2;  // 0 hole, 1 star, 2 planet/clump, 3 compact remnant
    int id = 0;    // stable across vector erases, remnant inherits dominant body id
    Vec3 spin{};   // unresolved angular momentum acquired in mergers
};

// Softened Newtonian gravity. Positive finite masses and positive softening.
class Solver {
public:
    double softening = 0.15, theta = 0.45, eta = 0.055, maxStep = 1.0 / 120;
    size_t directLimit = 24;

    // Evaluates the field and returns a recommended limit on the time step.
    double field(const std::vector<Body>& b, std::vector<Vec3>& a);
    // One adaptive velocity Verlet step, returns the actual seconds consumed.
    double step(std::vector<Body>& b, double requested);
    double energy(const std::vector<Body>& b) const;

private:
    struct Node {
        Vec3 center{}, com{}, velocity{};
        double half = 0, mass = 0;
        std::array<int, 8> children{};
        size_t first = 0, end = 0;
        bool leaf = true;
    };
    std::vector<Node> tree;
    std::vector<size_t> order, scratch;
    std::vector<Vec3> acceleration;
    int build(const std::vector<Body>& b, size_t first, size_t end,
              Vec3 center, double half, int depth);
    void walk(int node, size_t i, const std::vector<Body>& b, Vec3& a,
              double& fastest) const;
};

// Event-driven sandbox. The compact set of renderable bodies fits Frame::obj.
class Sandbox {
public:
    explicit Sandbox(int scene = 0) { reset(scene); }
    void reset(int scene);
    void advance(double dt);
    std::vector<Body> bodies;
    double time = 0, disruption = 0;
    int mode = 0;

private:
    Solver gravity;
    bool exploded = false;
    void resolveContacts();
    void ejecta(const Body& parent, bool stellar);
};
} // namespace physics
