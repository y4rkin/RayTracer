#pragma once
#include <string>
#include <vector>
#include "vector3.h"
#include "types.h"

struct Face { int v0, v1, v2; };

struct Camera {
    int id;
    Vector3 position, gaze, up;
    float near_plane[4]; // Left, Right, Bottom, Top
    float near_distance;
    int n_x, n_y;
    std::string image_name;
};

struct PointLight {
    int id;
    Vector3 position, intensity;
};

struct Scene {
    Vector3 background_color;
    float shadow_ray_epsilon;
    int max_recursion_depth;
    std::vector<Camera> cameras;
    Vector3 ambient_light;
    std::vector<PointLight> point_lights;
    std::vector<Material> materials;
    std::vector<Vector3> vertex_data;

    std::vector<Surface*> surfaces;
};

Scene loadScene(const std::string& filepath);