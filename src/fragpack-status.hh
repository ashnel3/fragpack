/**
 * @file fragpack-status.hh
 * @author your name (you@domain.com)
 * @brief fragpack status
 * @version 0.1
 * @date 2025-12-02
 *
 * @copyright Copyright (c) 2025
 *
 */

#ifndef FRAGPACK_STATUS
#define FRAGPACK_STATUS
#include "fragpack.hh"

namespace Fragpack {

/**
 * @brief on-screen status message manager
 */
class StatusManager {
private:
	/** @brief message limit */
	static constexpr unsigned LIMIT = 18;
	/** @brief message timeout */
	static constexpr float TIMEOUT = 5.0;

public:
	/** @brief status entry */
	struct StatusEntry {
		TraceLogLevel level;
		std::string message;
	};

	StatusEntry entries[LIMIT] = {};
	size_t begin = 0, size = 0;
	double time;

	/**
	 * @brief get log level color
	 * @param level - log level
	 * @param alpha - optional alpha value
	 * @return constexpr Color
	 */
	static constexpr Color LevelColor(TraceLogLevel level, unsigned char alpha = 127)
	{
		switch (level) {
		case LOG_DEBUG:
		case LOG_TRACE:
			return {0, 158, 47, alpha};
		case LOG_WARNING:
			return {255, 161, 0, alpha};
		case LOG_FATAL:
		case LOG_ERROR:
			return {230, 41, 55, alpha};
		default:
			return {255, 255, 255, alpha};
		}
	}

	/**
	 * @brief get log level name
	 * @param level - log level
	 * @return constexpr const char*
	 */
	static constexpr const char* LevelName(TraceLogLevel level)
	{
		switch (level) {
			case LOG_TRACE:   return "TRACE";
			case LOG_DEBUG:   return "DEBUG";
			case LOG_INFO:    return "INFO";
			case LOG_WARNING: return "WARNING";
			case LOG_ERROR:   return "ERROR";
			case LOG_FATAL:   return "FATAL";
			default:          return "UNKNOWN";
		}
	}

	/**
	 * @brief get formatted string
	 * @param fmt - format template
	 * @param args - format template arguments
	 * @return std::string
	 */
	static std::string Format(const char *fmt, va_list args)
	{
		int len = vsnprintf(nullptr, 0, fmt, args);
		std::string buffer(len, '\0');
		if (vsnprintf(buffer.data(), buffer.size() + 1, fmt, args) > len) {
			throw std::runtime_error("[encoding error]");
		};
		return buffer;
	}

	/** @brief clear all messages */
	void Clear()
	{
		size = 0;
		begin = 0;
	}

	/** @brief print usage */
	void Usage()
	{
		Version();
		Print(LOG_INFO, "Press 'Enter' to render");
		Print(LOG_INFO, "Press 'R' to reload");
		Print(LOG_INFO, "Press 'Q' to quit");
	}

	/** @brief print version */
	void Version()
	{
		Clear();
		Print(LOG_INFO, FRAGPACK_NAME " v" FRAGPACK_VERSION);
	}

	/** @brief clear timed out messages */
	void Timeout() {
		if (size > 0 && time < GetTime()) {
			time = GetTime() + TIMEOUT / 100;
			size--;
			begin = size;
		}
	}

	/**
	 * @brief status print function
	 * @param level - log level
	 * @param fmt   - format template
	 * @param ...   - template arguments
	 */
	void Print(TraceLogLevel level, const char *fmt, ...) __attribute__((format(printf, 3, 4)))
	{
		va_list args;
		va_start(args, fmt);
		std::string message = Format(fmt, args);
		va_end(args);

		entries[begin] = StatusEntry {
			.level = level,
			.message = std::move(message),
		};
		time = GetTime() + TIMEOUT;
		begin = (begin + 1) % LIMIT;
		// increase size
		if (size < LIMIT) size++;
	}
};

}
#endif
