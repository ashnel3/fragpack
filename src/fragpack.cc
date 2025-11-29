#include "fragpack.hh"

Color Fragpack::StatusColor(TraceLogLevel level) {
	switch (level) {
		case LOG_INFO:
			return FONT_COLOR;
		case LOG_ERROR:
			return RED;
		case LOG_WARNING:
			return ORANGE;
		default:
			return WHITE;
	}
}

Fragpack::Fragpack(FragpackOptions options) :
	_status_time(GetTime() + STATUS_TIMEOUT * 3),
	_shader({ 0 }),
	_target({ 0 }),
	width(options.width),
	height(options.height),
	opts(options) {}

void Fragpack::_DrawOverlay() {
	// draw status messages
	for (int i = 0; i < _status_entries.size(); i++) {
		auto entry = _status_entries[i];
		int y_pos = (height - 24) - (i * (FONT_SIZE + 4));
		DrawText(entry.message.c_str(), 8, y_pos, FONT_SIZE, StatusColor(entry.level));
	}
	// draw rendering stats
	DrawText(
		TextFormat("fps: %d (%ux%u@%.2fs)", GetFPS(), width, height, GetTime()),
		8,
		8,
		FONT_SIZE,
		FONT_COLOR_TRANSPARENT
	);
}

void Fragpack::_DrawWindow() {
	ClearBackground(TRANSPARENT);
	// draw scaled shader texture
	float scale = fminf((float)width / opts.width, (float)height / opts.height);
	float scaled_width = opts.width * scale;
	float scaled_height = opts.height * scale;
	float offset_x = (width - scaled_width) / 2.0f;
	float offset_y = (height - scaled_height) / 2.0f;
	DrawTexturePro(
		_target.texture,
		(Rectangle){ 0, 0, (float)_target.texture.width, -(float)_target.texture.height },
		(Rectangle){ offset_x, offset_y, scaled_width, scaled_height },
		(Vector2){ 0, 0 },
		0.0f,
		WHITE
	);
}

void Fragpack::_DrawTarget() {
	ClearBackground(TRANSPARENT);
	if (_shader.id != 0) {
		float resolution[2] = { (float)opts.width, (float)opts.height };
		float time = GetTime();
		// update shader uniforms
		SetShaderValue(_shader, GetShaderLocation(_shader, "resolution"), resolution, SHADER_UNIFORM_VEC2);
		SetShaderValue(_shader, GetShaderLocation(_shader, "time"), &time, SHADER_UNIFORM_FLOAT);
		// draw shader
		BeginShaderMode(_shader);
		DrawRectangle(0, 0, opts.width, opts.height, BLACK);
		EndShaderMode();
	}
}

Fragpack* Fragpack::Reconfigure(FragpackOptions options) {
	if (!IsWindowReady()) {
		TraceLog(LOG_ERROR, "refusing to reconfigure!");
	}
	if (_shader.id != 0 && _target.id != 0) {
		TraceLog(LOG_INFO, "reloading shader...");
		UnloadShader(_shader);
		UnloadRenderTexture(_target);
	}
	opts = options;

	// re-instantate shader
	_shader = LoadShaderFromMemory(opts.code_vertex.c_str(), opts.code_fragment.c_str());
	_target = LoadRenderTexture(opts.width, opts.height);
	// check status
	if (_shader.id == 0) Status(LOG_ERROR, "Failed to load shader!");
	if (_target.id == 0) Status(LOG_ERROR, "Failed to create render target!");
	return this;
}

Fragpack* Fragpack::Status(TraceLogLevel level, const char* message) {
	_status_entries.push_back(Fragpack::StatusEntry {
		.level = level,
		.message = std::string(message),
	});
	return this;
}

void Fragpack::Run() {
	SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_TRANSPARENT | FLAG_VSYNC_HINT);
	SetTargetFPS(opts.fps);
	InitWindow(width, height, FRAGPACK_NAME);
	Reconfigure(opts);

	Status(LOG_INFO, "Hello world 1!");
	Status(LOG_WARNING, "Hello world 2!");
	Status(LOG_ERROR, "Hello world 3!");

	while (!WindowShouldClose()) {
		// update state
		if (IsWindowResized()) {
			height = GetScreenHeight();
			width = GetScreenWidth();
		}
		if (!_status_entries.empty() && _status_time < GetTime()) {
			_status_time = GetTime() + STATUS_TIMEOUT;
			_status_entries.erase(_status_entries.begin());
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
	}

	// free resources
	if (_shader.id != 0) UnloadShader(_shader);
	if (_target.id != 0) UnloadRenderTexture(_target);

	// close window
	CloseWindow();
}
