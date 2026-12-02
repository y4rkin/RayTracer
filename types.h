#pragma once
#include <math.h>
#include <limits>
#include <vector3.h>

class Matrix3 { 
private:
    double data[3][3];
public:
    Matrix3() {
        data[0][0] = data[0][1] = data[0][2] = 0;
        data[1][0] = data[1][1] = data[1][2] = 0;
        data[2][0] = data[2][1] = data[2][2] = 0;
    }

    Matrix3(double a00, double a01, double a02,
              double a10, double a11, double a12,
              double a20, double a21, double a22) {
        data[0][0] = a00; data[0][1] = a01; data[0][2] = a02;
        data[1][0] = a10; data[1][1] = a11; data[1][2] = a12;
        data[2][0] = a20; data[2][1] = a21; data[2][2] = a22;
    }

    double determinant() const {
        return data[0][0] * (data[1][1] * data[2][2] - data[1][2] * data[2][1]) -
               data[0][1] * (data[1][0] * data[2][2] - data[1][2] * data[2][0]) +
               data[0][2] * (data[1][0] * data[2][1] - data[1][1] * data[2][0]);
    }
};


class Ray{
public:
    Vector3 origin;
    Vector3 direction;
    int depth;
    bool shadow;

    Ray(const Vector3& o, const Vector3& d, bool shadow = false) : origin(o), direction(d), depth(0), shadow(shadow) {}

    friend std::ostream& operator<<(std::ostream& os, const Ray& ray) {
        os << "RAY [o: " << ray.origin << ", d: " << ray.direction << "]";
        return os;
    }
};

class Material {
public:
    int id;
    bool is_mirror;
    Vector3 ambient, diffuse, specular, mirror;
    float phong_exponent;
};

class HitRecord {
public:
    Vector3 p; // point of intersection
    Vector3 n; // normal
    Vector3 v; // view
    Material mat; // material
    double t; // hit time
};

class Surface {
public:
    virtual bool hit(const Ray& ray, const double& t1, const double& t2, HitRecord& record) const = 0;
    // virtual Box getBoundingBox() const = 0;
};

class Sphere : public Surface {
public:
    std::string id;
    Material material;
    double radius;
    Vector3 center;

    Sphere() : id(""), material(Material()), radius(0), center(Vector3(0, 0, 0)) {}

    Sphere(const std::string& id, const Material& material, double radius, const Vector3& center)
        : id(id), material(material), radius(radius), center(center) {}

    virtual bool hit(const Ray& ray, const double& t1, const double& t2, HitRecord& record) const override {
        Vector3 o = ray.origin;
        Vector3 d = ray.direction;
        Vector3 c = center;
        double R = radius;

        double A = dot(d,d);
        double B = dot(d,o-c);

        double delta = B*B - A * (dot(o-c,o-c) - R*R);

        if (delta < 0) { // < or <= ?
            return false;
        }
        double root1 = (-B - sqrt(delta)) / A;
        double root2 = (-B + sqrt(delta)) / A;

        double t = root1;
        if (t < t1) {
            t = root2;
        }

        if (t < t1 || t > t2) {
            return false;
        }

        record.t = t; 
        record.p = o + record.t*d;
        record.n = (record.p - center).normalized();
        record.mat = material;
        record.v = -d.normalized();

        return true;
    }
};


class Plane : public Surface {
public:
    Material material;
    Vector3 center;
    Vector3 normal;

    virtual bool hit(const Ray& ray, const double& t1, const double& t2, HitRecord& record) const override {
        Vector3 o = ray.origin;
        Vector3 d = ray.direction;
        Vector3 a = center;
        Vector3 n = normal;

        double denominator = dot(d,n);

        if (denominator == 0) {
            return false; 
        }

        double t = dot(a-o, n) / denominator;

        if (t < t1 || t > t2) {
            return false;
        }

        if (denominator > 0) {
            record.n = -n;
        } else {
            record.n = n;
        }

        // record.n = n;
        record.v = -d.normalized();
        record.p = o + d*t;
        record.t = t;
        record.mat = material;
        
        return true;
    }
};


class Triangle : public Surface {
public:
    std::string id;
    Material material;
    Vector3 v0, v1, v2;
    Vector3 normal;

    virtual bool hit(const Ray& ray, const double& t1, const double& t2, HitRecord& record) const override {

        if (!ray.shadow && dot(ray.direction, normal) > 0) { // back face culling
            return false;
        }

        double ox = ray.origin.x();
        double oy = ray.origin.y();
        double oz = ray.origin.z();

        double dx = ray.direction.x();
        double dy = ray.direction.y();
        double dz = ray.direction.z();

        double ax = v0.x();
        double ay = v0.y();
        double az = v0.z();

        double bx = v1.x();
        double by = v1.y();
        double bz = v1.z();

        double cx = v2.x();
        double cy = v2.y();
        double cz = v2.z();

        double ax_bx = ax - bx;
        double ay_by = ay - by;
        double az_bz = az - bz;

        double ax_cx = ax - cx;
        double ay_cy = ay - cy;
        double az_cz = az - cz;

        double ax_ox = ax - ox;
        double ay_oy = ay - oy;
        double az_oz = az - oz;

        double ei_hf = ay_cy * dz - dy * az_cz;
        double gf_di = dx * az_cz - ax_cx * dz;
        double dh_eg = ax_cx * dy - ay_cy * dx;

        double detA = ax_bx * ei_hf + ay_by * gf_di + az_bz * dh_eg;

        if (!detA) {
            return false;
        }

        double denom = 1.0 / detA; 
        double beta = (ax_ox * ei_hf + ay_oy * gf_di + az_oz * dh_eg) * denom;

        if (beta < 0.0 || beta > 1.0) {
            return false;
        }

        double ak_jb = ax_bx * ay_oy - ax_ox * ay_by;
        double jc_al = ax_ox * az_bz - ax_bx * az_oz;
        double bl_kc = ay_by * az_oz - ay_oy * az_bz;

        double gamma = (dz*ak_jb + dy*jc_al + dx*bl_kc) * denom;

        if (gamma < 0 || gamma > 1 || beta + gamma > 1) {
            return false;
        }

        double t = -(az_cz*ak_jb + ay_cy*jc_al + ax_cx*bl_kc) * denom;

        if (t < t1 || t > t2) {
            return false;
        }

        record.t = t;

        if (dot(ray.direction, normal) > 0) {
            record.n = -normal;
        } else {
            record.n = normal;
        }

        //record.n = normal;
        record.p = ray.origin + ray.direction*t;
        record.v = -ray.direction.normalized();
        record.mat = material;

        return true;
    }
};


class Cylinder : public Surface {
public:
    std::string id;
    Material material;
    Vector3 center;
    Vector3 axis;
    float radius;
    float height;

    virtual bool hit(const Ray& ray, const double& t1, const double& t2, HitRecord& record) const override {
        Vector3 p = ray.origin; // o
        Vector3 v = ray.direction; // d
        Vector3 va = axis.normalized(); // axis unit vector
        
        // centers
        Vector3 p1 = center - va * (height / 2.0);
        Vector3 p2 = center + va * (height / 2.0);
        
        // A = |v - (v.va)va|^2
        Vector3 sqrtA = v - dot(v, va) * va;
        double A = dot(sqrtA, sqrtA);
        
        // B = 2 * (v - (v.va)va).(dp - (dp.va)va)
        Vector3 temp = p - p1 - dot(p - p1, va) * va;
        double B = 2.0 * dot(sqrtA, temp);
        
        // C = |dp - (dp.va)va|^2 - r^2
        double C = dot(temp, temp) - (radius * radius);

        double delta = B * B - 4.0 * A * C;
        bool hit = false;
        double tmin = std::numeric_limits<double>::infinity();
        Vector3 normal;

        if (delta >= 0.0) {
            double sqrt_d = std::sqrt(delta);
            double t_body1 = (-B - sqrt_d) / (2.0 * A);
            double t_body2 = (-B + sqrt_d) / (2.0 * A);

            if (t_body1 >= t1 && t_body1 <= t2 && t_body1 < tmin) {
                Vector3 qi = p + v * t_body1;
                
                if (dot(va, qi - p1) > 0.0 && dot(va, qi - p2) < 0.0) { // va.(qi - p1) > 0 && va.(qi - p2) < 0 iff qi is between the two ends
                    tmin = t_body1;
                    normal = (qi - p1 - va * dot(qi - p1, va)).normalized();
                    hit = true;
                }
            }

            if (t_body2 >= t1 && t_body2 <= t2 && t_body2 < tmin) {
                Vector3 qi = p + v * t_body2;
                
                if (dot(va, qi - p1) > 0.0 && dot(va, qi - p2) < 0.0) { // va.(qi - p1) > 0 && va.(qi - p2) < 0 iff qi is between the two ends
                    tmin = t_body2;
                    normal = (qi - p1 - va * dot(qi - p1, va)).normalized();
                    hit = true;
                }
            }

        }

        // /(va.v)
        double denom = dot(va, v); //
        if (std::abs(denom) > 1e-6) {
            
            // p1
            double t3 = -dot(va, p - p1) / denom; // t3 = -(va.(p - p1)) / (va.v)
            if (t3 >= t1 && t3 <= t2 && t3 < tmin) {
                Vector3 q3 = p + v * t3;
                // |q3 - p1|^2 < r^2
                if (dot(q3 - p1, q3 - p1) < radius * radius) {
                    tmin = t3;
                    normal = -va;
                    hit = true;
                }
            }

            // p2
            double t4 = -dot(va, p - p2) / denom; // t4 = -(va.(p - p2)) / (va.v)
            if (t4 >= t1 && t4 <= t2 && t4 < tmin) {
                Vector3 q4 = p + v * t4;
                // |q4 - p2|^2 < r^2
                if (dot(q4 - p2, q4 - p2) < radius * radius) {
                    tmin = t4;
                    normal = va;
                    hit = true;
                }
            }
        }

        if (!hit) {
            return false;
        }

        record.t = tmin;
        record.p = p + v * tmin;
        
        if (dot(v, normal) > 0.0) {
            record.n = -normal;
        } else {
            record.n = normal;
        }
        
        record.v = -v.normalized();
        record.mat = material;

        return true;
    }
};

