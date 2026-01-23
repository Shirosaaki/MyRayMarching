cmake_minimum_required(VERSION 3.14)
project(MyRayMarching LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(raytracer
    src/main.cpp
    src/Math.cpp
    src/Camera.cpp
    src/Scene.cpp
    src/SceneLoader.cpp
    src/Sphere.cpp
    src/Plane.cpp
    src/Cylinder.cpp
    src/Cone.cpp
    src/Triangle.cpp
    src/Mesh.cpp
    src/OBJLoader.cpp
    src/SDFPrimitive.cpp
    src/Texture.cpp
    src/BVH.cpp
    src/Renderer.cpp
    src/Image.cpp
)

target_include_directories(raytracer PRIVATE include)

target_link_libraries(raytracer PRIVATE sfml-graphics sfml-window sfml-system)

if (WIN32)
    target_compile_definitions(raytracer PRIVATE _USE_MATH_DEFINES)
endif()
