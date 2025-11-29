#include "fragpack.hh"

Fragpack* Fragpack::instance = nullptr;

double Fragpack::_GetNormalizedTime() {
	return is_rendering
		? (GetTime() - time_render)
		: GetTime() - time_start;
}

void Fragpack::_GetInput() {
	if (IsKeyPressed(KEY_ENTER)) _RenderBegin();
	if (IsKeyPressed(KEY_SPACE)) throw std::runtime_error("TODO!");
	if (IsKeyPressed(KEY_R)) Reconfigure(opts);
	if (IsKeyPressed(KEY_Q)) is_exiting = true;
	// usage hotkeys
	if (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_H)) StatusUsage();
	if (IsKeyPressed(KEY_V)) StatusVersion();
}

/// === private drawing fns ===

void Fragpack::_DrawOverlayProgress(float factor) {
	const char* bar_label = TextFormat("%.0f%%", factor * 100);
	int bar_height = font_size * 2;
	int bar_y = Center(height, bar_height);
	int bar_width = (width - 32) * factor;

	// draw progress bar
	DrawRectangle(8, bar_y, width - 16, bar_height, WHITE);
	DrawRectangle(12, bar_y + 4, bar_width, bar_height - 8, LIME);
	DrawTextEx(
		_font,
		bar_label,
		Vector2 {
			(float)Center(width, MeasureText(bar_label, font_size)),
			(float)Center(bar_height, font_size) + bar_y,
		},
		font_size,
		font_space,
		BLACK
	);
}

void Fragpack::_DrawOverlay() {
	// draw status messages
	for (size_t i = 0; i < status.size(); i++) {
		auto entry = status[i];
		int y_pos = (height - 32) - ((status.size() - 1 - i) * (font_size + 4));
		unsigned alpha = std::fmin(255, 140 + (i * 33));
		DrawTextEx(
			_font,
			entry.message.c_str(),
			Vector2{8, (float)y_pos},
			font_size,
			font_space,
			StatusColor(entry.level, alpha)
		);
	}
	if (is_rendering) _DrawOverlayProgress(_GetNormalizedTime() / opts.length);
	// draw rendering stats
	DrawTextEx(
		_font,
		TextFormat("fps %d [%.2fs] (%ux%u @ %ux%u)", GetFPS(), _GetNormalizedTime(), opts.width, opts.height, width, height),
		Vector2 { 8, 8 },
		font_size,
		font_space,
		StatusColor(LOG_DEBUG, 255)
	);
}

void Fragpack::_DrawWindow() {
	ClearBackground(TRANSPARENT);
	// draw scaled shader texture
	float scale = std::fmin((float)width / opts.width, (float)height / opts.height);
	float scaled_width = opts.width * scale;
	float scaled_height = opts.height * scale;
	float offset_x = (width - scaled_width) / 2.0f;
	float offset_y = (height - scaled_height) / 2.0f;
	DrawTexturePro(
		_target.texture,
		Rectangle { 0, 0, (float)_target.texture.width, -(float)_target.texture.height },
		Rectangle { offset_x, offset_y, scaled_width, scaled_height },
		Vector2 { 0, 0 },
		font_space,
		WHITE
	);
}

void Fragpack::_DrawTarget() {
	ClearBackground(TRANSPARENT);
	if (_shader.id != 0) {
		float resolution[2] = { (float)opts.width, (float)opts.height };
		float time = _GetNormalizedTime();
		// update shader uniforms
		SetShaderValue(_shader, GetShaderLocation(_shader, "resolution"), resolution, SHADER_UNIFORM_VEC2);
		SetShaderValue(_shader, GetShaderLocation(_shader, "time"), &time, SHADER_UNIFORM_FLOAT);
		// draw shader
		BeginShaderMode(_shader);
		DrawRectangle(0, 0, opts.width, opts.height, BLACK);
		EndShaderMode();
	}
}

/// === rendering ===

void Fragpack::_RenderFrame() {
	Image img = LoadImageFromTexture(_target.texture);
	ImageFlipVertical(&img);  // OpenGL textures are upside down
	write(_child_fd[1], img.data, img.width * img.height * 4);
	UnloadImage(img);
}

void Fragpack::_RenderBegin() {
	const char* argv[] = {
		"ffmpeg",
		"-f", "rawvideo",
		"-pixel_format", "rgba",
		"-video_size", TextFormat("%dx%d", opts.width, opts.height),
		"-framerate", TextFormat("%.2f", opts.fps),
		"-i", "pipe:0",
		"-c:v", "libwebp",
		"-loop", TextFormat("%d", opts.loop),
		"-lossless", "0",
		"-quality", "90",
		"-y",
		"output.webp",
		nullptr
	};
	Status(LOG_INFO, "render started... ({:.2f}s)", opts.length);

	// Create pipe
	if (pipe(_child_fd) == -1) {
		is_rendering = false;
		Status(LOG_ERROR, "Failed to pipe!");
		return;
	}

	// create child
	_child_pid = fork();

	if (_child_pid == -1) {
		is_rendering = false;
		// Fork failed
		Status(LOG_ERROR, "Failed to fork!");
		close(_child_fd[0]);
		close(_child_fd[1]);
		return;
	}

	if (_child_pid > 0) {
		// parrent process
		is_rendering = true;
		time_render = GetTime();
		close(_child_fd[0]);  // Close read end in parent
	} else {
		// child process - ffmpeg
		close(_child_fd[1]);  // Close write end in child
		dup2(_child_fd[0], STDIN_FILENO);  // Redirect stdin to pipe
		close(_child_fd[0]);
		// ffmpeg command to read raw RGBA frames from stdin
		execvp("ffmpeg", const_cast<char **>(argv));
		// If execlp returns, it failed
		perror("ffmpeg exec failed");
		std::exit(1);
	}
}

void Fragpack::_RenderEnd() {
	if (is_rendering && _child_pid > 0) {
		close(_child_fd[1]);  // Close pipe to signal end of stream
		waitpid(_child_pid, NULL, 0);  // Wait for ffmpeg to finish
		printf("\n");
		Status(LOG_INFO, "render complete!");
	}
	_child_pid = 0;
	is_rendering = false;
}

/// === private logging ===

std::string Fragpack::_TraceLogFormat(const char* text, va_list args) {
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

void Fragpack::_TraceLogCallback(int level, const char* text, va_list args) {
	std::string msg = _TraceLogFormat(text, args);
	std::string_view sv = text;

	// forward status messages
	if (level == LOG_WARNING && sv.contains("SHADER:") && sv.contains("Compile error:")) {
		for (const auto&& range : msg | std::views::split('\n')) {
			std::string line(range.begin(), range.end());
			if (!line.empty()) {
				instance->Status(LOG_WARNING, "{}", line);
			}
		}
	}
	if (level == LOG_WARNING && sv.ends_with("Failed to compile fragment shader code")) {
		instance->Status(LOG_WARNING, "{}", _TraceLogFormat(text, args));
	}
	// ignore spam
	if (level == LOG_INFO && sv.ends_with("Pixel data retrieved successfully")) return;
	// fallback printf
	printf("%s\n", msg.c_str());
}

/// === public ===

Fragpack::Fragpack(FragpackOptions options) :
	is_exiting(false),
	is_rendering(false),
	time_start(GetTime()),
	time_status(0.0),
	time_render(0.0),
	_font({}),
	_target({}),
	_shader({}),
	font_size(FONT_SIZE(options.width)),
	font_space(FONT_SPACE),
	width(std::max(options.width, WINDOW_MIN_WIDTH)),
	height(std::max(options.height, WINDOW_MIN_HEIGHT)),
	opts(options) {
	if (instance != nullptr) {
		throw std::runtime_error("Only one Fragpack instance allowed!");
	}
	instance = this;
}

Color Fragpack::StatusColor(TraceLogLevel level, unsigned char alpha) {
	switch (level) {
		case LOG_DEBUG:
		case LOG_TRACE:
			return { 0, 158, 47, alpha };

		case LOG_WARNING:
			return { 255, 161, 0, alpha };

		case LOG_FATAL:
		case LOG_ERROR:
			return { 230, 41, 55, alpha };

		default:
			return { 255, 255, 255, alpha };
	}
}

void Fragpack::StatusClear() { status.clear(); }

void Fragpack::StatusUsage() {
	StatusVersion();
	Status(LOG_INFO, "Press 'Enter' to render");
	Status(LOG_INFO, "Press 'R' to reload");
	Status(LOG_INFO, "Press 'Q' to quit");
}

void Fragpack::StatusVersion() {
	StatusClear();
	Status(LOG_INFO, FRAGPACK_NAME " v" FRAGPACK_VERSION);
}

void Fragpack::Reconfigure(FragpackOptions options) {
	if (!IsWindowReady()) {
		return TraceLog(LOG_ERROR, "refusing to reconfigure!");
	}
	if (_shader.id != 0 && _target.id != 0) {
		Status(LOG_INFO, "Reloading...");
		UnloadShader(_shader);
		UnloadRenderTexture(_target);
	}
	opts = options;
	time_start = GetTime();

	Status(
		LOG_INFO,
		"Fragment \"{}\" ({}b)",
		!opts.path_fragment.empty()
			? opts.path_fragment.filename().c_str()
			: "{default}",
		opts.code_fragment.size()
	);
	Status(
		LOG_INFO,
		"Vertex \"{}\" ({}b)",
		!opts.path_vertex.empty()
			? opts.path_vertex.filename().c_str()
			: "{default}",
		opts.code_vertex.size()
	);

	// re-instantate shader
	_shader = LoadShaderFromMemory(opts.code_vertex.c_str(), opts.code_fragment.c_str());
	_target = LoadRenderTexture(opts.width, opts.height);
}

void Fragpack::Run() {
	SetTraceLogCallback(_TraceLogCallback);
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_TRANSPARENT | FLAG_VSYNC_HINT);
	SetTargetFPS(opts.fps);
	InitWindow(width, height, FRAGPACK_NAME);
	SetWindowMinSize(WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT);

	// load font
	_font = LoadFontEx((opts.path_root / FONT_PATH).c_str(), font_size * 2, nullptr, 0);

	// print usage
	StatusUsage();

	// re-load options
	Reconfigure(opts);

	while (!WindowShouldClose() && !is_exiting) {
		// update state
		if (IsWindowResized()) {
			height = GetScreenHeight();
			width = GetScreenWidth();
			font_size = FONT_SIZE(width);
		}
		if (!is_rendering) {
			if (!status.empty() && time_status < GetTime()) {
				time_status = GetTime() + TIMEOUT / 25;
				status.erase(status.begin());
			}
			_GetInput();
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
			if (_GetNormalizedTime() < opts.length) {
				_RenderFrame();
			} else {
				_RenderEnd();
			}
		}
	}

	// free resources
	if (_child_pid != 0) {
		TraceLog(LOG_WARNING, "killing child process '%d'!", _child_pid);
		kill(_child_pid, SIGKILL);
		waitpid(_child_pid, NULL, 0);
	}
	if (_font.texture.id != 0) UnloadFont(_font);
	if (_shader.id != 0) UnloadShader(_shader);
	if (_target.id != 0) UnloadRenderTexture(_target);

	// close window
	CloseWindow();
}
