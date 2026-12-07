#include "Texture.h"
#include "OpenGL.h"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <iostream>

namespace stranger_things {

unsigned int TextureFromPixels(const unsigned char* data, int width, int height)
{
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // All images are converted to RGBA, so rows always have four-byte alignment.
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}

unsigned int TextureFromFile(const std::string& path)
{
    int width, height, channels;
    // Assimp flips the UVs, so do not also flip the image.
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!data) {
        std::cerr << "Texture failed to load: " << path << '\n';
        return 0;
    }
    unsigned int texture = TextureFromPixels(data, width, height);
    stbi_image_free(data);
    return texture;
}

unsigned int TextureFromMemory(const unsigned char* bytes, int length)
{
    int width, height, channels;
    unsigned char* data = stbi_load_from_memory(bytes, length, &width, &height, &channels, 4);
    if (!data)
        return 0;
    unsigned int texture = TextureFromPixels(data, width, height);
    stbi_image_free(data);
    return texture;
}
}
