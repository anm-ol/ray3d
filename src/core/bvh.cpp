#include "core/bvh.h"
#include "core/entity.h"

bool AABB::ray_hit(ray &ray, hitInfo &hit)
{
    // prevent division by zero
    float invDirX = ray.dir.x == 0 ? INFINITY : 1 / ray.dir.x;
    float invDirY = ray.dir.y == 0 ? INFINITY : 1 / ray.dir.y;
    float invDirZ = ray.dir.z == 0 ? INFINITY : 1 / ray.dir.z;

    // tmax -> max of all entry 
    // tmin -> min of all exit

    float tx1 = (min.x - ray.orig.x) * invDirX;
    float tx2 = (max.x - ray.orig.x) * invDirX;
    float tmin = glm::min(tx1, tx2);
    float tmax = glm::max(tx1, tx2);
    
    float ty1 = (min.y - ray.orig.y) * invDirY;
    float ty2 = (max.y - ray.orig.y) * invDirY;
    tmin = glm::max(tmin, glm::min(ty1, ty2));
    tmax = glm::min(tmax, glm::max(ty1, ty2));

    float tz1 = (min.z - ray.orig.z) * invDirZ;
    float tz2 = (max.z - ray.orig.z) * invDirZ;
    tmin = glm::max(tmin, glm::min(tz1, tz2));
    tmax = glm::min(tmax, glm::max(tz1, tz2));

    bool hitAnything = (tmin <= tmax) && (tmax > 0);
    if (hitAnything)
    {
        hit.closest_t = glm::max(tmin, 0.0f);
    }

    return hitAnything;
}


bool BVH::ray_hit(ray &r, hitInfo &hit)
{
    // start traversal only from rootNode
    if (nodes.empty()) return false;

    bool hitAnything = false;
    std::stack<int> stack;
    stack.push(0); // push the root node

    while (!stack.empty())
    {
        int nodeIndex = stack.top();
        stack.pop();
        BVHNode& node = nodes[nodeIndex];

        // ray doesn't intersect bbox; skip this node
        hitInfo boxHit(r);
        if (!node.bbox.ray_hit(r, boxHit)) continue;

        // skip nodes whose bbox is farther than the closest_t found so far
        if (boxHit.closest_t > hit.closest_t) continue;

        // leaf node; check triangles
        if (node.isLeafNode()) 
        {
            for (int i = node.triangleStartIndex; i < node.triangleStartIndex + node.triangleCount; i++)
            {
                if (triangles[i].ray_hit(r, hit))
                {
                    hitAnything = true;
                }
            }
        } 

        // recurse child nodes
        else 
        {
            stack.push(node.leftChildIndex);
            stack.push(node.rightChildIndex);
        }
    }

    return hitAnything;
}

BVH::BVH(std::vector<Triangle> &triangles, int depth) : triangles(triangles)
{
    if (!triangles.empty())
        splitBVH(0, triangles.size(), depth);
}

// split bvh recursively
int BVH::splitBVH(int start, int end, int depth)
{
    int lastNodeIndex = nodes.size();
    nodes.emplace_back();   // add a new node for split
    int count = end - start;

    // Calculate the bounding box
    Triangle& first = triangles[start]; 

    glm::vec3 bboxMin = glm::min(
        glm::min(first.vertices[0], first.vertices[1]), first.vertices[2]
    );

    glm::vec3 bboxMax = glm::max(
        glm::max(first.vertices[0], first.vertices[1]), first.vertices[2]
    );

    for (int i = start + 1; i < end; i++)
    {
        Triangle& tri = triangles[i];
        for (int v = 0; v < 3; v++)
        {
            bboxMin = glm::min(bboxMin, tri.vertices[v]);
            bboxMax = glm::max(bboxMax, tri.vertices[v]);
        }
    }

    nodes[lastNodeIndex].bbox.min = bboxMin;
    nodes[lastNodeIndex].bbox.max = bboxMax;

    // Stop at maximum depth or when splitting is unnecessary
    constexpr size_t MAX_LEAF_TRIANGLES = 4;

    if (depth <= 0 || count <= MAX_LEAF_TRIANGLES)
    {
        nodes[lastNodeIndex].triangleStartIndex = start;
        nodes[lastNodeIndex].triangleCount = count;
        return lastNodeIndex;
    }

    // Find the longest bounding-box axis
    glm::vec3 extent = bboxMax - bboxMin;

    int axis = 0;
    if (extent.y > extent.x)
        axis = 1;
    if (extent.z > extent[axis])
        axis = 2;

    // Sort triangles by centroid along the selected axis
    auto centroid = [axis](Triangle& t)
    {
        return (t.vertices[0][axis] + t.vertices[1][axis] + t.vertices[2][axis]) / 3.0f;
    };

    std::sort(
        triangles.begin() + start,
        triangles.begin() + end,
        [&](Triangle& a, Triangle& b)
        {
            return centroid(a) < centroid(b);
        }
    );

    // Split at the median
    size_t mid = start + count / 2;

    int left = splitBVH(start, mid, depth - 1);
    int right = splitBVH(mid, end, depth - 1);

    nodes[lastNodeIndex].leftChildIndex = left;
    nodes[lastNodeIndex].rightChildIndex = right;

    return lastNodeIndex;    
}
