cmake_minimum_required(VERSION 3.20)
project(GraphicsGame LANGUAGES CXX)

# Skeleton only: add the lab graphics dependencies when implementation starts.
set(GAME_SOURCES
    src/camera/Camera.cpp
    src/camera/CameraController.cpp
    src/camera/CameraModes.cpp
    src/camera/CameraTransition.cpp
    src/entities/Entity.cpp
    src/entities/InteractiveObject.cpp
    src/entities/Player.cpp
    src/Game.cpp
    src/graphics/Mesh.cpp
    src/graphics/Model.cpp
    src/graphics/Texture.cpp
    src/lighting/DirectionalLight.cpp
    src/lighting/PointLight.cpp
    src/lighting/SpotLight.cpp
    src/main.cpp
    src/Renderer.cpp
    src/Shader.cpp
    src/systems/AnimationController.cpp
    src/systems/CollisionSystem.cpp
    src/systems/HorrorController.cpp
    src/systems/InteractionSystem.cpp
    src/systems/LightingSystem.cpp
    src/systems/PlayerController.cpp
    src/ui/UI.cpp
    src/ui/ViewButtons.cpp
    src/utils/ResourceManager.cpp
    src/world/Environment.cpp
    src/world/Scene.cpp
    src/world/SceneManager.cpp
)

file(GLOB_RECURSE GAME_HEADERS CONFIGURE_DEPENDS src/*.h)
add_executable(GraphicsGame ${GAME_SOURCES} ${GAME_HEADERS})
target_compile_features(GraphicsGame PRIVATE cxx_std_17)
set_target_properties(GraphicsGame PROPERTIES CXX_EXTENSIONS OFF)
target_include_directories(GraphicsGame PRIVATE src include external/include external)

# Keep generated Visual Studio projects organized like the source folders.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "Source" FILES
    ${GAME_SOURCES} ${GAME_HEADERS}
)
