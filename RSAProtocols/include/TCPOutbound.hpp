#pragma once
#include <boost/asio.hpp>
#include <string>
#include <memory>
#include <functional>

using boost::asio::ip::tcp;

// this is adapted from the Boost TCP connection tutorial
class TCPOutbound : public std::enable_shared_from_this<TCPOutbound> {
public:
    static std::shared_ptr<TCPOutbound> create(boost::asio::io_context& io_ctx);
    TCPOutbound(boost::asio::io_context& io_ctx); // should only be called by make_shared
    tcp::socket& socket() { return m_socket; }

    void on_connection_start();
    void handle_write(const boost::system::error_code& e, size_t bytes_transferred);
private:
    tcp::socket m_socket;
    std::string m_outboundMsg;
};