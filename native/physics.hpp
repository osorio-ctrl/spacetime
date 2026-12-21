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

struct Impact {
    Vec3 normal{};
    double time=-1, energy=0, localHeat=0, craterSize=0;
};

// Event-driven sandbox. The compact set of renderable bodies fits Frame::obj.
class Sandbox {
public:
    explicit Sandbox(int scene = 0) { reset(scene); }
    void reset(int scene);
    void advance(double dt);
    // Call after reset and before stepping. Retained across automatic cycles.
    void setImpactSpeed(double factor);
    // Instantaneous two-body binding and Hill test. Index into bodies, not Body.id.
    bool candidateMoon(size_t index) const;
    double eventTime = -1, eventEnergy = 0, eventCost = 0;
    Vec3 eventNormal{};
    // Pre-contact states relative to the recoiling primary, for visual debris.
    Vec3 impactOffset{}, impactVelocity{}, targetOffset{};
    double impactorRadius=0, impactorMass=0, targetRadius=0;
    std::array<Impact,8> fallback{}; // most recent returning massive fragments
    // Local intensity is the peak at eventTime. Global heat decays during integration.
    double localHeat=0, globalHeat=0, craterSize=0;
    std::array<Impact,8> history{};  // Previous impacts, newest first. Excludes current event.
    int historyCount=0;
    std::vector<Body> bodies;
    double time = 0, disruption = 0;
    int mode = 0;
    bool continueAfterImpact = false;

private:
    Solver gravity;
    double speedFactor = 1;
    double heatReservoir=0;
    void seedMeteors();
    void registerImpact(const Body& target, const Body& projectile, const Body& merged);
    void cool(double dt);
    void resolveContacts();
    void stellarEjecta(const Body& parent);
    void planetaryEjecta(const Body& parent);
};
} // namespace physics
