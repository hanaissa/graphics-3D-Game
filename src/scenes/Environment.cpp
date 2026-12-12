#include "Environment.h"
#include "../common/Transform.h"
#include "../lighting/ShaderProgram.h"
#include "../graphics/Texture.h"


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

    Environment::Environment() : cube(cubeVertices(), cubeIndices()) {forestTexture = TextureFromFile(PROJECT_ROOT "/assets/scene2/ground/forest_ground.png");}

        void Environment::drawBox(const ShaderProgram &shader, glm::vec3 position, glm::vec3 size,glm::vec3 color,unsigned int texture) const{
        Transform transform;
        transform.position = position;
        transform.scale = size;
        shader.setMat4("model", transform.getModelMatrix());
        shader.setBool("hasDiffuseMap", texture != 0);
        shader.setBool("hasSpecularMap", false);
        shader.setVec3("material.diffuseColor", color);
        shader.setVec3("objectTint", glm::vec3(1.0f));
        shader.setFloat("material.shininess", 16.0f);
        shader.setVec3("material.emissionColor", glm::vec3(0.0f));
        shader.setFloat("material.emissionIntensity", 0.0f);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        cube.Draw();
    }

    void Environment::draw(const ShaderProgram &shader, const WorldBounds &bounds, bool outdoor, glm::vec3 eye) const
    {
        float width = bounds.maxX - bounds.minX;
        float depth = bounds.maxZ - bounds.minZ;
        float x = (bounds.minX + bounds.maxX) * 0.5f;
        float z = (bounds.minZ + bounds.maxZ) * 0.5f;
        if (outdoor) {
        drawBox(shader, {x, -0.1f, z},{width, 0.2f, depth},glm::vec3(1.0f), forestTexture);}
        else {
        drawBox(shader, {x, -0.1f, z}, {width, 0.2f, depth},glm::vec3(0.32f, 0.19f, 0.10f));}
        glm::vec3 wallColor = outdoor ? glm::vec3(0.18f, 0.17f, 0.15f) : glm::vec3(0.52f, 0.44f, 0.30f);
        float height = outdoor ? 0.6f : 3.0f;
        drawBox(shader, {x, height / 2, bounds.minZ}, {width, height, 0.2f}, wallColor);
        drawBox(shader, {bounds.minX, height / 2, z}, {0.2f, height, depth}, wallColor);
        // Open the near wall when an overview camera looks in from outside.
        if (eye.x <= bounds.maxX)
        {
            drawBox(shader, {bounds.maxX, height / 2, z},
                    {0.2f, height, depth}, wallColor);
        }
        if (eye.z <= bounds.maxZ){
            drawBox(shader, {x, height / 2, bounds.maxZ},{width, height, 0.2f}, wallColor);
        }
        if (!outdoor)
        {
            // Narrow strips suggest wooden floorboards without extra assets.
            for (float boardX = bounds.minX; boardX < bounds.maxX; boardX += 0.6f)
                drawBox(shader, {boardX, 0.002f, z}, {0.015f, 0.004f, depth}, {0.12f, 0.08f, 0.05f});
        }
    }
}
