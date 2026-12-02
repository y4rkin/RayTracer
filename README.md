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

## Features

### Geometric Primitives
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


