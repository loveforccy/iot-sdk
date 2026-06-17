#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <memory>
#include <sstream>
#include <functional>

namespace iot {

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3,
    FATAL = 4
};

class Logger {
public:
    static Logger& instance();
    
    void set_level(LogLevel level);
    void set_output_file(const std::string& filepath);
    void set_console_output(bool enable);
    void set_tag(const std::string& tag);
    
    void log(LogLevel level, const char* file, int line, const char* func, 
             const std::string& message);
    
    void debug(const char* file, int line, const char* func, const std::string& msg);
    void info(const char* file, int line, const char* func, const std::string& msg);
    void warn(const char* file, int line, const char* func, const std::string& msg);
    void error(const char* file, int line, const char* func, const std::string& msg);
    void fatal(const char* file, int line, const char* func, const std::string& msg);

private:
    Logger() = default;
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::string format_log(LogLevel level, const char* file, int line, 
                          const char* func, const std::string& message);
    std::string get_timestamp();
    std::string level_to_string(LogLevel level);
    
    LogLevel current_level_ = LogLevel::DEBUG;
    bool console_output_ = true;
    std::ofstream file_stream_;
    std::mutex mutex_;
    std::string tag_;
};

} // namespace iot

#define LOG_DEBUG(msg) \
    iot::Logger::instance().debug(__FILE__, __LINE__, __FUNCTION__, msg)

#define LOG_INFO(msg) \
    iot::Logger::instance().info(__FILE__, __LINE__, __FUNCTION__, msg)

#define LOG_WARN(msg) \
    iot::Logger::instance().warn(__FILE__, __LINE__, __FUNCTION__, msg)

#define LOG_ERROR(msg) \
    iot::Logger::instance().error(__FILE__, __LINE__, __FUNCTION__, msg)

#define LOG_FATAL(msg) \
    iot::Logger::instance().fatal(__FILE__, __LINE__, __FUNCTION__, msg)

#define LOG_TAG_DEBUG(tag, msg) \
    do { \
        iot::Logger::instance().set_tag(tag); \
        iot::Logger::instance().debug(__FILE__, __LINE__, __FUNCTION__, msg); \
        iot::Logger::instance().set_tag(""); \
    } while(0)

#define LOG_TAG_INFO(tag, msg) \
    do { \
        iot::Logger::instance().set_tag(tag); \
        iot::Logger::instance().info(__FILE__, __LINE__, __FUNCTION__, msg); \
        iot::Logger::instance().set_tag(""); \
    } while(0)

#define LOG_TAG_WARN(tag, msg) \
    do { \
        iot::Logger::instance().set_tag(tag); \
        iot::Logger::instance().warn(__FILE__, __LINE__, __FUNCTION__, msg); \
        iot::Logger::instance().set_tag(""); \
    } while(0)

#define LOG_TAG_ERROR(tag, msg) \
    do { \
        iot::Logger::instance().set_tag(tag); \
        iot::Logger::instance().error(__FILE__, __LINE__, __FUNCTION__, msg); \
        iot::Logger::instance().set_tag(""); \
    } while(0)

#define LOG_TAG_FATAL(tag, msg) \
    do { \
        iot::Logger::instance().set_tag(tag); \
        iot::Logger::instance().fatal(__FILE__, __LINE__, __FUNCTION__, msg); \
        iot::Logger::instance().set_tag(""); \
    } while(0)
