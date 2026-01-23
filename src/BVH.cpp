#include "BVH.hpp"

#include <algorithm>
#include <limits>

void BVH::build(const std::vector<const Primitive*>& prims) {
    primitives = prims;
    nodes.clear();
    if (primitives.empty()) return;
    buildNode(0, static_cast<int>(primitives.size()));
}

int BVH::buildNode(int start, int end) {
    Node node;
    node.start = start;
    node.count = end - start;
    node.leaf = (node.count <= 4);

    AABB box = AABB::invalid();
    for (int i = start; i < end; ++i) {
        box.expand(primitives[i]->boundsWorld());
    }
    node.box = box;

    int index = static_cast<int>(nodes.size());
    nodes.push_back(node);

    if (node.leaf) {
        return index;
    }

    Vec3 extent = box.max - box.min;
    int axis = 0;
    if (extent.y > extent.x) axis = 1;
    float current = (axis == 0) ? extent.x : extent.y;
    if (extent.z > current) axis = 2;

    int mid = (start + end) / 2;
    std::nth_element(primitives.begin() + start, primitives.begin() + mid, primitives.begin() + end,
        [axis](const Primitive* a, const Primitive* b) {
            AABB ba = a->boundsWorld();
            AABB bb = b->boundsWorld();
            float ca = (ba.min.x + ba.max.x) * 0.5f;
            float cb = (bb.min.x + bb.max.x) * 0.5f;
            if (axis == 1) {
                ca = (ba.min.y + ba.max.y) * 0.5f;
                cb = (bb.min.y + bb.max.y) * 0.5f;
            } else if (axis == 2) {
                ca = (ba.min.z + ba.max.z) * 0.5f;
                cb = (bb.min.z + bb.max.z) * 0.5f;
            }
            return ca < cb;
        });

    int left = buildNode(start, mid);
    int right = buildNode(mid, end);
    nodes[index].left = left;
    nodes[index].right = right;
    return index;
}

bool BVH::intersect(const Ray& ray, HitInfo& closest) const {
    if (nodes.empty()) return false;

    Vec3 invDir{1.0f / ray.direction.x, 1.0f / ray.direction.y, 1.0f / ray.direction.z};
    int sign[3] = {invDir.x < 0.0f, invDir.y < 0.0f, invDir.z < 0.0f};

    float bestT = closest.t;
    std::vector<int> stack;
    stack.push_back(0);

    while (!stack.empty()) {
        int idx = stack.back();
        stack.pop_back();
        const Node& node = nodes[idx];
        if (!node.box.hit(ray.origin, invDir, sign, 0.0f, bestT)) {
            continue;
        }
        if (node.leaf) {
            for (int i = 0; i < node.count; ++i) {
                const Primitive* prim = primitives[node.start + i];
                HitInfo hit = prim->intersect(ray);
                if (hit.hit && hit.t < bestT) {
                    bestT = hit.t;
                    closest = hit;
                }
            }
        } else {
            stack.push_back(node.left);
            stack.push_back(node.right);
        }
    }

    return closest.hit;
}
