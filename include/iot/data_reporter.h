#pragma once

#include <string>
#include <functional>
#include <map>
#include <vector>
#include <chrono>
#include <uv.h>

namespace iot {

class DataReporter {
public:
    using DataCallback = std::function<std::string()>;
    using SendCallback = std::function<bool(const std::string& data)>;
    
    DataReporter(uv_loop_t* loop);
    ~DataReporter();
    
    void set_send_callback(SendCallback cb) { send_cb_ = std::move(cb); }
    
    void add_data_source(const std::string& name, DataCallback cb);
    void remove_data_source(const std::string& name);
    
    bool start_report(int interval_ms);
    void stop_report();
    
    bool report_now();
    
    void set_device_id(const std::string& id) { device_id_ = id; }
    void set_report_format(const std::string& format) { format_ = format; }
    
    size_t get_report_count() const { return report_count_; }
    size_t get_success_count() const { return success_count_; }
    size_t get_failure_count() const { return failure_count_; }

private:
    static void report_timer_cb(uv_timer_t* handle);
    
    std::string collect_data();
    std::string format_json(const std::map<std::string, std::string>& data);
    
    uv_loop_t* loop_;
    uv_timer_t report_timer_;
    bool running_ = false;
    
    SendCallback send_cb_;
    std::map<std::string, DataCallback> data_sources_;
    
    std::string device_id_;
    std::string format_ = "json";
    
    size_t report_count_ = 0;
    size_t success_count_ = 0;
    size_t failure_count_ = 0;
};

} // namespace iot