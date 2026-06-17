#pragma once

#include <string>
#include <functional>
#include <memory>
#include <uv.h>

namespace iot {

class TcpClient {
public:
    using ConnectCallback = std::function<void(bool success)>;
    using DataCallback = std::function<void(const char* data, ssize_t length)>;
    using CloseCallback = std::function<void()>;
    using ErrorCallback = std::function<void(const std::string& error)>;
    
    TcpClient(uv_loop_t* loop);
    ~TcpClient();
    
    bool connect(const std::string& host, int port);
    void disconnect();
    bool send(const std::string& data);
    bool send(const char* data, size_t length);
    
    bool is_connected() const { return connected_; }
    
    void set_connect_callback(ConnectCallback cb) { connect_cb_ = std::move(cb); }
    void set_data_callback(DataCallback cb) { data_cb_ = std::move(cb); }
    void set_close_callback(CloseCallback cb) { close_cb_ = std::move(cb); }
    void set_error_callback(ErrorCallback cb) { error_cb_ = std::move(cb); }
    
    void set_auto_reconnect(bool enable, int interval_ms = 5000);
    
    std::string get_remote_address() const;

private:
    static void on_connect(uv_connect_t* req, int status);
    static void on_read(uv_stream_t* stream, ssize_t nread, const uv_buf_t* buf);
    static void on_close(uv_handle_t* handle);
    static void on_write(uv_write_t* req, int status);
    static void alloc_buffer(uv_handle_t* handle, size_t suggested_size, uv_buf_t* buf);
    static void reconnect_timer_cb(uv_timer_t* handle);
    
    void schedule_reconnect();
    void cleanup();
    
    uv_loop_t* loop_;
    uv_tcp_t tcp_handle_;
    uv_connect_t connect_req_;
    bool connected_ = false;
    bool connecting_ = false;
    
    ConnectCallback connect_cb_;
    DataCallback data_cb_;
    CloseCallback close_cb_;
    ErrorCallback error_cb_;
    
    bool auto_reconnect_ = false;
    int reconnect_interval_ms_ = 5000;
    uv_timer_t reconnect_timer_;
    
    std::string host_;
    int port_ = 0;
};

} // namespace iot