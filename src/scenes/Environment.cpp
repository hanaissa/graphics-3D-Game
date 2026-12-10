#include "Environment.h"
#include "../common/Transform.h"
#include "../lighting/ShaderProgram.h"

namespace stranger_things
{
    namespace
    {
        std::vector<Vertex> cubeVertices()
        {
            // Four corners per face. Normals and UVs are separate on each face.
            const glm::vec3 corners[6][4] = {
                {{-0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}},
                {{0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}},
                {{-0.5f, -0.5f, -0.5f}, {-0.5f, -0.5f, 0.5f}, {-0.5f, 0.5f, 0.5f}, {-0.5f, 0.5f, -0.5f}},
                {{0.5f, -0.5f, 0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}},
                {{-0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, 0.5f}, {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f}},
                {{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, 0.5f}, {-0.5f, -0.5f, 0.5f}}};
            const glm::vec3 normals[] = {{0, 0, 1}, {0, 0, -1}, {-1, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
            const glm::vec2 uv[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
            std::vector<Vertex> vertices;
            for (int face = 0; face < 6; ++face)
                for (int corner = 0; corner < 4; ++corner)
                    vertices.push_back({corners[face][corner], normals[face], uv[corner]});
            return vertices;
        }

        std::vector<unsigned int> cubeIndices()
        {
            std::vector<unsigned int> indices;
            for (unsigned int face = 0; face < 6; ++face)
            {
                unsigned int n = face * 4;
                for (unsigned int index : {n, n + 1, n + 2, n, n + 2, n + 3})
                    indices.push_back(index);
            }
            return indices;
        }
    }

    Environment::Environment() : cube(cubeVertices(), cubeIndices()) {}

    void Environment::drawBox(const ShaderProgram &shader, glm::vec3 position,
                              glm::vec3 size, glm::vec3 color) const
    {
        Transform transform;
        transform.position = position;
        transform.scale = size;
        shader.setMat4("model", transform.getModelMatrix());
        shader.setBool("hasDiffuseMap", false);
        shader.setBool("hasSpecularMap", false);
        shader.setVec3("material.diffuseColor", color);
        shader.setVec3("objectTint", glm::vec3(1.0f));
        shader.setFloat("material.shininess", 16.0f);
        shader.setVec3("material.emissionColor", glm::vec3(0.0f));
        shader.setFloat("material.emissionIntensity", 0.0f);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        cube.Draw();
    }

    void Environment::draw(const ShaderProgram &shader, const WorldBounds &bounds, bool outdoor, glm::vec3 eye) const
    {
        float width = bounds.maxX - bounds.minX;
        float depth = bounds.maxZ - bounds.minZ;
        float x = (bounds.minX + bounds.maxX) * 0.5f;
        float z = (bounds.minZ + bounds.maxZ) * 0.5f;
        drawBox(shader, {x, -0.1f, z}, {width, 0.2f, depth},
                outdoor ? glm::vec3(0.17f, 0.21f, 0.13f) : glm::vec3(0.32f, 0.19f, 0.10f));
        glm::vec3 wallColor = outdoor ? glm::vec3(0.18f, 0.17f, 0.15f) : glm::vec3(0.52f, 0.44f, 0.30f);
        float height = outdoor ? 0.6f : 3.0f;
        drawBox(shader, {x, height / 2, bounds.minZ}, {width, height, 0.2f}, wallColor);
        drawBox(shader, {bounds.minX, height / 2, z}, {0.2f, height, depth}, wallColor);
        if (outdoor || eye.x <= bounds.maxX)
        {
            drawBox(shader, {bounds.maxX, height / 2, z},
                    {0.2f, height, depth}, wallColor);
        }
        if (outdoor || eye.z <= bounds.maxZ){
            drawBox(shader, {x, height / 2, bounds.maxZ},{width, height, 0.2f}, wallColor);
        }
        if (outdoor)
        {
            // Simple tree trunks around the clearing.
            for (float treeX : {-7.5f, 7.5f})
                for (float treeZ : {-5.0f, 0.0f, 5.0f})
                {
                    drawBox(shader, {treeX, 1.7f, treeZ}, {0.45f, 3.4f, 0.45f}, {0.15f, 0.10f, 0.07f});
                    drawBox(shader, {treeX, 3.5f, treeZ}, {2.0f, 1.3f, 2.0f}, {0.09f, 0.18f, 0.10f});
                }
        }
        else
        {
            // Narrow strips suggest wooden floorboards without extra assets.
            for (float boardX = bounds.minX; boardX < bounds.maxX; boardX += 0.6f)
                drawBox(shader, {boardX, 0.002f, z}, {0.015f, 0.004f, depth}, {0.12f, 0.08f, 0.05f});
        }
    }
}
