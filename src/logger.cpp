#include "iot/logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <ctime>
#include <filesystem>

namespace iot {

Logger& Logger::instance() {
    static Logger instance;
    return instance;
}

Logger::~Logger() {
    if (file_stream_.is_open()) {
        file_stream_.close();
    }
}

void Logger::set_level(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    current_level_ = level;
}

void Logger::set_output_file(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
        file_stream_.close();
    }
    file_stream_.open(filepath, std::ios::app);
}

void Logger::set_console_output(bool enable) {
    std::lock_guard<std::mutex> lock(mutex_);
    console_output_ = enable;
}

void Logger::set_tag(const std::string& tag) {
    std::lock_guard<std::mutex> lock(mutex_);
    tag_ = tag;
}

void Logger::log(LogLevel level, const char* file, int line, const char* func, 
                 const std::string& message) {
    if (level < current_level_) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    std::string formatted = format_log(level, file, line, func, message);
    
    if (console_output_) {
        if (level >= LogLevel::ERROR) {
            std::cerr << formatted << std::endl;
        } else {
            std::cout << formatted << std::endl;
        }
    }
    
    if (file_stream_.is_open()) {
        file_stream_ << formatted << std::endl;
        file_stream_.flush();
    }
}

void Logger::debug(const char* file, int line, const char* func, const std::string& msg) {
    log(LogLevel::DEBUG, file, line, func, msg);
}

void Logger::info(const char* file, int line, const char* func, const std::string& msg) {
    log(LogLevel::INFO, file, line, func, msg);
}

void Logger::warn(const char* file, int line, const char* func, const std::string& msg) {
    log(LogLevel::WARN, file, line, func, msg);
}

void Logger::error(const char* file, int line, const char* func, const std::string& msg) {
    log(LogLevel::ERROR, file, line, func, msg);
}

void Logger::fatal(const char* file, int line, const char* func, const std::string& msg) {
    log(LogLevel::FATAL, file, line, func, msg);
}

std::string Logger::format_log(LogLevel level, const char* file, int line, 
                               const char* func, const std::string& message) {
    std::ostringstream oss;
    oss << "[" << get_timestamp() << "]"
        << "[" << level_to_string(level) << "]";
    
    if (!tag_.empty()) {
        oss << "[" << tag_ << "]";
    }
    
    oss << " " << message
        << " (" << file << ":" << line << " in " << func << ")";
    
    return oss.str();
}

std::string Logger::get_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S")
        << "." << std::setfill('0') << std::setw(3) << ms.count();
    
    return oss.str();
}

std::string Logger::level_to_string(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::FATAL: return "FATAL";
        default:              return "UNKNOWN";
    }
}

} // namespace iot