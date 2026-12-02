#include "ppm.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>

void writePPM(const std::string& filename, int width, int height, const std::vector<rgb>& image_data) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << " for writing.\n";
        return;
    }

    file << "P3\n" << width << " " << height << "\n255\n";

    // Write pixel data row by row, starting from top-left
    for (int i = 0; i < width * height; ++i) {
        // Clamp values to [0, 255] and round to the nearest integer
        int r = static_cast<int>(std::round(std::max(0.0, std::min(255.0, image_data[i].r))));
        int g = static_cast<int>(std::round(std::max(0.0, std::min(255.0, image_data[i].g))));
        int b = static_cast<int>(std::round(std::max(0.0, std::min(255.0, image_data[i].b))));

        file << r << " " << g << " " << b;
        
        if ((i + 1) % width == 0) {
            file << "\n";
        } else {
            file << " ";
        }
    }

    file.close();
}