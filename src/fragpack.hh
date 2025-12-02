#ifndef FRAGPACK_HH
#define FRAGPACK_HH

#include <cmath>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#ifdef PLATFORM_DESKTOP
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "raylib.h"

namespace Fragpack {

struct Options {
  private:
	static constexpr const char *DEFAULT_HEIGHT = "480";
	static constexpr const char *DEFAULT_WIDTH = "640";
	static constexpr const char *DEFAULT_FPS = "30.0";
	static constexpr const char *DEFAULT_LENGTH = "5.0";

  public:
	bool loop;
	unsigned width, height;
	double fps, length;
	std::filesystem::path path_root, path_fragment, path_vertex;

	static Options parse(const int argc, const char **argv);
};

class Application {
  private:
	struct StatusEntry {
		TraceLogLevel level;
		std::string message;
	};

	static constexpr const char *DEFAULT_FRAGMENT =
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
	static constexpr const char *DEFAULT_VERTEX =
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
	static constexpr const char *FONT_PATH = "assets/hack.ttf";
	static constexpr unsigned FONT_SPACE = 0;
	static constexpr unsigned WINDOW_MIN_WIDTH = 256;
	static constexpr unsigned WINDOW_MIN_HEIGHT = 256;
	static constexpr float TIMEOUT = 5.0;
	static constexpr Color PALETTE_BG = {0, 0, 0, 200};

	// child process
	#ifdef PLATFORM_DESKTOP
	pid_t _child_pid;
	int _child_fd[2];
	#endif
	// rendering resources
	Font _font;
	RenderTexture2D _target;
	Shader _shader;

	template <typename T>
	static inline constexpr auto CENTER(unsigned axis, T coord)
	{
		return (static_cast<float>(axis) / 2) - (static_cast<float>(coord) / 2);
	}

	static inline constexpr unsigned FONT_SIZE(unsigned width) { return std::fmax(16, width / 56); }

	static constexpr Color STATUS_COLOR(TraceLogLevel level, unsigned char alpha = 127)
	{
		switch (level) {
		case LOG_DEBUG:
		case LOG_TRACE:
			return {0, 158, 47, alpha};
		case LOG_WARNING:
			return {255, 161, 0, alpha};
		case LOG_FATAL:
		case LOG_ERROR:
			return {230, 41, 55, alpha};
		default:
			return {255, 255, 255, alpha};
		}
	}

	inline void DRAW_FONT(const char *text, Vector2 position, Color tint = WHITE)
	{
		DrawTextEx(_font, text, position, font_size, font_space, tint);
	}
	inline void DRAW_FONT(const char *text, Vector2 position, int font_size, Color tint = WHITE)
	{
		DrawTextEx(_font, text, position, font_size, font_space, tint);
	}

	static std::string _LogFormat(const char *text, va_list args);
	static void _LogCallback(int level, const char *text, va_list args);

	std::string _ReadFile(std::filesystem::path& path, const char *defaults);
	void _DrawWindow();
	void _DrawTarget();
	void _DrawOverlay();
	void _DrawOverlayProgress(float factor);

	void _Input();
	void _RenderBegin();
	void _RenderFrame();
	void _RenderEnd();

  public:
  	// singleton instance
	static Application *instance;

	bool is_exiting, is_rendering;
	unsigned font_size, font_space, width, height;
	double time_start, time_status, time_render;
	std::string code_fragment, code_vertex;
	Options opts;
	std::vector<StatusEntry> status;

	Application(Options options);
	~Application() = default;

	void Reconfigure(Options options);
	void Run();
	void Status(TraceLogLevel level, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
	void StatusClear();
	void StatusUsage();
	void StatusVersion();
	double Uptime();
};

}
#endif
