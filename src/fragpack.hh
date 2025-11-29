#ifndef FRAGPACK_HH
#define FRAGPACK_HH

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <exception>
#include <vector>

#include "cxxopts.hpp"
#include "raylib.h"

#define FONT_SIZE std::floor(std::max(18, GetScreenWidth() / 52))
#define STATUS_TIMEOUT 1.5

constexpr Color FONT_COLOR_OPAQUE = { 0, 158, 47, 255 };
constexpr Color FONT_COLOR_TRANSPARENT = { 0, 158, 47, 127 };
constexpr Color FONT_COLOR = FONT_COLOR_OPAQUE;
constexpr Color TRANSPARENT = { 0, 0, 0, 200 };

struct FragpackOptions {
	static constexpr const char* DEFAULT_FRAGMENT =
		"#version 100\n"
		"precision highp float;\n"
		"uniform vec2 resolution;\n"
		"uniform float time;\n"
		"void main(void) {\n"
		"       vec2 uv = (2.0 * gl_FragCoord.xy - resolution.xy) / min(resolution.x, resolution.y);\n"
		"       for (float i = 1.0; i < 12.0; ++i) {\n"
		"               uv.x += 0.6 / i * cos(i * 3.0 * uv.y + time);\n"
		"               uv.y += 0.8 / i * cos(i * 1.5 * uv.x + time);\n"
		"       }\n"
		"       gl_FragColor = vec4(vec3(0.1) / abs(sin(time - uv.x - uv.y)), 1.0) * 0.333;\n"
		"}";
	static constexpr const char* DEFAULT_VERTEX =
		"#version 100\n"
		"attribute vec3 vertexPosition;\n"
		"attribute vec2 vertexTexCoord;\n"
		"attribute vec4 vertexColor;\n"
		"uniform mat4 mvp;\n"
		"varying vec2 fragTexCoord;\n"
		"varying vec4 fragColor;\n"
		"void main() {\n"
		"       fragTexCoord = vertexTexCoord;\n"
		"       fragColor = vertexColor;\n"
		"       gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
		"}";
	static constexpr const char* DEFAULT_HEIGHT = "480";
	static constexpr const char* DEFAULT_WIDTH = "640";
	static constexpr const char* DEFAULT_FPS = "30.0";

	unsigned width, height;
	float fps;
	std::string code_fragment, code_vertex;
	std::string path_fragment, path_vertex;

	static inline std::string readfile(const std::string& path) {
		std::ifstream file(path);
		std::stringstream buffer;
		if (!file.is_open()) {
			throw std::runtime_error("Failed to open file: " + path);
		}
		buffer << file.rdbuf();
		return buffer.str();
	}

	static inline FragpackOptions parse(const int argc, const char **argv) {
		cxxopts::Options parser(FRAGPACK_NAME, FRAGPACK_NAME " fragment shader viewer");
		// configure parser
		parser.add_options()
			("frag", "fragment shader path", cxxopts::value<std::string>())
			("vert", "fragment shader path", cxxopts::value<std::string>())
			("H,height", "window height", cxxopts::value<unsigned>()->default_value(DEFAULT_HEIGHT))
			("W,width", "window width", cxxopts::value<unsigned>()->default_value(DEFAULT_WIDTH))
			("fps", "window target frame-rate", cxxopts::value<float>()->default_value(DEFAULT_FPS))
			("h,help", "display this message")
			("v,version", "display the version");
		// configure results
		std::string
			code_fragment = DEFAULT_FRAGMENT,
			code_vertex = DEFAULT_VERTEX,
			path_fragment = "",
			path_vertex = "";
		auto results = parser.parse(argc, argv);
		// print version
		if (results.count("version") > 0) {
			std::cout << FRAGPACK_NAME " v" FRAGPACK_VERSION << std::endl;
			std::exit(0);
		}
		// print usage
		if (results.count("help") > 0) {
			std::cout << parser.help() << std::endl;
			std::exit(0);
		}
		// read files
		if (results["frag"].count() > 0) {
			path_fragment = results["frag"].as<std::string>();
			code_fragment = readfile(path_fragment);
		}
		if (results["vert"].count() > 0) {
			path_vertex = results["vert"].as<std::string>();
			code_vertex = readfile(path_fragment);
		}
		// return parsed result (might throw)
		return FragpackOptions {
			.fps = results["fps"].as<float>(),
			.height = results["height"].as<unsigned>(),
			.width = results["width"].as<unsigned>(),
			.code_fragment = code_fragment,
			.code_vertex = code_vertex,
			.path_fragment = path_fragment,
			.path_vertex = path_vertex,
		};
	};
};

class Fragpack {
  private:
	struct StatusEntry {
		TraceLogLevel level;
		std::string message;
	};

	RenderTexture2D _target;
	Shader _shader;

	double _status_time;
	std::vector<StatusEntry> _status_entries;

	void _DrawWindow();
	void _DrawTarget();
	void _DrawOverlay();

  public:
  	unsigned width, height;
	FragpackOptions opts;

	static Color StatusColor(TraceLogLevel level);

	Fragpack(FragpackOptions options);
	~Fragpack() = default;
	Fragpack* Reconfigure(FragpackOptions options);
	Fragpack* Status(TraceLogLevel level, const char* message);

	void Run();
};

#endif
