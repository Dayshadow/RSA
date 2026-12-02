#pragma once
#include <iostream>
#include <ranges>
#include <string>
#include <memory>
#include <functional>
#include <boost/asio.hpp>

using boost::asio::ip::tcp;

// this is adapted from the Boost TCP connection tutorial
// this one is specialized to read data
class TCPInbound : public std::enable_shared_from_this<TCPInbound> {
public:
    static std::shared_ptr<TCPInbound> create(boost::asio::io_context& io_ctx);
    TCPInbound(boost::asio::io_context& io_ctx); // should only be called by make_shared
    tcp::socket& socket() { return m_socket; }

    void on_connection_start();
    void handle_read(const boost::system::error_code& e, size_t bytes_transferred);

    // this is not endian-safe, messages between different architectures may fail. For strings, it should be OK
    // in hindsight, I could have used boost's built-in serialization
    std::vector<char> deserialize(std::string p_str);

    void set_decryptor(std::function<std::string(std::string)> p_decryptor);
private:
    tcp::socket m_socket;
    std::string m_inboundMsg;
    std::function<std::string(std::string)> m_decryptor;
};