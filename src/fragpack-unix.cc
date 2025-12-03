/**
 * @file fragpack-unix.cc
 * @author ashnel3
 * @brief fragpack unix implementation
 * @version 0.1
 * @date 2025-12-02
 * @copyright Copyright (c) 2025
 */

#ifdef PLATFORM_DESKTOP
#include "fragpack.hh"
#include "cxxopts.hpp"

namespace Fragpack {
Options Options::parse(const int argc, const char **argv)
{
	cxxopts::Options parser(FRAGPACK_NAME, FRAGPACK_NAME " fragment shader viewer");
	// configure parser
	parser.add_options()
		("frag", "fragment shader path", cxxopts::value<std::string>()->default_value(""))
		("vert", "fragment shader path", cxxopts::value<std::string>()->default_value(""))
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
		printf("%s\n", parser.help().c_str());
		std::exit(0);
	}
	// return parsed result (might throw)
	return Options{
		.fps = results["fps"].as<double>(),
		.length = results["length"].as<double>(),
		.height = results["height"].as<unsigned>(),
		.width = results["width"].as<unsigned>(),
		.path_root = std::filesystem::canonical(argv[0]).parent_path(),
		.path_fragment = results["frag"].as<std::string>(),
		.path_vertex = results["vert"].as<std::string>(),
	};
}

void App::_RenderFrame()
{
	Image img = LoadImageFromTexture(_target.texture);
	ImageFlipVertical(&img); // OpenGL textures are upside down
	write(_child_fd[1], img.data, img.width * img.height * 4);
	UnloadImage(img);
}

void App::_RenderBegin()
{
	const char *argv[] = {
		"ffmpeg",
		"-f",
		"rawvideo",
		"-pixel_format",
		"rgba",
		"-video_size",
		TextFormat("%dx%d", options.width, options.height),
		"-framerate",
		TextFormat("%.2f", options.fps),
		"-i",
		"pipe:0",
		"-pix_fmt",
		"yuv420p",
		"-c:v",
		"libwebp",
		"-loop",
		TextFormat("%d", !options.loop),
		"-lossless",
		"0",
		"-quality",
		"75",
		"-compression_level",
		"6",
		"-preset",
		"picture",
		"-y",
		"output.webp",
		nullptr
	};
	Status.Print(LOG_INFO, "render started... (%.2fs)", options.length);

	// create pipe
	if (pipe(_child_fd) == -1) {
		is_rendering = false;
		Status.Print(LOG_ERROR, "%s", "Failed to pipe!");
		return;
	}

	// create child process
	_child_pid = fork();

	if (_child_pid == -1) {
		_child_pid = 0;
		is_rendering = false;
		// fork failed
		Status.Print(LOG_ERROR, "%s", "Failed to fork!");
		close(_child_fd[0]);
		close(_child_fd[1]);
		return;
	}

	if (_child_pid > 0) {
		// parrent process - fragpack
		is_rendering = true;
		time_render = GetTime();
		close(_child_fd[0]); // close read fd
	}
	else {
		// child process - ffmpeg
		close(_child_fd[1]);			  // close write fd
		dup2(_child_fd[0], STDIN_FILENO); // redirect stdin to pipe
		close(_child_fd[0]);
		// ffmpeg command
		execvp("ffmpeg", const_cast<char **>(argv));
		// if execlp returns it failed (kill child)
		perror("ffmpeg exec failed");
		std::exit(1);
	}
}

void App::_RenderEnd()
{
	if (is_rendering && _child_pid > 0) {
		close(_child_fd[1]);		  // Close pipe to signal end of stream
		waitpid(_child_pid, NULL, 0); // Wait for ffmpeg to finish
		printf("\n");
		Status.Print(LOG_INFO, "%s", "render complete!");
	}
	_child_pid = 0;
	is_rendering = false;
}

}

#endif
