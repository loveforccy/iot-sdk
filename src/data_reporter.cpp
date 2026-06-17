#include "iot/data_reporter.h"
#include "iot/logger.h"
#include <sstream>
#include <iomanip>

namespace iot {

DataReporter::DataReporter(uv_loop_t* loop) : loop_(loop) {
    uv_timer_init(loop_, &report_timer_);
    report_timer_.data = this;
}

DataReporter::~DataReporter() {
    stop_report();
    uv_close(reinterpret_cast<uv_handle_t*>(&report_timer_), nullptr);
}

void DataReporter::add_data_source(const std::string& name, DataCallback cb) {
    data_sources_[name] = std::move(cb);
    LOG_INFO("Added data source: " + name);
}

void DataReporter::remove_data_source(const std::string& name) {
    data_sources_.erase(name);
    LOG_INFO("Removed data source: " + name);
}

bool DataReporter::start_report(int interval_ms) {
    if (running_) {
        LOG_WARN("Reporter already running");
        return false;
    }
    
    if (!send_cb_) {
        LOG_ERROR("Send callback not set");
        return false;
    }
    
    running_ = true;
    uv_timer_start(&report_timer_, report_timer_cb, interval_ms, interval_ms);
    LOG_INFO("Started reporting with interval " + std::to_string(interval_ms) + "ms");
    return true;
}

void DataReporter::stop_report() {
    if (running_) {
        uv_timer_stop(&report_timer_);
        running_ = false;
        LOG_INFO("Stopped reporting");
    }
}

bool DataReporter::report_now() {
    if (!send_cb_) {
        LOG_ERROR("Send callback not set");
        return false;
    }
    
    std::string data = collect_data();
    if (data.empty()) {
        LOG_WARN("No data to report");
        return false;
    }
    
    report_count_++;
    LOG_DEBUG("Reporting data: " + data);
    
    bool success = send_cb_(data);
    if (success) {
        success_count_++;
        LOG_INFO("Report successful");
    } else {
        failure_count_++;
        LOG_ERROR("Report failed");
    }
    
    return success;
}

void DataReporter::report_timer_cb(uv_timer_t* handle) {
    DataReporter* reporter = static_cast<DataReporter*>(handle->data);
    reporter->report_now();
}

std::string DataReporter::collect_data() {
    std::map<std::string, std::string> collected;
    
    for (const auto& source : data_sources_) {
        try {
            std::string value = source.second();
            collected[source.first] = value;
        } catch (const std::exception& e) {
            LOG_ERROR("Failed to collect data from " + source.first + ": " + e.what());
        }
    }
    
    if (collected.empty()) {
        return "";
    }
    
    if (format_ == "json") {
        return format_json(collected);
    }
    
    std::ostringstream oss;
    for (const auto& pair : collected) {
        oss << pair.first << "=" << pair.second << ";";
    }
    return oss.str();
}

std::string DataReporter::format_json(const std::map<std::string, std::string>& data) {
    std::ostringstream oss;
    oss << "{";
    
    if (!device_id_.empty()) {
        oss << "\"device_id\":\"" << device_id_ << "\",";
    }
    
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    oss << "\"timestamp\":\"" << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S") << "\",";
    
    oss << "\"data\":{";
    bool first = true;
    for (const auto& pair : data) {
        if (!first) {
            oss << ",";
        }
        oss << "\"" << pair.first << "\":\"" << pair.second << "\"";
        first = false;
    }
    oss << "}}";
    
    return oss.str();
}

} // namespace iot