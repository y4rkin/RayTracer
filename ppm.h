#pragma once
#include <string>
#include <vector>
#include <vector3.h>

void writePPM(const std::string &filename, int width, int height, const std::vector<rgb> &image_data);