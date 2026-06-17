#include "iot/logger.h"
#include "iot/tcp_client.h"
#include "iot/data_reporter.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <random>

using namespace iot;

int main() {
    Logger::instance().set_level(LogLevel::DEBUG);
    Logger::instance().set_output_file("iot_device.log");
    Logger::instance().set_console_output(true);
    
    LOG_INFO("IoT SDK Example Starting");
    
    uv_loop_t* loop = uv_default_loop();
    
    TcpClient tcp_client(loop);
    DataReporter reporter(loop);
    
    tcp_client.set_connect_callback([&](bool success) {
        if (success) {
            LOG_TAG_INFO("MAIN", "Connected to server successfully");
            reporter.start_report(5000);
        } else {
            LOG_TAG_ERROR("MAIN", "Failed to connect to server");
        }
    });
    
    tcp_client.set_data_callback([](const char* data, ssize_t length) {
        std::string received(data, length);
        LOG_TAG_DEBUG("MAIN", "Received: " + received);
    });
    
    tcp_client.set_close_callback([&]() {
        LOG_TAG_WARN("MAIN", "Connection closed");
        reporter.stop_report();
    });
    
    tcp_client.set_error_callback([](const std::string& error) {
        LOG_TAG_ERROR("MAIN", "Error: " + error);
    });
    
    tcp_client.set_auto_reconnect(true, 3000);
    
    reporter.set_device_id("device_001");
    reporter.set_send_callback([&](const std::string& data) -> bool {
        return tcp_client.send(data);
    });
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> temp_dist(20.0, 30.0);
    std::uniform_real_distribution<> humidity_dist(40.0, 80.0);
    
    reporter.add_data_source("temperature", [&]() -> std::string {
        return std::to_string(temp_dist(gen));
    });
    
    reporter.add_data_source("humidity", [&]() -> std::string {
        return std::to_string(humidity_dist(gen));
    });
    
    reporter.add_data_source("status", []() -> std::string {
        return "online";
    });
    
    LOG_INFO("Connecting to server...");
    tcp_client.connect("127.0.0.1", 8080);
    
    LOG_INFO("Starting event loop");
    uv_run(loop, UV_RUN_DEFAULT);
    
    LOG_INFO("IoT SDK Example Finished");
    return 0;
}