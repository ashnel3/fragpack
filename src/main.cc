/**
 * @file main.cc
 * @author ashnel3
 * @brief opengl-1.0 shader rendering
 * @version 0.1
 * @date 2025-12-02
 * @copyright GPL-3.0
 *
 * See: README.md for more notes and attributions.
 */

#include "fragpack.hh"

int main(const int argc, const char **argv)
{
	using namespace Fragpack;
	try {
		App(Options::parse(argc, argv)).Run();
		return 0;
	}
	catch (const std::exception &err) {
		TraceLog(LOG_FATAL, "%s\n", err.what());
		return 1;
	}
}
