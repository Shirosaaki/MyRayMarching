#pragma once

#include <vector>

#include "Math.hpp"
#include "Primitive.hpp"

class BVH {
public:
    void build(const std::vector<const Primitive*>& prims);
    bool intersect(const Ray& ray, HitInfo& closest) const;

private:
    struct Node {
        AABB box;
        int left{-1};
        int right{-1};
        int start{0};
        int count{0};
        bool leaf{false};
    };

    std::vector<Node> nodes;
    std::vector<const Primitive*> primitives;

    int buildNode(int start, int end);
};
