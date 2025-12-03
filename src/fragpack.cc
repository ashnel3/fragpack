/**
 * @file fragpack.hh
 * @author ashnel3
 * @brief opengl-1.0 shader rendering
 * @version 0.1
 * @date 2025-12-02
 * @copyright Copyright (c) 2025
 */

#include "fragpack.hh"

namespace Fragpack {

App *App::Instance = nullptr;

void App::_Input()
{
	if (IsKeyPressed(KEY_ENTER)) _RenderBegin();
	if (IsKeyPressed(KEY_R)) Reconfigure(options);
	if (IsKeyPressed(KEY_Q)) is_exiting = true;
	// usage hotkeys
	if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_H)) Status.Usage();
	if (IsKeyPressed(KEY_V)) Status.Version();
	// TODO: pause hotkey
	// if (IsKeyPressed(KEY_SPACE)) throw std::runtime_error("TODO: pausing!");
}

// === drawing ===

void App::_DrawWindowOverlay()
{
	// draw status messages
	for (size_t i = 0; i < Status.size; i++) {
		auto entry = Status.entries[i];
		int y_pos = (height - 32) - ((Status.size - 1 - i) * (font_size + 4));
		int alpha = 255 - (i * 10);
		DRAW_FONT(entry.message.c_str(), Vector2{8, (float)y_pos}, Status.LevelColor(entry.level, std::fmax(100, alpha)));
	}
	// draw progress bar
	if (is_rendering) {
		float factor = Time() / options.length;
		const char *bar_label = TextFormat("%.0f%%", factor * 100);
		int bar_height = font_size * 2;
		int bar_y = CENTER(height, bar_height);
		int bar_width = (width - 32) * factor;
		DrawRectangle(8, bar_y, width - 16, bar_height, WHITE);
		DrawRectangle(12, bar_y + 4, bar_width, bar_height - 8, LIME);
		DRAW_FONT(
			bar_label,
			Vector2{
				CENTER(width, MeasureText(bar_label, font_size)),
				CENTER(bar_height, font_size) + bar_y,
			},
			BLACK
		);
	}
	// draw rendering stats
	DRAW_FONT(
		TextFormat("fps %d [%.2fs] (%ux%u @ %ux%u)", GetFPS(), Time(), options.width, options.height, width, height),
		Vector2{8, 8},
		Status.LevelColor(LOG_DEBUG, 255)
	);
}

void App::_DrawWindow()
{
	ClearBackground(Color {0, 0, 0, 200});
	// draw scaled shader texture
	float scale = std::fmin((float)width / options.width, (float)height / options.height);
	float scaled_width = options.width * scale;
	float scaled_height = options.height * scale;
	float offset_x = (width - scaled_width) / 2.0f;
	float offset_y = (height - scaled_height) / 2.0f;
	DrawTexturePro(
		_target.texture,
		Rectangle{0, 0, (float)_target.texture.width, -(float)_target.texture.height},
		Rectangle{offset_x, offset_y, scaled_width, scaled_height},
		Vector2{0, 0},
		0,
		WHITE
	);
}

void App::_DrawTarget()
{
	ClearBackground(BLACK);
	if (_shader.id != 0) {
		float resolution[2] = {(float)options.width, (float)options.height};
		float time = Time();
		// update shader uniforms
		SetShaderValue(_shader, GetShaderLocation(_shader, "resolution"), resolution, SHADER_UNIFORM_VEC2);
		SetShaderValue(_shader, GetShaderLocation(_shader, "time"), &time, SHADER_UNIFORM_FLOAT);
		// draw shader
		BeginShaderMode(_shader);
		DrawRectangle(0, 0, options.width, options.height, BLACK);
		EndShaderMode();
	}
}

// === logging ===

void App::_LogCallback(TraceLogLevel level, const char *text, va_list args)
{
	std::string msg = Status.Format(text, args);
	std::string_view sv = text;
	// forward status messages
	if (level == LOG_WARNING && sv.contains("SHADER:") && sv.contains("Compile error:")) {
		for (const auto &&range : sv | std::views::split('\n')) {
			std::string line(range.begin(), range.end());
			if (!line.empty()) {
				Status.Print(LOG_WARNING, "%s", line.c_str());
			}
		}
	}
	if (level == LOG_WARNING && sv.ends_with("Failed to compile fragment shader code")) {
		Status.Print(LOG_WARNING, "%s", msg.c_str());
	}
	// ignore spam
	if (level == LOG_INFO && sv.ends_with("Pixel data retrieved successfully"))
		return;
	// fallback printf
	printf("[%s] %s\n", Status.LevelName(level), msg.c_str());
}

// === public ====

App::App(Options options) :
	_font({}),
	_target({}),
	_shader({}),
	is_exiting(false),
	is_rendering(false),
	font_size(FONT_SIZE(options.width)),
	width(std::max(options.width, WINDOW_MIN_WIDTH)),
	height(std::max(options.height, WINDOW_MIN_HEIGHT)),
	time_start(GetTime()),
	time_status(0.0),
	time_render(0.0),
	options(options)
{
	// create singleton
	if (Instance != nullptr) {
		throw std::runtime_error("multiple app instances created!");
	}
	Instance = this;
}

void App::Reconfigure(Options _options)
{
	if (!IsWindowReady()) {
		return TraceLog(LOG_ERROR, "not ready for configuration!");
	} else {
		options = _options;
		time_start = GetTime();
	}
	// free shader resources
	if (_shader.id != 0 && _target.id != 0) {
		UnloadShader(_shader);
		UnloadRenderTexture(_target);
	}
	// free text resources
	if (_fragment != DEFAULT_FRAGMENT) {
		UnloadFileText(const_cast<char*>(_fragment));
	}
	if (_vertex != DEFAULT_VERTEX) {
		UnloadFileText(const_cast<char*>(_vertex));
	}

	// re-instantiate shader
	_fragment = LOAD_FILE_TEXT(options.path_fragment, DEFAULT_FRAGMENT);
	_vertex = LOAD_FILE_TEXT(options.path_vertex, DEFAULT_VERTEX);
	_shader = LoadShaderFromMemory(_vertex, _fragment);
	_target = LoadRenderTexture(options.width, options.height);

	// update window state
	SetTargetFPS(options.fps);

	// print load status
	Status.Print(LOG_INFO, "Loaded...");
	Status.Print(LOG_INFO, "- Fragment '%s' (%llub)",
		!options.path_fragment.empty()
			? options.path_fragment.filename().string().c_str()
			: "{default}",
		static_cast<uint64_t>(strlen(_fragment))
	);
	Status.Print(LOG_INFO, "- Vertex '%s' (%llub)",
		!options.path_vertex.empty()
			? options.path_vertex.filename().string().c_str()
			: "{default}",
		static_cast<uint64_t>(strlen(_vertex))
	);
}

void App::Run()
{
	#include "font_hack.h"

	SetTraceLogCallback([](int level, const char *text, va_list args) {
		Instance->_LogCallback(static_cast<TraceLogLevel>(level), text, args);
	});
	SetTargetFPS(options.fps);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_TRANSPARENT | FLAG_VSYNC_HINT);
	InitWindow(width, height, FRAGPACK_NAME);
	SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);

	// load font (after InitWindow)
	_font = LoadFontFromMemory(".ttf", font_hack, font_hack_len, font_size * 2, nullptr, 0);

	// print usage
	Status.Usage();

	// re-load options
	Reconfigure(options);

	while (!WindowShouldClose() && !is_exiting) {
		if (IsWindowResized()) {
			height = GetScreenHeight();
			width = GetScreenWidth();
			font_size = FONT_SIZE(width);
		}
		if (!is_rendering) {
			// clear status messages
			Status.Timeout();
			// handle input
			_Input();
		}

		// draw shader
		BeginTextureMode(_target);
		{
			_DrawTarget();
		}
		EndTextureMode();

		// draw window
		BeginDrawing();
		{
			_DrawWindow();
			_DrawWindowOverlay();
		}
		EndDrawing();

		// send target frame to ffmpeg if rendering
		if (is_rendering) {
			if (Time() < options.length) {
				_RenderFrame();
			} else {
				_RenderEnd();
			}
		}
	}

	// free resources
	#ifdef PLATFORM_DESKTOP
	if (_child_pipe != nullptr) {
		TraceLog(LOG_WARNING, "Force closing ffmpeg process!");
		pclose(_child_pipe);
		_child_pipe = nullptr;
	}
	#endif
	if (_font.texture.id != 0) UnloadFont(_font);
	if (_shader.id != 0) UnloadShader(_shader);
	if (_target.id != 0) UnloadRenderTexture(_target);

	// close window
	CloseWindow();
}

double App::Time()
{
	return is_rendering
		? (GetTime() - time_render)
		: GetTime() - time_start;
}

}
