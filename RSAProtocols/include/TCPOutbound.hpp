#pragma once
#include <boost/asio.hpp>
#include <ranges>
#include <string>
#include <memory>
#include <functional>

using boost::asio::ip::tcp;

// this is adapted from the Boost TCP connection tutorial
// this one is specialized to write data
class TCPOutbound : public std::enable_shared_from_this<TCPOutbound> {
public:
    static std::shared_ptr<TCPOutbound> create(boost::asio::io_context& io_ctx);
    TCPOutbound(boost::asio::io_context& io_ctx); // should only be called by make_shared
    tcp::socket& socket() { return m_socket; }

    void on_connection_start();

    inline void force_set_message(std::string_view p_msg) { m_outboundMsg = p_msg; }
    // careful- m_outboundMsg must be valid for a period of time after this is called.
    // if this were to be proper, it would use more mutual exclusion.
    void write_outbound();
    void handle_write(const boost::system::error_code& e, size_t bytes_transferred);

    // this is not endian-safe, messages between different architectures may fail. For strings, it should be OK
    // in hindsight, I could have used boost's built-in serialization
    static std::string serialize(std::span<char> buf_view);
private:
    tcp::socket m_socket;
    std::string m_outboundMsg;
};