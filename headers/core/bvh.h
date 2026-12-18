#pragma once

#include <algorithm>
#include <vector>
#include <stack>
#include <limits>

#include "core/ray.h"

class Triangle;

// bouding box
struct AABB {
public:
    glm::vec3 min, max;
    bool ray_hit(ray& r, hitInfo& hit);
};

struct BVHNode 
{
    AABB bbox;
    
    int leftChildIndex = -1;
    int rightChildIndex = -1;

    int triangleStartIndex = -1;
    int triangleCount = 0;
    
    // checking for leaf nodes
    bool isLeafNode() const 
    {
        return (leftChildIndex == -1 && rightChildIndex == -1);
    }
};

class BVH 
{
public:
    BVH(std::vector<Triangle>& triangles, int depth);
    bool ray_hit(ray& r, hitInfo& hit);

    BVHNode getRootNode() { return nodes[0]; }
    std::vector<BVHNode> getNodes() {return nodes; }

private:
    std::vector<Triangle>& triangles;
    std::vector<BVHNode> nodes;

    int splitBVH(int start, int end, int depth);
};
