#pragma once
#include <iostream>
#include <stdexcept>
#include <cmath>

struct rgb {
    double r, g, b;

    rgb operator+(const rgb& other) const {
        return {r + other.r, g + other.g, b + other.b};
    }

    rgb& operator+=(const rgb& other) {
        r += other.r;
        g += other.g;
        b += other.b;
        return *this;
    }

    rgb operator*(const rgb& other) const {
        return {r * other.r, g * other.g, b * other.b};
    }
};

class Vector3 {
private:
    double data[3];
public:

    Vector3() {
        data[0] = data[1] = data[2] = 0;
    }

    Vector3(double x, double y, double z) {
        data[0] = x;
        data[1] = y;
        data[2] = z;
    }

    Vector3 normalized() const {
        double magnitude = std::sqrt(data[0]*data[0] + data[1]*data[1] + data[2]*data[2]);
        if (magnitude == 0) {
            throw std::runtime_error("Cannot normalize a zero-length vector");
        }
        return Vector3(data[0]/magnitude, data[1]/magnitude, data[2]/magnitude);
    }

    double& x() { return data[0]; }
    double& y() { return data[1]; }
    double& z() { return data[2]; }
    double x() const { return data[0]; }
    double y() const { return data[1]; }
    double z() const { return data[2]; }

    double operator[](int index) const {
        if (index < 0 || index > 2)
            throw std::out_of_range("index out of bounds");

        return data[index];
    }

    double& operator[](int index) {
        if (index < 0 || index > 2)
            throw std::out_of_range("index out of bounds");

        return data[index];
    }

    Vector3 operator+(const Vector3& other) const {
        Vector3 result(data[0] + other.data[0], data[1] + other.data[1], data[2] + other.data[2]);

        return result;
    }

    Vector3 operator-(const Vector3& other) const {
        Vector3 result(data[0] - other.data[0], data[1] - other.data[1], data[2] - other.data[2]);

        return result;
    }

    Vector3 operator-() const {
        return Vector3(-data[0], -data[1], -data[2]);
    }

    Vector3 operator*(double scalar) const {
        Vector3 result(data[0]*scalar, data[1]*scalar, data[2]*scalar);

        return result;
    }

    friend Vector3 operator*(double scalar, const Vector3& v) {
        Vector3 result(v.data[0]*scalar, v.data[1]*scalar, v.data[2]*scalar);

        return result;
    }

    Vector3 operator*(const Vector3& other) const {
        Vector3 result(data[0]*other.data[0], data[1]*other.data[1], data[2]*other.data[2]);

        return result;
    }

    Vector3 operator/(double scalar) const {
        if (!scalar)
            throw std::invalid_argument("division by zero");

        Vector3 result(data[0]/scalar, data[1]/scalar, data[2]/scalar);

        return result;
    }

    friend double dot(const Vector3& v1, const Vector3& v2) {
        return v1.data[0]*v2.data[0] + v1.data[1]*v2.data[1] + v1.data[2]*v2.data[2];
    }

    friend Vector3 cross(const Vector3& v1, const Vector3& v2) {
        Vector3 result;
        result.data[0] = v1.data[1]*v2.data[2] - v1.data[2]*v2.data[1];
        result.data[1] = v1.data[2]*v2.data[0] - v1.data[0]*v2.data[2];
        result.data[2] = v1.data[0]*v2.data[1] - v1.data[1]*v2.data[0];
        return result;
    }

    friend std::ostream& operator<<(std::ostream &out, const Vector3& v) {
        out << "(" << v.data[0] << "," << v.data[1] << "," << v.data[2] << ")";
        return out;
    }

    double magnitude() const {
        return std::sqrt(data[0]*data[0] + data[1]*data[1] + data[2]*data[2]);
    }

    double squaredMagnitude() const {
        return data[0]*data[0] + data[1]*data[1] + data[2]*data[2];
    }

    rgb toRGB() const {
        return {data[0], data[1], data[2]};
    }

};