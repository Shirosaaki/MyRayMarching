#include "Mesh.hpp"

#include <limits>

HitInfo Mesh::intersectLocal(const Ray& ray) const {
    HitInfo closest;
    closest.t = std::numeric_limits<float>::max();
    for (const auto& tri : triangles) {
        HitInfo hit = tri.intersectLocal(ray);
        if (hit.hit && hit.t < closest.t) {
            closest = hit;
        }
    }
    if (closest.t == std::numeric_limits<float>::max()) {
        closest.hit = false;
    }
    return closest;
}

AABB Mesh::boundsLocal() const {
    AABB b = AABB::invalid();
    for (const auto& tri : triangles) {
        b.expand(tri.boundsLocal());
    }
    return b;
}
