#ifndef FRAGPACK_HH
#define FRAGPACK_HH

#include <cstdio>
#include <cmath>
#include <format>
#include <fstream>
#include <exception>
#include <string>
#include <numeric>
#include <vector>

// TODO: unix only
#include <unistd.h>
#include <sys/wait.h>

#include "cxxopts.hpp"
#include "raylib.h"

constexpr unsigned FONT_SIZE(unsigned width) { return std::fmax(18, width / 52); }

constexpr unsigned WINDOW_MIN_WIDTH = 320;
constexpr unsigned WINDOW_MIN_HEIGHT = 240;
constexpr Color TRANSPARENT = { 0, 0, 0, 200 };
constexpr float TIMEOUT = 2.5;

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
	static constexpr const char* DEFAULT_LENGTH = "5.0";

	bool loop;
	unsigned width, height;
	double fps, length;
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
			("l,length", "video length", cxxopts::value<double>()->default_value(DEFAULT_LENGTH))
			("loop", "video enable looping", cxxopts::value<bool>())
			("fps", "window target frame-rate", cxxopts::value<double>()->default_value(DEFAULT_FPS))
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
			printf("%s\n", FRAGPACK_NAME " v" FRAGPACK_VERSION);
			std::exit(0);
		}
		// print usage
		if (results.count("help") > 0) {
			printf("%s\n", parser.help().c_str());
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
			.fps = results["fps"].as<double>(),
			.length = results["length"].as<double>(),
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

	static inline constexpr int Center(int axis, int coord) {
		return (axis / 2) - (coord / 2);
	}

	static Fragpack* instance;

	static void _TraceLogCallback(int level, const char* text, va_list args);
	static const char* _TraceLogMsg(const char* text, va_list args);

  	bool is_exiting, is_rendering;
	double time_render, time_status;
	std::vector<StatusEntry> status;

	// TODO: unix only
	pid_t _child_pid;
	int _child_fd[2];

	RenderTexture2D _target;
	Shader _shader;

	double _GetNormalizedTime();
	void _GetInput();

	void _RenderBegin();
	void _RenderFrame();
	void _RenderEnd();

	void _DrawWindow();
	void _DrawTarget();
	void _DrawOverlay();
	void _DrawOverlayProgress(float factor);

  public:
  	unsigned font_size, width, height;
	FragpackOptions opts;

	static Color StatusColor(TraceLogLevel level, unsigned char alpha = 127);
	template<typename... Args>
	void Status(TraceLogLevel level, const char* format, Args... args) {
		status.push_back(StatusEntry {
			.level = level,
			.message = TextFormat(format, args...),
		});
	}
	void StatusClear();

	Fragpack(FragpackOptions options);
	~Fragpack() = default;
	void Reconfigure(FragpackOptions options);

	void Run();
};

#endif
