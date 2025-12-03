/**
 * @file fragpack-options.hh
 * @author ashnel3
 * @brief fragpack options
 * @version 0.1
 * @date 2025-12-02
 * @copyright Copyright (c) 2025
 */

#ifndef FRAGPACK_OPTIONS_HH
#define FRAGPACK_OPTIONS_HH
#include <exception>
#include <filesystem>
#include <string>

namespace Fragpack {

/**
 * @brief Fragpack application options
 */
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

	/**
	 * @brief parse command-line options
	 * @param argc - argument count
	 * @param argv - argument vector
	 * @return Options
	 */
	static Options parse(const int argc, const char **argv);
};
}
#endif
