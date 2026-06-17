#include <iostream>
#include <string>
#include <uv.h>

struct ClientContext {
    uv_tcp_t handle;
    char buffer[1024];
};

void alloc_buffer(uv_handle_t* handle, size_t suggested_size, uv_buf_t* buf) {
    buf->base = new char[suggested_size];
    buf->len = suggested_size;
}

void on_close(uv_handle_t* handle) {
    ClientContext* ctx = static_cast<ClientContext*>(handle->data);
    std::cout << "Client disconnected" << std::endl;
    delete ctx;
}

void on_read(uv_stream_t* stream, ssize_t nread, const uv_buf_t* buf) {
    ClientContext* ctx = static_cast<ClientContext*>(stream->data);
    
    if (nread > 0) {
        std::string received(buf->base, nread);
        std::cout << "Received: " << received << std::endl;
        
        std::string response = "OK";
        uv_write_t* req = new uv_write_t;
        uv_buf_t write_buf = uv_buf_init(const_cast<char*>(response.c_str()), response.size());
        uv_write(req, stream, &write_buf, 1, nullptr);
    } else if (nread < 0) {
        if (nread == UV_EOF) {
            std::cout << "Client disconnected" << std::endl;
        } else {
            std::cerr << "Read error: " << uv_strerror(nread) << std::endl;
        }
        uv_close(reinterpret_cast<uv_handle_t*>(&ctx->handle), on_close);
    }
    
    if (buf->base) {
        delete[] buf->base;
    }
}

void on_new_connection(uv_stream_t* server, int status) {
    if (status < 0) {
        std::cerr << "New connection error: " << uv_strerror(status) << std::endl;
        return;
    }
    
    ClientContext* ctx = new ClientContext;
    uv_tcp_init(uv_default_loop(), &ctx->handle);
    ctx->handle.data = ctx;
    
    if (uv_accept(server, reinterpret_cast<uv_stream_t*>(&ctx->handle)) == 0) {
        std::cout << "New client connected" << std::endl;
        uv_read_start(reinterpret_cast<uv_stream_t*>(&ctx->handle), alloc_buffer, on_read);
    } else {
        uv_close(reinterpret_cast<uv_handle_t*>(&ctx->handle), on_close);
    }
}

int main() {
    uv_loop_t* loop = uv_default_loop();
    
    uv_tcp_t server;
    uv_tcp_init(loop, &server);
    
    struct sockaddr_in addr;
    uv_ip4_addr("0.0.0.0", 8080, &addr);
    
    uv_tcp_bind(&server, reinterpret_cast<const sockaddr*>(&addr), 0);
    
    int ret = uv_listen(reinterpret_cast<uv_stream_t*>(&server), 128, on_new_connection);
    if (ret) {
        std::cerr << "Listen error: " << uv_strerror(ret) << std::endl;
        return 1;
    }
    
    std::cout << "Test server listening on port 8080" << std::endl;
    
    uv_run(loop, UV_RUN_DEFAULT);
    
    uv_loop_close(loop);
    return 0;
}