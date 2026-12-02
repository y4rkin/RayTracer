# RayTracer
![C++11](https://img.shields.io/badge/Language-C%2B%2B11-blue.svg)
![Build](https://img.shields.io/badge/Build-Makefile-brightgreen.svg)
![Platform](https://img.shields.io/badge/Platform-POSIX-orange.svg)
![Bash](https://img.shields.io/badge/Shell-Bash-4EAA25.svg?logo=gnubash&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-lightgrey.svg)

A multi-threaded CPU ray tracer implemented in C++11 from scratch. It simulates the physical propagation of light in 3D scenes, supporting arbitrary triangle meshes, finite closed cylinders, spheres, infinite planes, shading, recursive specular reflections, hard shadows, and camera models.

---

## Gallery

| Car | Bunny with Planes |
|:---:|:---:|
| ![Car](output/car.ppm) | ![Bunny with Planes](output/bunny_with_plane.ppm) |

| Mirror Spheres | Cornell Box |
|:---:|:---:|
| ![Mirror Spheres](output/mirror_spheres.ppm) | ![Cornell Box](output/cornellbox.ppm) |

| Killeroo | Finite Cylinders |
|:---:|:---:|
| ![Killeroo](output/killeroo.ppm) | ![Cylinders](output/cylinder.ppm) |

---
## Lighting and Shading Model

The renderer uses a local illumination model combining ambient, diffuse, and specular components. Point lights contribute according to their distance and orientation relative to the surface, while visibility is determined through shadow ray intersection tests.

### Ambient Shading

Ambient illumination provides a constant contribution independent of the surface orientation or the position of light sources.

\[
L_a = k_a \odot I_a
\]

where \(k_a\) is the material's ambient reflectance coefficient and \(I_a\) is the scene's ambient light intensity. The operator \(\odot\) denotes component-wise RGB multiplication.

### Lambertian (Diffuse) Shading

Diffuse reflection models the interaction of light with matte surfaces. According to Lambert's cosine law, the reflected intensity is proportional to the cosine of the angle between the surface normal and the incoming light direction.

\[
L_d =
\frac{k_d \odot I}{r^2}
\max(0,\mathbf{n}\cdot\mathbf{l})
\]

where \(k_d\) is the diffuse reflectance coefficient, \(I\) is the point light's intensity, \(r\) is the distance from the surface point to the light source, and \(\mathbf{n}\) and \(\mathbf{l}\) are the unit surface normal and light direction, respectively.

Since both vectors are normalized, their dot product directly gives \(\cos\theta\). The maximum operation prevents light from contributing to surfaces facing away from the source. The inverse-square term accounts for the attenuation of light intensity with distance.

### Blinn–Phong Specular Shading

Specular highlights are computed using the Blinn–Phong reflection model. Instead of directly comparing the reflected light direction with the viewing direction, the model uses a halfway vector:

\[
\mathbf{h} =
\frac{\mathbf{v}+\mathbf{l}}
{\|\mathbf{v}+\mathbf{l}\|}
\]

The resulting specular contribution is:

\[
L_s =
\frac{k_s \odot I}{r^2}
\max(0,\mathbf{n}\cdot\mathbf{h})^p
\]

where \(k_s\) is the specular reflectance coefficient, \(\mathbf{v}\) is the unit viewing direction, and \(p\) is the material's Phong exponent.

The exponent controls the sharpness of the highlight: larger values produce smaller and more concentrated highlights, while smaller values produce broader ones.

### Multiple Point Lights

For a scene containing \(N\) point light sources, the diffuse and specular contributions are accumulated independently for each light. Including ambient illumination, the resulting local shading model is:

\[
L =
k_a \odot I_a +
\sum_{i=1}^{N}
V_i
\left[
\frac{k_d \odot I_i}{r_i^2}
\max(0,\mathbf{n}\cdot\mathbf{l}_i)
+
\frac{k_s \odot I_i}{r_i^2}
\max(0,\mathbf{n}\cdot\mathbf{h}_i)^p
\right]
\]

where \(I_i\), \(r_i\), \(\mathbf{l}_i\), and \(\mathbf{h}_i\) denote the intensity, distance, light direction, and halfway vector of the \(i\)-th light source, respectively.

The visibility factor \(V_i\) is binary: it is 1 when the light source is visible from the surface point and 0 when an intersection along the shadow ray occludes it. Shadow rays are tested against the scene geometry to determine this visibility.

### Recursive Specular Reflection

Perfect mirror reflection is modeled using the reflection of the incoming ray about the surface normal. Given a normalized incoming ray direction \(\mathbf{d}\) and a normalized surface normal \(\mathbf{n}\), the reflected direction is:

\[
\mathbf{r} =
\mathbf{d} -
2(\mathbf{d}\cdot\mathbf{n})\mathbf{n}
\]

The reflected ray is traced recursively, allowing it to intersect other objects and contribute their computed radiance to the original surface:

\[
L_{\text{mirror}} =
k_m \odot L_{\text{recursive}}(\mathbf{p},\mathbf{r})
\]

where \(k_m\) is the material's mirror reflectance RGB coefficient, \(\mathbf{p}\) is the reflection ray's origin, and \(L_{\text{recursive}}\) is the radiance returned by tracing the reflected ray.

Recursion is bounded by a configurable maximum depth. To prevent self-intersections and numerical artifacts, secondary rays are spawned from a slightly offset position along the surface normal.

## Geometric Primitives
* **Arbitrary Triangle Meshes**: Efficient barycentric coordinates computation via Möller–Trumbore ray-triangle intersection.
* **Finite Right Circular Cylinders**: Analytical intersection with both the lateral tube surface and the two circular end caps ($\pm h/2$ along cylinder axis).
* **Spheres**: Exact quadratic ray-sphere intersection with boundary/exit root tracking.
* **Infinite Planes**: Defined by an arbitrary center point and outward-facing normal.
---

## Project Structure
```text
.
├── nlohmann/           # Header-only JSON library
├── inputs/             # Sample scene definition files (JSON)
├── outputs/            # Reference rendered PPM images
├── Makefile            # Build configuration with optimization flags (-O3)
├── main.cpp            # Core ray tracing routine, thread worker pool, and shading logic
├── types.h             # Geometric surfaces (Sphere, Plane, Triangle, Cylinder), HitRecord, Ray, Material
├── vector3.h           # 3D Vector math library (dot, cross, normalization, scalar ops) and RGB struct
├── parser.h / .cpp     # Scene deserialization and vertex/face unpacker
├── ppm.h / .cpp        # PPM (P3) format serializer with color clamping
├── runall.sh           # Shell script to batch render all scenes in inputs/
└── nlohmann/           # Header-only JSON library
```
JSON scene parsing and deserialization are implemented using [nlohmann/json](https://github.com/nlohmann/json), a convenient header-only JSON library for C++.

---

## Setup

### Prerequisites
* A C++ compiler supporting C++11 (e.g., `g++` 4.8+)
* `make`
* POSIX Threads library (`pthread`)

### Building
Compile with optimization flags (`-O3 -Wall -std=c++11 -pthread`):
```bash
make
```

### Running Scenes
Render any JSON scene file:
```bash
./raytracer inputs/car.json
```
The output PPM image will be generated in the root directory as specified in the scene file (e.g., `Car.ppm`, `Car_front.ppm`).

To specify a custom number of worker threads:
```bash
RAYTRACER_THREADS=8 ./raytracer inputs/car.json
```
---

## Scene Configuration Format

Scenes are structured as JSON files. A high-level overview of the schema:

```json
{
  "Scene": {
    "BackgroundColor": "R G B",
    "ShadowRayEpsilon": "0.001",
    "MaxRecursionDepth": "6",
    "Cameras": {
      "Camera": [
        {
          "Position": "X Y Z",
          "Gaze": "X Y Z",
          "Up": "X Y Z",
          "NearPlane": "Left Right Bottom Top",
          "NearDistance": "Distance",
          "ImageResolution": "Width Height",
          "ImageName": "output.ppm"
        }
      ]
    },
    "Lights": {
      "AmbientLight": "R G B",
      "PointLight": [
        {
          "Position": "X Y Z",
          "Intensity": "R G B"
        }
      ]
    },
    "Materials": {
      "Material": [
        {
          "_type": "mirror",
          "AmbientReflectance": "R G B",
          "DiffuseReflectance": "R G B",
          "SpecularReflectance": "R G B",
          "MirrorReflectance": "R G B",
          "PhongExponent": "Exponent"
        }
      ]
    },
    "VertexData": {
      "data": "x1 y1 z1 x2 y2 z2 ..."
    },
    "Objects": {
      "Mesh": [ ... ],
      "Triangle": [ ... ],
      "Sphere": [ ... ],
      "Plane": [ ... ],
      "Cylinder": [ ... ]
    }
  }
}
```
---

## License

This project is licensed under the [MIT License](LICENSE).


