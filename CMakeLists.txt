cmake_minimum_required(VERSION 3.10)
project(fragpack VERSION 1.0.0 LANGUAGES C CXX)

set(PROJECT_SOURCES src/main.cc src/fragpack.cc)
set(PROJECT_GENERATED ${CMAKE_BINARY_DIR}/gen)

# === raylib options ===
# https://github.com/raysan5/raylib/wiki/CMake-Build-Options
set(BUILD_SHARED_LIBS OFF)
set(OPENGL_VERSION 1.1)
set(PLATFORM Desktop)

# === compiler options ===
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED true)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED true)

if(MSVC)
	message(FATAL_ERROR "MSVC currently unsupported!")
	# add_compile_options(/W4)
else()
	add_compile_options(-Wall -Wextra -Wnull-dereference -Wundef)
endif()

# === dependencies ===
find_package(cxxopts CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(raylib CONFIG REQUIRED)

# === embed assets ===
set(FONT_HACK_INPUT "${CMAKE_SOURCE_DIR}/src/assets/hack.ttf")
set(FONT_HACK_OUTPUT "${PROJECT_GENERATED}/font_hack.h")
add_custom_command(
	OUTPUT ${FONT_HACK_OUTPUT}
	COMMAND ${CMAKE_COMMAND} -E make_directory "${PROJECT_GENERATED}"
	COMMAND xxd -i -n font_hack "${FONT_HACK_INPUT}" "${FONT_HACK_OUTPUT}"
	DEPENDS ${FONT_HACK_INPUT}
	COMMENT "Embedding hack.ttf"
	VERBATIM
)
add_custom_target(font_hack DEPENDS ${FONT_HACK_OUTPUT})

# === desktop target ===
if (PLATFORM STREQUAL "Desktop")
	add_executable(${PROJECT_NAME} ${PROJECT_SOURCES} src/fragpack-desktop.cc)
	add_dependencies(${PROJECT_NAME} font_hack)
	target_link_libraries(${PROJECT_NAME} PRIVATE cxxopts::cxxopts raylib glfw)
	target_compile_definitions(${PROJECT_NAME} PRIVATE PLATFORM_DESKTOP=true)

	if(WIN32)
		target_link_libraries(${PROJECT_NAME} PRIVATE winmm)
		target_link_options(${PROJECT_NAME} PRIVATE -static-libgcc -static-libstdc++ -static)
	elseif(APPLE)
		target_link_libraries(${PROJECT_NAME} PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
	endif()
endif()

# === common target ===
target_include_directories(${PROJECT_NAME} PRIVATE ${PROJECT_GENERATED})
target_compile_definitions(${PROJECT_NAME} PRIVATE
	FRAGPACK_NAME=\"${PROJECT_NAME}\"
	FRAGPACK_VERSION=\"${PROJECT_VERSION}\"
	OPENGL_VERSION=\"${OPENGL_VERSION}\"
	PLATFORM=\"${PLATFORM}\"
)
