/**
 * @file fragpack.hh
 * @author ashnel3
 * @brief opengl-1.0 shader rendering
 * @version 0.1
 * @date 2025-12-02
 * @copyright Copyright (c) 2025
 *
 * See: README.md for more notes and attributions.
 */

#ifndef FRAGPACK_HH
#define FRAGPACK_HH

#include <cstring>
#include <cstdio>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <exception>
#include <ranges>
#include <string>
#include <string_view>

#include "raylib.h"
#include "fragpack-options.hh"
#include "fragpack-status.hh"

namespace Fragpack {

/**
 * @brief Fragpack application class
 */
class App {
  private:
	/** default fagment shader */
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
	/** default vertex shader */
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
	/** font path */
	static constexpr const char* FONT_PATH = "assets/hack.ttf";
	/** font spacing */
	static constexpr unsigned FONT_SPACE = 0;
	/** minimum window height */
	static constexpr unsigned WINDOW_MIN_WIDTH = 256;
	/** minimum window width */
	static constexpr unsigned WINDOW_MIN_HEIGHT = 256;

	/**
	 * @brief centering macro
	 * @tparam T    - side type
	 * @param axis  - screen axis
	 * @param side  - length of side
	 * @return auto - centered position
	 */
	template <typename T>
	static inline auto CENTER(unsigned axis, T side)
	{
		return (static_cast<float>(axis) / 2) - (static_cast<float>(side) / 2);
	}

	/**
	 * @brief scaled font-size macro
	 * @param axis      - screen axis
	 * @return unsigned - font size
	 */
	static inline unsigned FONT_SIZE(unsigned axis) { return std::fmax(16, axis / 56); }

	/**
	 * @brief pre-customized font macro
	 * @param text     - text
	 * @param position - text position
	 * @param tint     - text tint
	 */
	inline void DRAW_FONT(const char *text, Vector2 position, Color tint = WHITE)
	{
		DrawTextEx(_font, text, position, font_size, FONT_SPACE, tint);
	}

	/**
	 * @brief pre-customized font macro
	 * @param text      - text
	 * @param position  - text position
	 * @param size      - text size
	 * @param tint      - text color
	 */
	inline void DRAW_FONT(const char *text, Vector2 position, int size, Color tint = WHITE)
	{
		DrawTextEx(_font, text, position, size, FONT_SPACE, tint);
	}

	/**
	 * @brief load text file safely
	 * @param path     - file path
	 * @param defaults - default return value
	 * @return const char*
	 */
	inline const char* LOAD_FILE_TEXT(std::filesystem::path& path, const char* defaults) {
		if (path.empty()) {
			return defaults;
		}
		const char* text = LoadFileText(path.string().c_str());
		if (text == nullptr) {
			Status.Print(LOG_ERROR, "Read failed '%s'!", path.string().c_str());
			path = ""; // reset bad path (when default)
			return defaults;
		}
		return text;
	}

	Font _font;
	RenderTexture2D _target;
	Shader _shader;
	const char* _fragment = DEFAULT_FRAGMENT;
	const char* _vertex = DEFAULT_VERTEX;

	#ifdef PLATFORM_DESKTOP
	/**
	 * @brief ffmpeg process pipe
	 */
	FILE* _child_pipe;
	#endif

	/** @brief draw window */
	void _DrawWindow();
	/** @brief draw window overlays (debug stats, progress bar, ...) */
	void _DrawWindowOverlay();
	/** @brief draw render texture (draws shader) */
	void _DrawTarget();

	/**
	 * @brief render setup
	 *
	 * setup pipe and popen ffmpeg.
	 */
	void _RenderBegin();
	/** @brief render single frame */
	void _RenderFrame();
	/** @brief render clean-up */
	void _RenderEnd();

	/** @brief handle input */
	void _Input();
	/** @brief handle logs */
	void _LogCallback(TraceLogLevel level, const char *text, va_list args);

  public:
	/** singleton instance (needed for js-wasm interop) */
	static App *Instance;
	StatusManager Status;

	bool is_exiting, is_rendering;
	unsigned font_size, width, height;
	double time_start, time_status, time_render;
	Options options;

	App(Options options);
	~App() = default;

	/**
	 * @brief reconfigure application
	 * @param options options
	 */
	void Reconfigure(Options options);

	/** @brief Start application loop */
	void Run();

	/**
	 * @brief get relative time
	 * @return double
	 */
	double Time();
};

}
#endif
