#include "parser.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {
    std::vector<float> parseFloats(const json& j, const std::string& key) {
        std::vector<float> res;
        if (!j.contains(key)) return res;

        std::stringstream ss(j[key].get<std::string>());
        
        float val;
        while (ss >> val) res.push_back(val);
        return res;
    }

    std::vector<int> parseInts(const json& j, const std::string& key) {
        std::vector<int> res;
        if (!j.contains(key)) return res;

        std::stringstream ss(j[key].get<std::string>());

        int val;
        while (ss >> val) res.push_back(val);
        return res;
    }

    float getFloat(const json& j, const std::string& key) {
        auto floats = parseFloats(j, key);
        return floats.empty() ? 0.0f : floats[0];
    }

    int getInt(const json& j, const std::string& key) {
        auto ints = parseInts(j, key);
        return ints.empty() ? 0 : ints[0];
    }

    template <typename ParseFunc>
    void parseNode(const json& parent, const std::string& key, ParseFunc func) {
        if (!parent.contains(key)) return;
        const auto& node = parent[key];
        if (node.is_array()) {
            for (const auto& item : node) func(item);
        } else if (node.is_object()) {
            func(node);
        }
    }
} // namespace

Scene loadScene(const std::string& filepath) {
    Scene scene;
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Failed to open scene file: " << filepath << "\n";
        return scene;
    }

    json root;
    file >> root;
    const json& j_scene = root["Scene"];

    // Global Settings
    auto bg = parseFloats(j_scene, "BackgroundColor");
    if (bg.size() >= 3) scene.background_color = Vector3(bg[0], bg[1], bg[2]);
    scene.shadow_ray_epsilon = getFloat(j_scene, "ShadowRayEpsilon");
    if (scene.shadow_ray_epsilon <= 0.0) scene.shadow_ray_epsilon = 1e-3; // Fallback
    scene.max_recursion_depth = getInt(j_scene, "MaxRecursionDepth");
    if (!j_scene.contains("MaxRecursionDepth")) scene.max_recursion_depth = 6; // Fallback

    // Cameras
    if (j_scene.contains("Cameras")) {
        parseNode(j_scene["Cameras"], "Camera", [&](const json& j) {
            Camera c;
            c.id = std::stoi(j["_id"].get<std::string>());
            auto pos = parseFloats(j, "Position"); c.position = Vector3(pos[0], pos[1], pos[2]);
            auto gaze = parseFloats(j, "Gaze"); c.gaze = Vector3(gaze[0], gaze[1], gaze[2]);
            auto up = parseFloats(j, "Up"); c.up = Vector3(up[0], up[1], up[2]);
            auto np = parseFloats(j, "NearPlane");
            for (int i = 0; i < 4; ++i) c.near_plane[i] = np[i];
            c.near_distance = getFloat(j, "NearDistance");
            auto res = parseInts(j, "ImageResolution");
            c.n_x = res[0]; c.n_y = res[1];
            c.image_name = j["ImageName"].get<std::string>();
            scene.cameras.push_back(c);
        });
    }

    // Lights
    if (j_scene.contains("Lights")) {
        auto amb = parseFloats(j_scene["Lights"], "AmbientLight");
        if (!amb.empty()) scene.ambient_light = Vector3(amb[0], amb[1], amb[2]);

        parseNode(j_scene["Lights"], "PointLight", [&](const json& j) {
            PointLight pl;
            pl.id = std::stoi(j["_id"].get<std::string>());
            auto pos = parseFloats(j, "Position"); pl.position = Vector3(pos[0], pos[1], pos[2]);
            auto ints = parseFloats(j, "Intensity"); pl.intensity = Vector3(ints[0], ints[1], ints[2]);
            scene.point_lights.push_back(pl);
        });
    }

    // Materials
    if (j_scene.contains("Materials")) {
        parseNode(j_scene["Materials"], "Material", [&](const json& j) {
            Material m;
            m.id = std::stoi(j["_id"].get<std::string>());
            m.is_mirror = (j.contains("_type") && j["_type"].get<std::string>() == "mirror");
            
            auto amb = parseFloats(j, "AmbientReflectance"); m.ambient = Vector3(amb[0], amb[1], amb[2]);
            auto diff = parseFloats(j, "DiffuseReflectance"); m.diffuse = Vector3(diff[0], diff[1], diff[2]);
            auto spec = parseFloats(j, "SpecularReflectance"); m.specular = Vector3(spec[0], spec[1], spec[2]);
            
            if (m.is_mirror) {
                auto mirr = parseFloats(j, "MirrorReflectance");
                m.mirror = Vector3(mirr[0], mirr[1], mirr[2]);
            } else {
                m.mirror = Vector3(0, 0, 0);
            }
            m.phong_exponent = getFloat(j, "PhongExponent");
            scene.materials.push_back(m);
        });
    }

    // Vertex Data
    if (j_scene.contains("VertexData")) {
        std::string vkey = j_scene["VertexData"].contains("data") ? "data" : "_data";
        auto v_floats = parseFloats(j_scene["VertexData"], vkey);
        for (size_t i = 0; i < v_floats.size(); i += 3) {
            scene.vertex_data.push_back(Vector3(v_floats[i], v_floats[i+1], v_floats[i+2]));
        }
    }

    // Objects
    if (j_scene.contains("Objects")) {
        const json& j_obj = j_scene["Objects"];

        // Parse individual Triangles
        parseNode(j_obj, "Triangle", [&](const json& j) {
            Triangle* t = new Triangle();
            if (j.contains("_id")) t->id = j["_id"].get<std::string>();
            t->material = scene.materials[getInt(j, "Material") - 1];
            
            auto idx = parseInts(j, "Indices");
            if (idx.size() >= 3) {
                t->v0 = scene.vertex_data[idx[0] - 1];
                t->v1 = scene.vertex_data[idx[1] - 1];
                t->v2 = scene.vertex_data[idx[2] - 1];
                
                // normal : n = (c-b)X(a-b)
                Vector3 edge1 = t->v1 - t->v0;
                Vector3 edge2 = t->v2 - t->v0;
                t->normal = cross(edge1, edge2).normalized();
            }
            scene.surfaces.push_back(t);
        });

        // Parse Meshes and unpack them directly into Triangles
        parseNode(j_obj, "Mesh", [&](const json& j) {
            Material mesh_mat = scene.materials[getInt(j, "Material") - 1];
            std::string mesh_id = j.contains("_id") ? j["_id"].get<std::string>() : "";
            
            std::string fkey = j["Faces"].contains("data") ? "data" : "_data";
            auto f_ints = parseInts(j["Faces"], fkey);
            
            for (size_t i = 0; i < f_ints.size(); i += 3) {
                Triangle* t = new Triangle();
                t->id = mesh_id + "_face_" + std::to_string(i / 3);
                t->material = mesh_mat;
                
                t->v0 = scene.vertex_data[f_ints[i] - 1];
                t->v1 = scene.vertex_data[f_ints[i+1] - 1];
                t->v2 = scene.vertex_data[f_ints[i+2] - 1];
                
                Vector3 edge1 = t->v1 - t->v0;
                Vector3 edge2 = t->v2 - t->v0;
                t->normal = cross(edge1, edge2).normalized();
                
                scene.surfaces.push_back(t);
            }
        });

        // Parse Spheres
        parseNode(j_obj, "Sphere", [&](const json& j) {
            Sphere* s = new Sphere();
            if (j.contains("_id")) s->id = j["_id"].get<std::string>();
            s->material = scene.materials[getInt(j, "Material") - 1];
            s->center = scene.vertex_data[getInt(j, "Center") - 1];
            s->radius = getFloat(j, "Radius");
            
            scene.surfaces.push_back(s);
        });

        // Parse Planes
        parseNode(j_obj, "Plane", [&](const json& j) {
            Plane* p = new Plane();
            p->material = scene.materials[getInt(j, "Material") - 1];

            int center_idx = j.contains("Center") ? getInt(j, "Center") : getInt(j, "Point");
            p->center = scene.vertex_data[center_idx - 1];
            
            auto norm = parseFloats(j, "Normal"); 
            p->normal = Vector3(norm[0], norm[1], norm[2]).normalized();
            
            scene.surfaces.push_back(p);
        });

        // Parse Cylinders
        parseNode(j_obj, "Cylinder", [&](const json& j) {
            Cylinder* c = new Cylinder();
            if (j.contains("_id")) c->id = j["_id"].get<std::string>();
            c->material = scene.materials[getInt(j, "Material") - 1];
            c->center = scene.vertex_data[getInt(j, "Center") - 1];
            
            auto axis = parseFloats(j, "Axis"); 
            c->axis = Vector3(axis[0], axis[1], axis[2]).normalized();
            c->radius = getFloat(j, "Radius");
            c->height = getFloat(j, "Height");
            
            scene.surfaces.push_back(c);
        });
    }

    return scene;
}