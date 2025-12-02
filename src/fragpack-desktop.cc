#ifdef PLATFORM_DESKTOP
#include "cxxopts.hpp"
#include "fragpack.hh"

static inline std::string readfile(const std::filesystem::path &path)
{
	std::ifstream file(path);
	std::stringstream buffer;
	if (!file.is_open()) {
		throw std::runtime_error("Failed to open file: " + path.string());
	}
	buffer << file.rdbuf();
	return buffer.str();
}

namespace Fragpack {
Options Options::parse(const int argc, const char **argv)
{
	cxxopts::Options parser(FRAGPACK_NAME, FRAGPACK_NAME " fragment shader viewer");
	// configure parser
	parser.add_options()("frag", "fragment shader path", cxxopts::value<std::string>())("vert", "fragment shader path",
																						cxxopts::value<std::string>())(
		"H,height", "window height", cxxopts::value<unsigned>()->default_value(DEFAULT_HEIGHT))(
		"W,width", "window width", cxxopts::value<unsigned>()->default_value(DEFAULT_WIDTH))(
		"l,length", "video length", cxxopts::value<double>()->default_value(DEFAULT_LENGTH))(
		"loop", "video enable looping", cxxopts::value<bool>())("fps", "window target frame-rate",
																cxxopts::value<double>()->default_value(DEFAULT_FPS))(
		"h,help", "display this message")("v,version", "display the version");
	// configure results
	std::string code_fragment = DEFAULT_FRAGMENT, code_vertex = DEFAULT_VERTEX;
	std::filesystem::path path_fragment = "", path_vertex = "";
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
	// TODO: Check file extensions
	if (results["frag"].count() > 0) {
		path_fragment = results["frag"].as<std::string>();
		code_fragment = readfile(path_fragment);
	}
	if (results["vert"].count() > 0) {
		path_vertex = results["vert"].as<std::string>();
		code_vertex = readfile(path_fragment);
	}
	// return parsed result (might throw)
	return Options{
		.fps = results["fps"].as<double>(),
		.length = results["length"].as<double>(),
		.height = results["height"].as<unsigned>(),
		.width = results["width"].as<unsigned>(),
		.path_root = std::filesystem::canonical(argv[0]).parent_path(),
		.code_fragment = code_fragment,
		.code_vertex = code_vertex,
		.path_fragment = path_fragment,
		.path_vertex = path_vertex,
	};
}

void Application::_RenderFrame()
{
	Image img = LoadImageFromTexture(_target.texture);
	ImageFlipVertical(&img); // OpenGL textures are upside down
	write(_child_fd[1], img.data, img.width * img.height * 4);
	UnloadImage(img);
}

void Application::_RenderBegin()
{
	const char *argv[] = {"ffmpeg",
						  "-f",
						  "rawvideo",
						  "-pixel_format",
						  "rgba",
						  "-video_size",
						  TextFormat("%dx%d", opts.width, opts.height),
						  "-framerate",
						  TextFormat("%.2f", opts.fps),
						  "-i",
						  "pipe:0",
						  "-c:v",
						  "libwebp",
						  "-loop",
						  TextFormat("%d", opts.loop),
						  "-lossless",
						  "0",
						  "-quality",
						  "90",
						  "-y",
						  "output.webp",
						  nullptr};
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
		close(_child_fd[0]); // Close read end in parent
	}
	else {
		// child process - ffmpeg
		close(_child_fd[1]);			  // Close write end in child
		dup2(_child_fd[0], STDIN_FILENO); // Redirect stdin to pipe
		close(_child_fd[0]);
		// ffmpeg command to read raw RGBA frames from stdin
		execvp("ffmpeg", const_cast<char **>(argv));
		// If execlp returns, it failed
		perror("ffmpeg exec failed");
		std::exit(1);
	}
}

void Application::_RenderEnd()
{
	if (is_rendering && _child_pid > 0) {
		close(_child_fd[1]);		  // Close pipe to signal end of stream
		waitpid(_child_pid, NULL, 0); // Wait for ffmpeg to finish
		printf("\n");
		Status(LOG_INFO, "render complete!");
	}
	_child_pid = 0;
	is_rendering = false;
}
} // namespace Fragpack

#endif
