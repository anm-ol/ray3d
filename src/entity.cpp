#include "entity.h"
#include "bvh.h"
#include <iostream>
#include <glm/gtc/random.hpp>
#include <glm/gtc/matrix_transform.hpp>
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"



Sphere::Sphere(glm::vec3 c, float r): radius(r)
{
    center = c;
    // emissiveColor = glm::vec3(0.7, 0.2, 0.4);
    // emissiveStrength = 0.6;
}

using namespace std;
bool Sphere::ray_hit(ray& r, hitInfo& hit)
{
    float a = glm::dot(r.dir, r.dir);
    float b = -glm::dot(r.orig - center, r.dir);
    float c = glm::dot(r.orig - center, r.orig - center) - radius*radius;

    float d = (b*b - a*c);
    if(d<0)
        return false;
    float t1 = ((b - glm::sqrt(d))/a);
    float t2 = ((b + glm::sqrt(d))/a);

    float t = t1 > 0 ? t1 : t2;
    if (t>0 && t < hit.closest_t)
    {
        hit.closest_t = t;

        hit.hitPoint = r.at(t);
        glm::vec3 n = (hit.hitPoint - center)/radius; 
        hit.hitNormal = n;

        float u = 0.5f + atan2(n.z, n.x) / (2.0f * glm::pi<float>());
        float v = acos(glm::clamp(n.y, -1.0f, 1.0f)) / glm::pi<float>();
        hit.uv = glm::vec2(u, v);

        return true;
    }
    return false;
}

using namespace glm;

Triangle::Triangle(glm::vec3 v0, glm::vec3 v1, glm::vec3 v2): vertices{v0, v1, v2} 
{
    edge1 = v1 - v0;
    edge2 = v2 - v0;
    faceNormal = glm::normalize(glm::cross(edge1, edge2));
    hasVertexNormal = false;
}

Triangle::Triangle(glm::vec3 vertices[3], glm::vec3 normals[3], glm::vec2 uvs[3], bool hasNormal, bool hasUV)
{
    std::copy(vertices, vertices+3, this->vertices);
    std::copy(normals, normals+3, this->normals);
    std::copy(uvs, uvs+2, this->uvs);

    edge1 = vertices[1] - vertices[0];
    edge2 = vertices[2] - vertices[0];
    faceNormal = glm::normalize(glm::cross(edge1, edge2));
    hasVertexNormal = hasNormal;
    hasUVCoords = hasUV;
}

bool Triangle::ray_hit(ray& r, hitInfo& hit)
{
    constexpr float epsilon = std::numeric_limits<float>::epsilon();

    glm::vec3 h = glm::cross(r.dir, edge2);
    float det = glm::dot(edge1, h);

    // Ray is parallel to triangle
    if (abs(det) < epsilon) 
        return false; 
 
    float f = 1.0f / det;

    glm::vec3 s = r.orig - vertices[0];
    float u = f * glm::dot(s, h);

    // Ray passes outside edge2's bounds
    if (u < -epsilon || u - 1 > epsilon)
        return false;

    glm::vec3 q = glm::cross(s, edge1);
    float v = f * glm::dot(r.dir, q);

    // Ray passes outside edge1's bounds
    if (v < -epsilon || u + v - 1 > epsilon)
        return false;  

    // The ray line intersects with the triangle.
    // We compute t to find where on the ray the intersection is.
    float t = f * glm::dot(edge2, q);

    // Reject intersections behind the ray or
    // farther than the closest existing hit.
    if (t <= epsilon || t >= hit.closest_t)
        return false;

    hit.closest_t = t;
    hit.hitPoint = r.at(t);
    if(hasVertexNormal) // add option for switching back to flat shading
    {
        auto normal = (1-u-v)*normals[0] + u*normals[1] + v*normals[2];
        hit.hitNormal = normal;
    }
    else
    {
        hit.hitNormal = faceNormal;
    }

    if (hasUVCoords)
    {
        hit.uv = (1-u-v)*uvs[0] + u*uvs[1] + v*uvs[2];
    }
    else 
    {
        hit.uv = glm::vec2(0.0f);
    }

    return true;
}

Mesh::~Mesh() = default;

Mesh::Mesh(std::vector<Triangle> triangles, Transform transform
) : triangles(std::move(triangles)), transform(transform)
{
    if (useBVH) 
    { 
        bvh = std::make_unique<BVH>(this->triangles, bvhDepth); 
    }
    transform.update();
}

Mesh::Mesh(const std::string& mesh_file, Transform transform) : transform(transform) 
{
    tinyobj::ObjReader reader;
    tinyobj::ObjReaderConfig config;
    config.triangulate = true;

    if(!reader.ParseFromFile(mesh_file, config)) 
    {
        throw std::runtime_error(reader.Error());
    }

    const auto& attrib = reader.GetAttrib();    // vertex positions 
    const auto& shapes = reader.GetShapes();    // vertex indices 


    for (const auto& shape : shapes) 
    {
        const auto& indices = shape.mesh.indices;
        auto getVertex = [&](size_t index) {
            int vi = indices[index].vertex_index;

            return glm::vec3(
                attrib.vertices[3 * vi],
                attrib.vertices[3 * vi + 1],
                attrib.vertices[3 * vi + 2]
            );
        };
        auto getNormal = [&](size_t index) {
            int vn = indices[index].normal_index;

            return glm::vec3(
                attrib.normals[3 * vn],
                attrib.normals[3 * vn + 1],
                attrib.normals[3 * vn + 2]
            );
        };

        auto getUV = [&](size_t index) {
            int vt = indices[index].texcoord_index;

            return glm::vec2(
                attrib.texcoords[2 * vt],
                attrib.texcoords[2 * vt + 1]
            );
        };

        for (size_t i = 0; i+2 < indices.size(); i += 3) 
        {   
            glm::vec3 vertices[3];
            glm::vec3 normals[3]{};
            glm::vec2 uvs[3]{};

            bool hasNormals = true;
            bool hasUV = true;

            for (int j = 0; j < 3; j++)
            {
                vertices[j] = getVertex(i + j);

                if (indices[i + j].normal_index >= 0) // check if vertex normals are available
                    normals[j] = getNormal(i + j);
                else
                    hasNormals = false;

                if (indices[i + j].texcoord_index >= 0) // check if uv coords are available
                    uvs[j] = getUV(i + j);
                else
                    hasUV = false;
            }

            if (hasNormals && hasUV)
            {
                triangles.emplace_back(
                    vertices,
                    normals,
                    uvs,
                    hasNormals,
                    hasUV
                );
            }
            else
            {
                triangles.emplace_back(
                    vertices[0],
                    vertices[1],
                    vertices[2]
                );
            }
        }
    }

    if (useBVH) 
    { 
        bvh = std::make_unique<BVH>(triangles, bvhDepth); 
    }
    transform.update();
}

bool Mesh::ray_hit(ray &r, hitInfo &hit)
{  
    // world space -> mesh space
    ray localRay;
    localRay.orig = glm::vec3(transform.invModel * glm::vec4(r.orig, 1.0f));
    localRay.dir = glm::vec3(transform.invModel * glm::vec4(r.dir, 0.0f));

    bool hitAnything = false;
    if (useBVH)
    {
        hitAnything = bvh->ray_hit(localRay, hit);
    }
    else 
    {
        for (auto& triangle : triangles) 
        {
            if (triangle.ray_hit(localRay, hit)) 
            {
                hitAnything = true;
            }
        }
    }

    if (hitAnything)
    {
        // convert mesh space -> world space
        hit.hitPoint = glm::vec3(transform.model * glm::vec4(hit.hitPoint, 1.0f));
        hit.hitNormal = glm::normalize(glm::transpose(glm::mat3(transform.invModel)) * hit.hitNormal);
    }

    return hitAnything;
}

Transform::Transform(
    glm::vec3 pos, glm::vec3 rot, glm::vec3 scale
) : pos(pos), rot(rot), scale(scale)
{
    update();
}

void Transform::update() 
{
    auto trans_mat = glm::translate(glm::mat4(1.0f), pos);
    auto scale_mat = glm::scale(glm::mat4(1.0f), scale);

    auto rot_mat = glm::mat4(1.0f);
    rot_mat = glm::rotate(rot_mat, glm::radians(rot.x), glm::vec3(1, 0, 0));
    rot_mat = glm::rotate(rot_mat, glm::radians(rot.y), glm::vec3(0, 1, 0));
    rot_mat = glm::rotate(rot_mat, glm::radians(rot.z), glm::vec3(0, 0, 1));

    model = trans_mat * rot_mat * scale_mat;
    invModel = glm::inverse(model);
}
