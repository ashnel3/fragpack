#include "fragpack.hh"

int main(const int argc, const char **argv)
{
	try {
		Fragpack::Application(Fragpack::Options::parse(argc, argv)).Run();
		return 0;
	}
	catch (const std::exception &err) {
		TraceLog(LOG_FATAL, "%s\n", err.what());
		return 1;
	}
}
