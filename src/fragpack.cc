#include "fragpack.hh"

namespace Fragpack {

Application *Application::instance = nullptr;

void Application::_Input()
{
	if (IsKeyPressed(KEY_ENTER)) _RenderBegin();
	if (IsKeyPressed(KEY_SPACE)) throw std::runtime_error("TODO!");
	if (IsKeyPressed(KEY_R)) Reconfigure(opts);
	if (IsKeyPressed(KEY_Q)) is_exiting = true;
	// usage hotkeys
	if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_H)) StatusUsage();
	if (IsKeyPressed(KEY_V)) StatusVersion();
}

// === drawing functions ===

void Application::_DrawOverlayProgress(float factor)
{
	const char *bar_label = TextFormat("%.0f%%", factor * 100);
	int bar_height = font_size * 2;
	int bar_y = CENTER(height, bar_height);
	int bar_width = (width - 32) * factor;

	// draw progress bar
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

void Application::_DrawOverlay()
{
	// draw status messages
	for (size_t i = 0; i < status.size(); i++) {
		auto entry = status[i];
		int y_pos = (height - 32) - ((status.size() - 1 - i) * (font_size + 4));
		unsigned alpha = std::fmin(255, 140 + (i * 33));
		DRAW_FONT(entry.message.c_str(), Vector2{8, (float)y_pos}, STATUS_COLOR(entry.level, alpha));
	}
	if (is_rendering) _DrawOverlayProgress(Uptime() / opts.length);
	// draw rendering stats
	DRAW_FONT(
		TextFormat("fps %d [%.2fs] (%ux%u @ %ux%u)", GetFPS(), Uptime(), opts.width, opts.height, width, height),
		Vector2{8, 8},
		STATUS_COLOR(LOG_DEBUG, 255)
	);
}

void Application::_DrawWindow()
{
	ClearBackground(PALETTE_BG);
	// draw scaled shader texture
	float scale = std::fmin((float)width / opts.width, (float)height / opts.height);
	float scaled_width = opts.width * scale;
	float scaled_height = opts.height * scale;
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

void Application::_DrawTarget()
{
	ClearBackground(BLACK);
	if (_shader.id != 0) {
		float resolution[2] = {(float)opts.width, (float)opts.height};
		float time = Uptime();
		// update shader uniforms
		SetShaderValue(_shader, GetShaderLocation(_shader, "resolution"), resolution, SHADER_UNIFORM_VEC2);
		SetShaderValue(_shader, GetShaderLocation(_shader, "time"), &time, SHADER_UNIFORM_FLOAT);
		// draw shader
		BeginShaderMode(_shader);
		DrawRectangle(0, 0, opts.width, opts.height, BLACK);
		EndShaderMode();
	}
}

// === logging ===

std::string Application::_LogFormat(const char *text, va_list args)
{
	int len = vsnprintf(nullptr, 0, text, args);
	if (len < 0) {
		throw std::runtime_error("[encoding error]");
	}
	std::string buffer(len, '\0');
	if (vsnprintf(buffer.data(), buffer.size() + 1, text, args) > len) {
		throw std::runtime_error("[encoding error]");
	};
	return buffer;
}

void Application::_LogCallback(int level, const char *text, va_list args)
{
	std::string msg = _LogFormat(text, args);
	std::string_view sv = text;
	// forward status messages
	if (level == LOG_WARNING && sv.contains("SHADER:") && sv.contains("Compile error:")) {
		for (const auto &&range : msg | std::views::split('\n')) {
			std::string line(range.begin(), range.end());
			if (!line.empty()) {
				instance->Status(LOG_WARNING, "%s", line.c_str());
			}
		}
	}
	if (level == LOG_WARNING && sv.ends_with("Failed to compile fragment shader code")) {
		instance->Status(LOG_WARNING, "%s", msg.c_str());
	}
	// ignore spam
	if (level == LOG_INFO && sv.ends_with("Pixel data retrieved successfully"))
		return;
	// fallback printf
	printf("%s\n", msg.c_str());
}

// === public ====

Application::Application(Options opts) :
	_font({}),
	_target({}),
	_shader({}),
	is_exiting(false),
	is_rendering(false),
	font_size(FONT_SIZE(opts.width)),
	font_space(FONT_SPACE),
	width(std::max(opts.width, WINDOW_MIN_WIDTH)),
	height(std::max(opts.height, WINDOW_MIN_HEIGHT)),
	time_start(GetTime()),
	time_status(0.0),
	time_render(0.0),
	code_fragment(Application::DEFAULT_FRAGMENT),
	code_vertex(Application::DEFAULT_VERTEX),
	opts(opts)
{
	// create singleton
	if (instance != nullptr) {
		throw std::runtime_error("multiple app instances created!");
	}
	instance = this;
}

void Application::StatusClear() { status.clear(); }

void Application::StatusUsage()
{
	StatusVersion();
	Status(LOG_INFO, "Press 'Enter' to render");
	Status(LOG_INFO, "Press 'R' to reload");
	Status(LOG_INFO, "Press 'Q' to quit");
}

void Application::StatusVersion()
{
	StatusClear();
	Status(LOG_INFO, FRAGPACK_NAME " v" FRAGPACK_VERSION);
}

void Application::Status(TraceLogLevel level, const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	std::string message = _LogFormat(fmt, args);
	va_end(args);

	time_status = GetTime() + TIMEOUT;
	status.push_back(StatusEntry {
		.level = level,
		.message = std::move(message),
	});
}

void Application::Reconfigure(Options options)
{
	if (!IsWindowReady()) {
		return TraceLog(LOG_ERROR, "not ready for configuration!");
	}
	if (_shader.id != 0 && _target.id != 0) {
		Status(LOG_INFO, "Reloading...");
		UnloadShader(_shader);
		UnloadRenderTexture(_target);
	}
	try {
		// re-configure application
		opts = options;
		time_start = GetTime();
		code_fragment = _ReadFile(opts.path_fragment, DEFAULT_FRAGMENT);
		code_vertex = _ReadFile(opts.path_vertex, DEFAULT_VERTEX);
		// re-instantate shader
		_shader = LoadShaderFromMemory(code_vertex.c_str(), code_fragment.c_str());
		_target = LoadRenderTexture(opts.width, opts.height);

		Status(LOG_INFO, "- Fragment '%s' (%zub)",
			!opts.path_fragment.empty()
				? opts.path_fragment.filename().c_str()
				: "{default}",
			code_fragment.size()
		);
		Status(LOG_INFO, "- Vertex '%s' (%zub)",
			!opts.path_vertex.empty()
				? opts.path_vertex.filename().c_str()
				: "{default}",
			code_vertex.size()
		);
	}
	catch(const std::exception& err) {
		Status(LOG_WARNING, "%s", err.what());
	}
}

void Application::Run()
{
	SetTraceLogCallback(_LogCallback);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_TRANSPARENT | FLAG_VSYNC_HINT);
	SetTargetFPS(opts.fps);
	InitWindow(width, height, FRAGPACK_NAME);
	SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);

	// load font (after InitWindow)
	_font = LoadFontEx((opts.path_root / FONT_PATH).c_str(), font_size * 2, nullptr, 0);

	// print usage
	StatusUsage();
	// re-load options
	Reconfigure(opts);

	while (!WindowShouldClose() && !is_exiting) {
		if (IsWindowResized()) {
			height = GetScreenHeight();
			width = GetScreenWidth();
			font_size = FONT_SIZE(width);
		}
		if (!is_rendering) {
			// clear status messages
			if (!status.empty() && time_status < GetTime()) {
				time_status = GetTime() + TIMEOUT / 25;
				status.erase(status.begin());
			}
			// handle input
			_Input();
		}

		// draw shader
		BeginTextureMode(_target);
		_DrawTarget();
		EndTextureMode();

		// draw frame
		BeginDrawing();
		_DrawWindow();
		_DrawOverlay();
		EndDrawing();

		// send frame to ffmpeg if recording
		if (is_rendering) {
			if (Uptime() < opts.length) {
				_RenderFrame();
			}
			else {
				_RenderEnd();
			}
		}
	}

	// free resources
	#if PLATFORM_DESKTOP
	if (_child_pid != 0) {
		TraceLog(LOG_WARNING, "killing child process '%d'!", _child_pid);
		kill(_child_pid, SIGKILL);
		waitpid(_child_pid, NULL, 0);
	}
	#endif
	if (_font.texture.id != 0) UnloadFont(_font);
	if (_shader.id != 0) UnloadShader(_shader);
	if (_target.id != 0) UnloadRenderTexture(_target);

	// close window
	CloseWindow();
}

double Application::Uptime()
{
	return is_rendering
		? (GetTime() - time_render)
		: GetTime() - time_start;
}

}
