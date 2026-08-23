cmake_minimum_required(VERSION 3.20)
project(3DViewer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

configure_file(
  ${CMAKE_SOURCE_DIR}/src/core/Config.h.in
  ${CMAKE_BINARY_DIR}/generated/Config.h
)

add_executable(viewer
  src/main.cpp
  src/renderer/Shader.cpp
  src/renderer/DebugDraw.cpp
  src/core/Camera.cpp
  src/core/Picking.cpp
  src/core/Benchmark.cpp
  src/geometry/Mesh.cpp
  src/geometry/BVH.cpp
  src/io/ObjLoader.cpp
  src/scene/SceneObject.cpp
  src/scene/Scene.cpp
)

target_link_libraries(viewer PRIVATE glfw glm::glm)

if(APPLE)
  target_link_libraries(viewer PRIVATE
    "-framework OpenGL"
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
  )
endif()

target_include_directories(viewer PRIVATE src ${CMAKE_BINARY_DIR}/generated)
