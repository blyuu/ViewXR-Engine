cmake_minimum_required(VERSION 3.20)
project(ViewXR LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw)
find_package(OpenGL REQUIRED)

add_library(viewxr_core src/core/core.cpp)
target_include_directories(viewxr_core PUBLIC src/core)

add_library(imgui STATIC
  third_party/imgui/imgui.cpp
  third_party/imgui/imgui_draw.cpp
  third_party/imgui/imgui_tables.cpp
  third_party/imgui/imgui_widgets.cpp
  third_party/imgui/backends/imgui_impl_glfw.cpp
  third_party/imgui/backends/imgui_impl_opengl2.cpp)
target_include_directories(imgui PUBLIC third_party/imgui third_party/imgui/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

add_executable(viewxr src/app/main.cpp src/app/ui_style.cpp)
target_include_directories(viewxr PRIVATE third_party/stb)
target_link_libraries(viewxr PRIVATE viewxr_core imgui OpenGL::GL)
if(MINGW)
  target_link_options(viewxr PRIVATE -static-libgcc -static-libstdc++ -static)
endif()
target_compile_definitions(viewxr PRIVATE VIEWXR_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")

enable_testing()
add_executable(viewxr_core_tests tests/core_tests.cpp)
target_link_libraries(viewxr_core_tests PRIVATE viewxr_core)
add_test(NAME viewxr_core_tests COMMAND viewxr_core_tests)
