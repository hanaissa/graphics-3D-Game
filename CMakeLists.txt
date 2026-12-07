cmake_minimum_required(VERSION 3.16)
project(StrangerThings VERSION 0.1.0 LANGUAGES C CXX)

find_path(GLM_INCLUDE_DIR glm/glm.hpp
    HINTS "C:/msys64/ucrt64/include"
    DOC "Directory containing the GLM headers")
if(NOT GLM_INCLUDE_DIR)
    message(FATAL_ERROR "GLM headers not found. Install GLM or set GLM_INCLUDE_DIR to its include directory.")
endif()

add_executable(StrangerThings
    src/main.cpp
    src/engine/Application.cpp
    src/engine/InputManager.cpp
    src/graphics/Renderer.cpp
    src/graphics/Model3D.cpp
    src/graphics/Mesh.cpp
    src/graphics/Texture.cpp
    src/scenes/Scene.cpp
    src/scenes/SceneManager.cpp
    src/scenes/Scene1.cpp
    src/scenes/Scene2.cpp
    src/navigation/Player.cpp
    src/navigation/PlayerController.cpp
    src/interactions/InteractionManager.cpp
    src/interactions/InteractiveObject.cpp
    src/camera/Camera.cpp
    src/camera/CameraController.cpp
    src/interface/CameraViewPanel.cpp
    src/lighting/ShaderProgram.cpp
    src/lighting/LightingManager.cpp
    src/effects/UpsideDownController.cpp
    src/common/stb_image.cpp
)
target_compile_features(StrangerThings PRIVATE cxx_std_17)
set_target_properties(StrangerThings PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(StrangerThings PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_include_directories(StrangerThings SYSTEM PRIVATE "${GLM_INCLUDE_DIR}")
target_include_directories(StrangerThings SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/external/stb")
if(MSVC)
    target_compile_options(StrangerThings PRIVATE /W4)
else()
    target_compile_options(StrangerThings PRIVATE -Wall -Wextra -Wpedantic)
endif()
# TODO: Add OpenGL 3.3+, a window/input library, an OpenGL loader,
# model importing and texture loading when implemented.

add_library(game_glad STATIC tests/member3/vendor/glad/src/glad.c)
target_include_directories(game_glad PUBLIC tests/member3/vendor/glad/include)
target_link_libraries(StrangerThings PRIVATE game_glad)
