#include "Renderer.hpp"

#include <algorithm>
#include <limits>
#include <memory>

#include "Color.hpp"
#include "Math.hpp"

Renderer::Renderer(const Scene& sceneRef, int w, int h, int ts)
    : scene(sceneRef), width(w), height(h), tileSize(ts) {
    pixelCount = static_cast<size_t>(width) * static_cast<size_t>(height);
    pixels = std::make_unique<std::atomic<uint32_t>[]>(pixelCount);
    for (size_t i = 0; i < pixelCount; ++i) {
        pixels[i].store(0xFF000000u, std::memory_order_relaxed);
    }

    tilesX = (width + tileSize - 1) / tileSize;
    tilesY = (height + tileSize - 1) / tileSize;
    totalTiles = tilesX * tilesY;
}

void Renderer::start() {
    stopFlag.store(false, std::memory_order_relaxed);
    nextTile.store(0, std::memory_order_relaxed);
    tilesDone.store(0, std::memory_order_relaxed);

    unsigned int count = std::max(1u, std::thread::hardware_concurrency());
    workers.clear();
    workers.reserve(count);
    for (unsigned int i = 0; i < count; ++i) {
        workers.emplace_back(&Renderer::worker, this);
    }
}

void Renderer::stop() {
    stopFlag.store(true, std::memory_order_relaxed);
}

void Renderer::join() {
    for (auto& t : workers) {
        if (t.joinable()) {
            t.join();
        }
    }
}

bool Renderer::isDone() const {
    return tilesDone.load(std::memory_order_relaxed) >= totalTiles;
}

float Renderer::progress() const {
    return static_cast<float>(tilesDone.load(std::memory_order_relaxed)) / static_cast<float>(totalTiles);
}

void Renderer::worker() {
    while (!stopFlag.load(std::memory_order_relaxed)) {
        int tileIndex = nextTile.fetch_add(1, std::memory_order_relaxed);
        if (tileIndex >= totalTiles) {
            return;
        }

        int tileX = tileIndex % tilesX;
        int tileY = tileIndex / tilesX;

        int startX = tileX * tileSize;
        int startY = tileY * tileSize;
        int endX = std::min(startX + tileSize, width);
        int endY = std::min(startY + tileSize, height);

        for (int y = startY; y < endY; ++y) {
            for (int x = startX; x < endX; ++x) {
                float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(width);
                float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(height);
                Ray ray = scene.camera.getRay(u, v);
                Color color = traceRay(ray, scene.maxDepth);
                size_t idx = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
                pixels[idx].store(color.toRGBA(), std::memory_order_relaxed);
            }
        }

        tilesDone.fetch_add(1, std::memory_order_relaxed);
    }
}

Color Renderer::traceRay(const Ray& ray, int depth) const {
    HitInfo hit = traceClosest(ray);
    if (!hit.hit) {
        return {0.0f, 0.0f, 0.0f};
    }
    return shade(hit, ray, depth);
}

HitInfo Renderer::traceClosest(const Ray& ray) const {
    HitInfo closest;
    closest.t = std::numeric_limits<float>::max();
    for (const auto& primitive : scene.primitives) {
        HitInfo hit = primitive->intersect(ray);
        if (hit.hit && hit.t < closest.t) {
            closest = hit;
        }
    }
    if (closest.t == std::numeric_limits<float>::max()) {
        closest.hit = false;
    }
    return closest;
}

bool Renderer::isOccluded(const Ray& ray, float maxT) const {
    for (const auto& primitive : scene.primitives) {
        HitInfo hit = primitive->intersect(ray);
        if (hit.hit && hit.t > 1e-4f && hit.t < maxT) {
            return true;
        }
    }
    return false;
}

Color Renderer::shade(const HitInfo& hit, const Ray& ray, int depth) const {
    Vec3 base = hit.color.toVec3();
    Vec3 ambient = base * scene.ambient;

    float diffSum = 0.0f;
    for (const auto& light : scene.lights) {
        Vec3 ldir;
        float maxT = std::numeric_limits<float>::max();
        if (light.type == LightType::Point) {
            Vec3 toLight = light.position - hit.position;
            maxT = toLight.length();
            ldir = toLight / maxT;
        } else {
            ldir = (-light.direction).normalized();
        }

        Ray shadowRay{hit.position + hit.normal * 1e-3f, ldir};
        if (isOccluded(shadowRay, maxT - 1e-3f)) {
            continue;
        }

        float diff = std::max(0.0f, Vec3::dot(hit.normal, ldir));
        diffSum += diff;
    }
    Vec3 diffuse = base * (scene.diffuse * diffSum);
    Vec3 shaded = ambient + diffuse;

    Color baseColor = Color::fromVec3(shaded);

    if (hit.material.type == MaterialType::Metal && depth > 0 && hit.material.reflection > 0.0f) {
        Vec3 reflDir = reflect(ray.direction.normalized(), hit.normal).normalized();
        Ray reflRay{hit.position + hit.normal * 1e-3f, reflDir};
        Color refl = traceRay(reflRay, depth - 1);
        float r = clamp(hit.material.reflection, 0.0f, 1.0f);
        Vec3 mixed = (1.0f - r) * baseColor.toVec3() + r * refl.toVec3();
        return Color::fromVec3(mixed);
    }

    return baseColor;
}
