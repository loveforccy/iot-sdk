#include "iot/tcp_client.h"
#include "iot/logger.h"
#include <cstring>
#include <sstream>

namespace iot {

TcpClient::TcpClient(uv_loop_t* loop) : loop_(loop) {
    uv_tcp_init(loop_, &tcp_handle_);
    tcp_handle_.data = this;
    
    uv_timer_init(loop_, &reconnect_timer_);
    reconnect_timer_.data = this;
}

TcpClient::~TcpClient() {
    disconnect();
    uv_close(reinterpret_cast<uv_handle_t*>(&reconnect_timer_), nullptr);
}

bool TcpClient::connect(const std::string& host, int port) {
    if (connecting_ || connected_) {
        LOG_WARN("Already connected or connecting");
        return false;
    }
    
    host_ = host;
    port_ = port;
    connecting_ = true;
    
    LOG_INFO("Connecting to " + host + ":" + std::to_string(port));
    
    struct sockaddr_in addr;
    uv_ip4_addr(host.c_str(), port, &addr);
    
    connect_req_.data = this;
    int ret = uv_tcp_connect(&connect_req_, &tcp_handle_, 
                             reinterpret_cast<const sockaddr*>(&addr), on_connect);
    
    if (ret != 0) {
        LOG_ERROR("Failed to initiate connection: " + std::string(uv_strerror(ret)));
        connecting_ = false;
        return false;
    }
    
    return true;
}

void TcpClient::disconnect() {
    if (connected_ || connecting_) {
        LOG_INFO("Disconnecting from " + host_ + ":" + std::to_string(port_));
        cleanup();
    }
}

bool TcpClient::send(const std::string& data) {
    return send(data.c_str(), data.size());
}

bool TcpClient::send(const char* data, size_t length) {
    if (!connected_) {
        LOG_ERROR("Not connected, cannot send data");
        return false;
    }
    
    uv_write_t* req = new uv_write_t;
    uv_buf_t buf = uv_buf_init(const_cast<char*>(data), length);
    req->data = this;
    
    int ret = uv_write(req, reinterpret_cast<uv_stream_t*>(&tcp_handle_), &buf, 1, on_write);
    if (ret != 0) {
        LOG_ERROR("Failed to write data: " + std::string(uv_strerror(ret)));
        delete req;
        return false;
    }
    
    LOG_DEBUG("Sent " + std::to_string(length) + " bytes");
    return true;
}

void TcpClient::set_auto_reconnect(bool enable, int interval_ms) {
    auto_reconnect_ = enable;
    reconnect_interval_ms_ = interval_ms;
}

std::string TcpClient::get_remote_address() const {
    if (!connected_) {
        return "";
    }
    
    struct sockaddr_in addr;
    int len = sizeof(addr);
    uv_tcp_getpeername(&tcp_handle_, reinterpret_cast<sockaddr*>(&addr), &len);
    
    char ip[17] = {0};
    uv_ip4_name(&addr, ip, sizeof(ip));
    
    return std::string(ip) + ":" + std::to_string(ntohs(addr.sin_port));
}

void TcpClient::on_connect(uv_connect_t* req, int status) {
    TcpClient* client = static_cast<TcpClient*>(req->data);
    client->connecting_ = false;
    
    if (status < 0) {
        LOG_ERROR("Connection failed: " + std::string(uv_strerror(status)));
        if (client->connect_cb_) {
            client->connect_cb_(false);
        }
        client->schedule_reconnect();
        return;
    }
    
    client->connected_ = true;
    LOG_INFO("Connected to " + client->host_ + ":" + std::to_string(client->port_));
    
    if (client->connect_cb_) {
        client->connect_cb_(true);
    }
    
    int ret = uv_read_start(reinterpret_cast<uv_stream_t*>(&client->tcp_handle_), 
                            alloc_buffer, on_read);
    if (ret != 0) {
        LOG_ERROR("Failed to start reading: " + std::string(uv_strerror(ret)));
        client->disconnect();
    }
}

void TcpClient::on_read(uv_stream_t* stream, ssize_t nread, const uv_buf_t* buf) {
    TcpClient* client = static_cast<TcpClient*>(stream->data);
    
    if (nread > 0) {
        LOG_DEBUG("Received " + std::to_string(nread) + " bytes");
        if (client->data_cb_) {
            client->data_cb_(buf->base, nread);
        }
    } else if (nread < 0) {
        if (nread == UV_EOF) {
            LOG_INFO("Connection closed by remote");
        } else {
            LOG_ERROR("Read error: " + std::string(uv_strerror(nread)));
        }
        client->cleanup();
        if (client->close_cb_) {
            client->close_cb_();
        }
        client->schedule_reconnect();
    }
    
    if (buf->base) {
        delete[] buf->base;
    }
}

void TcpClient::on_close(uv_handle_t* handle) {
    TcpClient* client = static_cast<TcpClient*>(handle->data);
    client->connected_ = false;
    client->connecting_ = false;
    LOG_DEBUG("TCP handle closed");
}

void TcpClient::on_write(uv_write_t* req, int status) {
    if (status < 0) {
        LOG_ERROR("Write failed: " + std::string(uv_strerror(status)));
    }
    
    delete req;
}

void TcpClient::alloc_buffer(uv_handle_t* /*handle*/, size_t suggested_size, uv_buf_t* buf) {
    buf->base = new char[suggested_size];
    buf->len = suggested_size;
}

void TcpClient::reconnect_timer_cb(uv_timer_t* handle) {
    TcpClient* client = static_cast<TcpClient*>(handle->data);
    LOG_INFO("Attempting to reconnect...");
    client->connect(client->host_, client->port_);
}

void TcpClient::schedule_reconnect() {
    if (!auto_reconnect_) {
        return;
    }
    
    LOG_INFO("Scheduling reconnect in " + std::to_string(reconnect_interval_ms_) + "ms");
    uv_timer_start(&reconnect_timer_, reconnect_timer_cb, reconnect_interval_ms_, 0);
}

void TcpClient::cleanup() {
    if (connected_ || connecting_) {
        uv_read_stop(reinterpret_cast<uv_stream_t*>(&tcp_handle_));
        uv_close(reinterpret_cast<uv_handle_t*>(&tcp_handle_), on_close);
    }
}

} // namespace iot