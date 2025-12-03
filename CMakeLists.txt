cmake_minimum_required(VERSION 3.10)
project(FragPack VERSION 1.0.0 LANGUAGES C CXX)

# === compiler options ===
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED true)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED true)

if(MSVC)
	add_compile_options(/W4)
else()
	add_compile_options(-Wall -Wextra -Wnull-dereference -Wundef)
endif()

# === dependencies ===
find_package(cxxopts CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)

# === build targets ===
add_executable(main ${GLSL_FILE} src/main.cc src/fragpack.cc src/fragpack-desktop.cc)
target_compile_definitions(main PRIVATE
	FRAGPACK_NAME=\"${PROJECT_NAME}\"
	FRAGPACK_VERSION=\"${PROJECT_VERSION}\"
	PLATFORM_DESKTOP=1
)
target_link_libraries(main PRIVATE cxxopts::cxxopts raylib glfw)
if(WIN32)
	target_link_libraries(main PRIVATE winmm)
	target_link_options(main PRIVATE -static-libgcc -static-libstdc++ -static)
endif()

add_custom_command(
    TARGET main
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/src/assets
            $<TARGET_FILE_DIR:main>/assets
)
