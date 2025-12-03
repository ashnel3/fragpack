/**
 * @file fragpack-desktop.cc
 * @author ashnel3
 * @brief fragpack desktop implementation
 * @version 0.1
 * @date 2025-12-02
 * @copyright Copyright (c) 2025
 */

#ifdef PLATFORM_DESKTOP
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#define popen _popen
#define pclose _pclose
#endif

#include "fragpack.hh"
#include "cxxopts.hpp"

namespace Fragpack {

inline int PCLOSE_STATUS(FILE* fd) {
	if (fd == nullptr) {
		return -1;
	}
#ifdef _WIN32
	return pclose(fd);
#else
	int status = pclose(fd);
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

inline int SYSTEM_STATUS(const char *command) {
	int status = system(command);
#ifdef _WIN32
	return status;
#else
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

Options Options::parse(const int argc, const char **argv)
{
	cxxopts::Options parser(FRAGPACK_NAME, FRAGPACK_NAME ": glsl-1.0 shader viewer");
	// configure parser
	parser.add_options()
		("frag", "fragment shader path", cxxopts::value<std::string>()->default_value(""))
		("vert", "vertex shader path", cxxopts::value<std::string>()->default_value(""))
		("H,height", "window height", cxxopts::value<unsigned>()->default_value(DEFAULT_HEIGHT))
		("W,width", "window width", cxxopts::value<unsigned>()->default_value(DEFAULT_WIDTH))
		("l,length", "video length", cxxopts::value<double>()->default_value(DEFAULT_LENGTH))
		("loop", "video enable looping", cxxopts::value<bool>())
		("fps", "window target frame-rate", cxxopts::value<double>()->default_value(DEFAULT_FPS))
		("h,help", "display this message")
		("v,version", "display the version");
	// configure results
	auto results = parser.parse(argc, argv);
	// print version
	if (results.count("version") > 0) {
		printf("%s\n", FRAGPACK_NAME " v" FRAGPACK_VERSION);
		std::exit(0);
	}
	// print usage
	if (results.count("help") > 0) {
		printf("%s", parser.help().c_str());
		std::exit(0);
	}
	// return parsed result (might throw)
	return Options{
		.loop = results.count("loop") > 0,
		.width = results["width"].as<unsigned>(),
		.height = results["height"].as<unsigned>(),
		.fps = results["fps"].as<double>(),
		.length = results["length"].as<double>(),
		.path_root = std::filesystem::canonical(argv[0]).parent_path(),
		.path_fragment = results["frag"].as<std::string>(),
		.path_vertex = results["vert"].as<std::string>(),
	};
}

void App::_RenderFrame()
{
	if (!is_rendering || _child_pipe == nullptr) {
		is_rendering = false;
		return;
	}
	Image img = LoadImageFromTexture(_target.texture);
	ImageFlipVertical(&img); // OpenGL textures are upside down
	size_t expected = static_cast<size_t>(img.width) * img.height * 4;
	size_t written = fwrite(img.data, 1, expected, _child_pipe);
	if (written != expected) {
		Status.Print(LOG_ERROR, "FFmpeg write failed!");
		is_rendering = false;
	}
	if (fflush(_child_pipe) != 0) {
		Status.Print(LOG_ERROR, "FFmpeg flush failed!");
		is_rendering = false;
	}
	UnloadImage(img);
}

void App::_RenderBegin()
{
	// check ffmpeg
#ifdef _WIN32
	if (SYSTEM_STATUS("ffmpeg -version >nul 2>&1") != 0) {
#else
	if (SYSTEM_STATUS("ffmpeg -version >/dev/null 2>&1") != 0) {
#endif
		is_rendering = false;
		return Status.Print(LOG_ERROR, "FFmpeg not found!");
	}

	// build ffmpeg command
	std::string cmd = TextFormat(
		"ffmpeg -f rawvideo -pixel_format rgba -video_size %dx%d "
		"-framerate %.2f -i pipe:0 -pix_fmt yuv420p -c:v libwebp "
		"-loop %d -lossless 0 -quality 75 -compression_level 6 "
		"-preset picture -y output.webp",
		options.width, options.height, options.fps, !options.loop ? 1 : 0
	);

	// open ffmpeg pipe
	_child_pipe = popen(cmd.c_str(), "w");
	if (_child_pipe == nullptr) {
		is_rendering = false;
		return Status.Print(LOG_ERROR, "FFmpeg pipe failed!");
	}

#ifdef _WIN32
	// set binary mode on windows
	_setmode(_fileno(_child_pipe), _O_BINARY);
#endif

	is_rendering = true;
	time_render = GetTime();
	Status.Print(LOG_INFO, "Render started... (%.2fs)", options.length);
}

void App::_RenderEnd()
{
	if (_child_pipe != nullptr) {
		int result = PCLOSE_STATUS(_child_pipe);
		printf("\n");
		if (is_rendering) {
			if (result == 0) {
				Status.Print(LOG_INFO, "Render complete!");
			} else {
				Status.Print(LOG_ERROR, "Render failed! (%d)", result);
			}
		}
		_child_pipe = nullptr;
	}
	is_rendering = false;
}

}

#endif
