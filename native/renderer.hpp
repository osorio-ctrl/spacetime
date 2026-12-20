#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct ANativeWindow;
struct Frame;
struct Star;

class Renderer {
public:
    using Reader = std::function<std::vector<uint8_t>(const char*)>;
    // On Android the caller keeps window alive. Desktop test targets are offscreen.
    Renderer(ANativeWindow* window, Reader readAsset, uint32_t width=0, uint32_t height=0);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    uint32_t width() const;
    uint32_t height() const;
    const std::string& deviceName() const;
    void setStars(const std::vector<Star>& stars);
    uint64_t allocatedBytes() const;
    // False means the surface is out of date; construct a fresh renderer.
    bool draw(const Frame& frame, float scale=1.f);
#ifndef __ANDROID__
    std::vector<uint8_t> readback();
    std::vector<float> readParticles(uint32_t count);
#endif
private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
