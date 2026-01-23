#pragma once

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "Scene.hpp"

class Renderer {
public:
    Renderer(const Scene& scene, int width, int height, int tileSize);

    void start();
    void stop();
    void join();

    bool isDone() const;
    float progress() const;

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    const std::atomic<uint32_t>* getPixels() const { return pixels.get(); }
    size_t getPixelCount() const { return pixelCount; }

private:
    const Scene& scene;
    int width{0};
    int height{0};
    int tileSize{16};

    std::unique_ptr<std::atomic<uint32_t>[]> pixels;
    size_t pixelCount{0};
    std::vector<std::thread> workers;
    std::atomic<bool> stopFlag{false};
    std::atomic<int> nextTile{0};
    std::atomic<int> tilesDone{0};
    int tilesX{0};
    int tilesY{0};
    int totalTiles{0};

    void worker();
    Color traceRay(const Ray& ray, int depth) const;
    HitInfo traceClosest(const Ray& ray) const;
    bool isOccluded(const Ray& ray, float maxT) const;
    Color shade(const HitInfo& hit, const Ray& ray, int depth) const;
};
