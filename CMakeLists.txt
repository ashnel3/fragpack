cmake_minimum_required(VERSION 3.10)
project(fragpack VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED true)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED true)

# === dependencies ===
find_package(cxxopts CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)


# === build targets ===
add_executable(main ${GLSL_FILE} src/main.cc src/fragpack.cc)
target_compile_definitions(main PRIVATE
	FRAGPACK_NAME=\"${PROJECT_NAME}\"
	FRAGPACK_VERSION=\"${PROJECT_VERSION}\"
)
target_link_libraries(main PRIVATE cxxopts::cxxopts raylib glfw)
