#include <iostream>
#include <limits>
#include <vector>

#include "vector3.h"
#include "parser.h"
#include "ppm.h"
#include "types.h"

using namespace std;

#define NUM_THREADS 12

rgb computeColor(const Scene& scene, const Ray& r);

Vector3 reflect(const Vector3& d, const Vector3& n) {
    Vector3 w0 = -d.normalized();
    Vector3 r = -w0 + 2*n*dot(n, w0);
    return r.normalized();
}

rgb diffuseTerm(const HitRecord& rec, const PointLight& pl) {

    Vector3 I = pl.intensity;
    Vector3 l = (pl.position - rec.p).normalized();
    Vector3 n = rec.n;
    Vector3 kd = rec.mat.diffuse;
    double dist = (pl.position - rec.p).magnitude();

    Vector3 result = kd*I*max(0.0, dot(n, l)) / (dist*dist);

    return result.toRGB();
}

rgb specularTerm(const HitRecord& rec, const PointLight& pl) {

    Vector3 I = pl.intensity;
    Vector3 l = (pl.position - rec.p).normalized();
    Vector3 n = rec.n;
    Vector3 v = rec.v;
    Vector3 ks = rec.mat.specular;
    float p = rec.mat.phong_exponent;
    double dist = (pl.position - rec.p).magnitude();

    Vector3 h = (v+l) / (v+l).magnitude();
    Vector3 result = ks*I*pow(max(0.0, dot(n,h)), p) / (dist*dist);

    return result.toRGB();
}

bool inShadow(const Scene& scene, const Vector3& p, const PointLight& pl) {
    Ray shadowRay(p, pl.position - p, true);

    HitRecord rec;
    double t1 = 1e-9;
    double t2 = 1.0;

    for (Surface* surface : scene.surfaces) {
        if (surface->hit(shadowRay, t1, t2, rec)) {
            return true;
        }
    }

    return false;
}

rgb applyShading(const Scene& scene, const Ray& r, const HitRecord& rec) {
    Material mat = rec.mat;
    rgb color = (scene.ambient_light * mat.ambient).toRGB();

    Vector3 ref_point = rec.p + rec.n * scene.shadow_ray_epsilon;

    if (mat.is_mirror) {
        Vector3 reflection = reflect(r.direction, rec.n);
        Ray reflectionRay(ref_point, reflection);
        reflectionRay.depth = r.depth + 1;
        color += computeColor(scene, reflectionRay) * mat.mirror.toRGB();
    }


    for (const PointLight& pl : scene.point_lights) {
        if (dot(rec.n, pl.position - rec.p) > 0.0) {
            if (!inShadow(scene, ref_point, pl)) {
                color += diffuseTerm(rec, pl) + specularTerm(rec, pl);
            }
        }
    }

    return color;
}

bool closestHit(const Scene& scene, const Ray& r, HitRecord& rec) {
    bool hit = false;

    double t1 = 1e-9;
    double t2 = std::numeric_limits<double>::infinity();

    for (Surface* surface : scene.surfaces) {
        // [t1,t2] range of valid t

        HitRecord temp_rec;

        if (surface->hit(r, t1, t2, temp_rec)) {
            t2 = temp_rec.t;
            rec = temp_rec;
            hit = true;
        }
    }

    return hit;
}

rgb computeColor(const Scene& scene, const Ray& r) {
    if (r.depth > scene.max_recursion_depth) {
        return {0, 0, 0};
    }

    HitRecord rec;

    if (closestHit(scene, r, rec)) {
        return applyShading(scene, r, rec);
        // return {255, 255, 255};
    }

    if (r.depth == 0) {
        return scene.background_color.toRGB();
    }

    return {0, 0, 0};
}

struct ThreadArguments {
    const Scene* scene;
    const Camera* camera;
    std::vector<rgb>* image;
    int start_row; // included
    int end_row;  // excluded
};

void* ray_tracing_routine(void* arguments) {

    ThreadArguments args = *((ThreadArguments*)arguments);

    const Scene scene = *(args.scene);
    const Camera camera = *(args.camera);
    std::vector<rgb>& image = *(args.image);

    Vector3 u, v, w;

    v = camera.up;
    w = -camera.gaze;
    u = cross(v, w);

    float u_s, v_s, w_s;
    float l, r, b, t;
    l = camera.near_plane[0];
    r = camera.near_plane[1];
    b = camera.near_plane[2];
    t = camera.near_plane[3];

    // dış loop y (j): 0->ny
    // iç loop x (i): 0->nx
    int index = args.start_row * camera.n_x;

    for (int j = args.start_row; j < args.end_row; j++) {
        for (int i = 0; i < camera.n_x; i++) {
            u_s = l + (r-l)*(i+0.5)/camera.n_x;
            v_s = t + (b-t)*(j+0.5)/camera.n_y;
            w_s = -camera.near_distance;

            Vector3 s = u_s*u + v_s*v + w_s*w ;
            // r(t) = o + d*t = e + (s-e)t
            Ray r(camera.position, s);

            image[index++] = computeColor(scene, r);
        }
    }

    // cout << "thread ended:" << pthread_self() << endl;
    return NULL;
}


int main(int argc, char *argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: ./raytracer <scene_name>.json\n";
        return 1;
    }

    Scene scene = loadScene(argv[1]);

    for (const auto& camera : scene.cameras) {
        pthread_t threads[NUM_THREADS];
        ThreadArguments argss[NUM_THREADS];
        std::vector<rgb> image(camera.n_x * camera.n_y);

        for (int i = 0; i < NUM_THREADS; i++) {
            argss[i] = {&scene, &camera, &image, i * camera.n_y / NUM_THREADS, (i + 1) * camera.n_y / NUM_THREADS};

            pthread_create(&threads[i], NULL, ray_tracing_routine, &argss[i]);
        }

        for (int i = 0; i < NUM_THREADS; i++) {
            pthread_join(threads[i], NULL);
        }

        writePPM(camera.image_name, camera.n_x, camera.n_y, image);
    }

    return 0;
}
