#pragma once
#include <string>

namespace stranger_things {

// Model3D owns each texture ID. Meshes keep copies of these records.
struct Texture {
    unsigned int id = 0;
    std::string type;
    std::string path;
};

unsigned int TextureFromFile(const std::string& path);
unsigned int TextureFromMemory(const unsigned char* data, int length);
unsigned int TextureFromPixels(const unsigned char* data, int width, int height);
}
