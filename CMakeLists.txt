cmake_minimum_required(VERSION 3.22)
project(StrangerThings VERSION 0.1.0 LANGUAGES C CXX)

find_path(GLM_INCLUDE_DIR glm/glm.hpp
    HINTS
        "${CMAKE_CURRENT_SOURCE_DIR}/external/glm"
        "C:/msys64/ucrt64/include"
    DOC "Directory containing the GLM headers"
)

if(NOT GLM_INCLUDE_DIR)
    message(FATAL_ERROR "GLM headers not found.")
endif()

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

add_subdirectory(external/glfw)

# The model-loading lab uses Assimp. Build it locally with the game.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_GLTF_IMPORTER ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_STL_IMPORTER ON CACHE BOOL "" FORCE)
if(APPLE)
    # Assimp's bundled zlib does not compile with recent macOS clang; use the system zlib on Mac.
    set(ASSIMP_BUILD_ZLIB OFF CACHE BOOL "" FORCE)
else()
    set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
endif()
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
add_subdirectory(external/assimp)

find_package(OpenGL REQUIRED)

add_executable(StrangerThings
    src/main.cpp
    tests/member1/smoke.cpp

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
    src/scenes/Environment.cpp

    src/navigation/Player.cpp
    src/navigation/PlayerController.cpp
    src/navigation/Collision.cpp
    src/interactions/InteractionManager.cpp
    src/interactions/InteractiveObject.cpp
    src/interactions/ObjectAnimation.cpp
    src/camera/Camera.cpp
    src/camera/CameraController.cpp

    src/interface/CameraViewPanel.cpp

    src/lighting/ShaderProgram.cpp
    src/lighting/LightingManager.cpp
    src/lighting/AlphabetLightController.cpp
    src/effects/UpsideDownController.cpp
    src/common/stb_image.cpp
    src/audio/miniaudio.cpp
    src/audio/AudioManager.cpp
)

target_compile_features(StrangerThings PRIVATE cxx_std_17)

set_target_properties(StrangerThings PROPERTIES
    CXX_EXTENSIONS OFF
)

target_include_directories(StrangerThings PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include"
)

target_include_directories(StrangerThings SYSTEM PRIVATE
    "${GLM_INCLUDE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/stb"
    "${CMAKE_CURRENT_SOURCE_DIR}/external/miniaudio"
)

target_link_libraries(StrangerThings PRIVATE
    glfw
    OpenGL::GL
    assimp
)

# miniaudio (sound) needs the system audio libraries.
if(APPLE)
    target_link_libraries(StrangerThings PRIVATE
        "-framework CoreFoundation" "-framework CoreAudio" "-framework AudioToolbox")
elseif(UNIX)
    target_link_libraries(StrangerThings PRIVATE dl pthread m)
endif()

target_compile_definitions(StrangerThings PRIVATE
    GLFW_INCLUDE_NONE
    PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MSVC)
    target_compile_options(StrangerThings PRIVATE /W4)
else()
    target_compile_options(StrangerThings PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME member1_smoke COMMAND StrangerThings --smoke-test)
set_tests_properties(member1_smoke PROPERTIES TIMEOUT 120)

if(MINGW)
    get_filename_component(COMPILER_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(runtime libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll)
        if(EXISTS "${COMPILER_BIN}/${runtime}")
            add_custom_command(TARGET StrangerThings POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${COMPILER_BIN}/${runtime}" "$<TARGET_FILE_DIR:StrangerThings>"
                VERBATIM)
        endif()
    endforeach()
endif()

# Runs the production renderer and loaders, not a separate viewer.
add_test(NAME production_lighting COMMAND StrangerThings --lighting-audit)
set_tests_properties(production_lighting PROPERTIES TIMEOUT 120)
