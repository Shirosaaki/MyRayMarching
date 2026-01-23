#include "Renderer.hpp"

#include <algorithm>
#include <cmath>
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

    std::vector<const Primitive*> bounded;
    for (const auto& prim : scene.primitives) {
        if (prim->isBounded()) {
            bounded.push_back(prim.get());
        } else {
            unbounded.push_back(prim.get());
        }
    }
    bvh.build(bounded);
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
                bool preview = previewMode.load(std::memory_order_relaxed);
                int ss = preview ? 1 : std::max(1, scene.supersample);
                Color color{0.0f, 0.0f, 0.0f};
                auto sampleAt = [&](float du, float dv) {
                    float u = (static_cast<float>(x) + du) / static_cast<float>(width);
                    float v = (static_cast<float>(y) + dv) / static_cast<float>(height);
                    Ray ray = scene.camera.getRay(u, v);
                    int depth = preview ? 0 : scene.maxDepth;
                    return traceRay(ray, depth);
                };

                if (preview || !scene.adaptiveSampling || ss == 1) {
                    for (int sy = 0; sy < ss; ++sy) {
                        for (int sx = 0; sx < ss; ++sx) {
                            float du = (sx + 0.5f) / ss;
                            float dv = (sy + 0.5f) / ss;
                            Color c = sampleAt(du, dv);
                            color.r += c.r;
                            color.g += c.g;
                            color.b += c.b;
                        }
                    }
                    float inv = 1.0f / (ss * ss);
                    color.r *= inv;
                    color.g *= inv;
                    color.b *= inv;
                } else {
                    Color c1 = sampleAt(0.25f, 0.25f);
                    Color c2 = sampleAt(0.75f, 0.25f);
                    Color c3 = sampleAt(0.25f, 0.75f);
                    Color c4 = sampleAt(0.75f, 0.75f);
                    float dr = std::max({std::fabs(c1.r - c2.r), std::fabs(c3.r - c4.r), std::fabs(c1.r - c4.r)});
                    float dg = std::max({std::fabs(c1.g - c2.g), std::fabs(c3.g - c4.g), std::fabs(c1.g - c4.g)});
                    float db = std::max({std::fabs(c1.b - c2.b), std::fabs(c3.b - c4.b), std::fabs(c1.b - c4.b)});
                    float diff = std::max({dr, dg, db});
                    if (diff < scene.adaptiveThreshold) {
                        color.r = (c1.r + c2.r + c3.r + c4.r) * 0.25f;
                        color.g = (c1.g + c2.g + c3.g + c4.g) * 0.25f;
                        color.b = (c1.b + c2.b + c3.b + c4.b) * 0.25f;
                    } else {
                        for (int sy = 0; sy < ss; ++sy) {
                            for (int sx = 0; sx < ss; ++sx) {
                                float du = (sx + 0.5f) / ss;
                                float dv = (sy + 0.5f) / ss;
                                Color c = sampleAt(du, dv);
                                color.r += c.r;
                                color.g += c.g;
                                color.b += c.b;
                            }
                        }
                        float inv = 1.0f / (ss * ss);
                        color.r *= inv;
                        color.g *= inv;
                        color.b *= inv;
                    }
                }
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
    bvh.intersect(ray, closest);
    for (const auto* primitive : unbounded) {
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
    HitInfo closest;
    closest.t = maxT;
    bvh.intersect(ray, closest);
    if (closest.hit && closest.t < maxT) return true;
    for (const auto* primitive : unbounded) {
        HitInfo hit = primitive->intersect(ray);
        if (hit.hit && hit.t > 1e-4f && hit.t < maxT) return true;
    }
    return false;
}

Color Renderer::shade(const HitInfo& hit, const Ray& ray, int depth) const {
    Vec3 n = applyNormalMap(hit);
    Vec3 base = sampleTexture(hit).toVec3();

    if (hit.material.type == MaterialType::Metal) {
        base = base * 0.9f;
    }

    float ao = ambientOcclusion(hit);
    Vec3 ambient = base * (scene.ambient * ao);

    Vec3 viewDir = (-ray.direction).normalized();
    Vec3 diffuseSum{0.0f, 0.0f, 0.0f};
    Vec3 specSum{0.0f, 0.0f, 0.0f};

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

        Ray shadowRay{hit.position + n * 1e-3f, ldir};
        if (isOccluded(shadowRay, maxT - 1e-3f)) {
            continue;
        }

        float diff = std::max(0.0f, Vec3::dot(n, ldir));
        Vec3 lightColor = light.color.toVec3() * light.intensity;
        diffuseSum += base * (scene.diffuse * diff) * lightColor;

        Vec3 halfDir = (ldir + viewDir).normalized();
        float spec = std::pow(std::max(0.0f, Vec3::dot(n, halfDir)), hit.material.shininess);
        specSum += lightColor * (scene.specular * hit.material.specular * spec);
    }

    Vec3 shaded = ambient + diffuseSum + specSum;
    Color baseColor = Color::fromVec3(shaded);

    float reflAmount = clamp(hit.material.reflection, 0.0f, 1.0f);
    Color reflColor{0.0f, 0.0f, 0.0f};
    if (depth > 0 && reflAmount > 0.0f) {
        Vec3 reflDir = reflect(ray.direction.normalized(), n).normalized();
        Ray reflRay{hit.position + n * 1e-3f, reflDir};
        reflColor = traceRay(reflRay, depth - 1);
    }

    Color refrColor{0.0f, 0.0f, 0.0f};
    float trans = clamp(hit.material.transparency, 0.0f, 1.0f);
    if (depth > 0 && trans > 0.0f) {
        float eta = (Vec3::dot(ray.direction, n) < 0.0f) ? (1.0f / hit.material.refractionIndex)
                                                         : hit.material.refractionIndex;
        Vec3 nn = (Vec3::dot(ray.direction, n) < 0.0f) ? n : -n;
        float cosi = clamp(-Vec3::dot(ray.direction, nn), -1.0f, 1.0f);
        float k = 1.0f - eta * eta * (1.0f - cosi * cosi);
        if (k >= 0.0f) {
            Vec3 refrDir = (eta * ray.direction + (eta * cosi - std::sqrt(k)) * nn).normalized();
            Ray refrRay{hit.position - nn * 1e-3f, refrDir};
            refrColor = traceRay(refrRay, depth - 1);
        }
    }

    float refl = reflAmount;
    if (hit.material.type == MaterialType::Dielectric) {
        float cosi = clamp(Vec3::dot(-ray.direction, n), 0.0f, 1.0f);
        float r0 = (1.0f - hit.material.refractionIndex) / (1.0f + hit.material.refractionIndex);
        r0 = r0 * r0;
        float fresnel = r0 + (1.0f - r0) * std::pow(1.0f - cosi, 5.0f);
        refl = std::max(refl, fresnel);
    }

    Vec3 out = baseColor.toVec3();
    if (refl > 0.0f) {
        out = (1.0f - refl) * out + refl * reflColor.toVec3();
    }
    if (trans > 0.0f) {
        out = (1.0f - trans) * out + trans * refrColor.toVec3();
    }

    return Color::fromVec3(out);
}

Color Renderer::sampleTexture(const HitInfo& hit) const {
    const TextureInfo& tex = hit.material.texture;
    if (tex.type == TextureType::None) {
        return hit.color;
    }
    float u = hit.uv.x * tex.scale;
    float v = hit.uv.y * tex.scale;
    if (tex.type == TextureType::Checker) {
        int check = (static_cast<int>(std::floor(u)) + static_cast<int>(std::floor(v))) & 1;
        return check ? tex.colorA : tex.colorB;
    }
    if (tex.type == TextureType::Perlin) {
        auto hash = [](int x, int y) {
            unsigned int h = static_cast<unsigned int>(x * 374761393u + y * 668265263u);
            h = (h ^ (h >> 13)) * 1274126177u;
            return (h ^ (h >> 16)) & 0xFFFFFFu;
        };
        auto noise = [&](float x, float y) {
            int xi = static_cast<int>(std::floor(x));
            int yi = static_cast<int>(std::floor(y));
            float xf = x - xi;
            float yf = y - yi;
            auto lerp = [](float a, float b, float t) { return a + t * (b - a); };
            float n00 = hash(xi, yi) / 16777215.0f;
            float n10 = hash(xi + 1, yi) / 16777215.0f;
            float n01 = hash(xi, yi + 1) / 16777215.0f;
            float n11 = hash(xi + 1, yi + 1) / 16777215.0f;
            float u = xf * xf * (3.0f - 2.0f * xf);
            float v = yf * yf * (3.0f - 2.0f * yf);
            float nx0 = lerp(n00, n10, u);
            float nx1 = lerp(n01, n11, u);
            return lerp(nx0, nx1, v);
        };
        float n = noise(u, v);
        return Color::fromVec3(n * tex.colorA.toVec3() + (1.0f - n) * tex.colorB.toVec3());
    }
    if (tex.type == TextureType::File) {
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto it = textureCache.find(tex.path);
        if (it == textureCache.end()) {
            Texture2D texObj;
            if (texObj.loadFromFile(tex.path)) {
                it = textureCache.emplace(tex.path, std::move(texObj)).first;
            } else {
                return hit.color;
            }
        }
        return it->second.sample(u, v);
    }
    return hit.color;
}

Vec3 Renderer::applyNormalMap(const HitInfo& hit) const {
    if (!hit.material.normalMap.enabled || hit.material.normalMap.path.empty()) {
        return hit.normal;
    }
    std::lock_guard<std::mutex> lock(cacheMutex);
    auto it = normalCache.find(hit.material.normalMap.path);
    if (it == normalCache.end()) {
        Texture2D tex;
        if (tex.loadFromFile(hit.material.normalMap.path)) {
            it = normalCache.emplace(hit.material.normalMap.path, std::move(tex)).first;
        } else {
            return hit.normal;
        }
    }
    Color c = it->second.sample(hit.uv.x, hit.uv.y);
    Vec3 map = Vec3{c.r * 2.0f - 1.0f, c.g * 2.0f - 1.0f, c.b * 2.0f - 1.0f};
    Vec3 n = (hit.normal + hit.material.normalMap.strength * map).normalized();
    return n;
}

float Renderer::ambientOcclusion(const HitInfo& hit) const {
    if (previewMode.load(std::memory_order_relaxed)) {
        return 1.0f;
    }
    if (scene.aoStrength <= 0.0f || scene.aoSamples <= 0) {
        return 1.0f;
    }
    int occluded = 0;
    for (int i = 0; i < scene.aoSamples; ++i) {
        Vec3 dir = hashHemisphere(static_cast<int>(hit.position.x * 31.0f), static_cast<int>(hit.position.y * 17.0f), i);
        if (Vec3::dot(dir, hit.normal) < 0.0f) dir = -dir;
        Ray aoRay{hit.position + hit.normal * 1e-3f, dir};
        if (isOccluded(aoRay, 5.0f)) {
            occluded++;
        }
    }
    float occ = static_cast<float>(occluded) / static_cast<float>(scene.aoSamples);
    return 1.0f - scene.aoStrength * occ;
}

Vec3 Renderer::hashHemisphere(int x, int y, int sample) const {
    unsigned int h = static_cast<unsigned int>(x * 73856093u ^ y * 19349663u ^ sample * 83492791u);
    h = (h ^ (h >> 13)) * 1274126177u;
    float u = (h & 0xFFFFu) / 65535.0f;
    float v = ((h >> 16) & 0xFFFFu) / 65535.0f;
    float theta = 2.0f * static_cast<float>(M_PI) * u;
    float z = v;
    float r = std::sqrt(std::max(0.0f, 1.0f - z * z));
    return Vec3{r * std::cos(theta), r * std::sin(theta), z}.normalized();
}
