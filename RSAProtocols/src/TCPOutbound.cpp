#include "TCPOutbound.hpp"
#include <iostream>
std::shared_ptr<TCPOutbound> TCPOutbound::create(boost::asio::io_context& io_ctx)
{
    return std::make_shared<TCPOutbound>(io_ctx);
}

void TCPOutbound::on_connection_start()
{
    std::cout << "Outbound message channel initialized.\n";
}

void TCPOutbound::write_outbound()
{

    boost::asio::async_write(m_socket, boost::asio::buffer(m_outboundMsg),
        std::bind(
            &TCPOutbound::handle_write,
            shared_from_this(), // this parameter for method call
            std::placeholders::_1, // error code
            std::placeholders::_2 // bytes transferred
        ));
}

std::string TCPOutbound::serialize(std::span<char> buf_view)
{
    std::ostringstream ss;
    ss << std::hex;
    for (char c : buf_view) {
        ss << std::hex << std::setfill('0') << std::setw(2) << static_cast<unsigned int>(static_cast<unsigned char>(c));
    }
    return ss.str() + "\n";
}

void TCPOutbound::handle_write(const boost::system::error_code& e, size_t bytes_transferred)
{
    if (!e) {
        std::cout << "[You] (blob, len): " << m_outboundMsg << "\n";
    }
    else {
        std::cerr << "Error in send, code: " << e << std::endl;
    }
}

TCPOutbound::TCPOutbound(boost::asio::io_context& io_ctx)
    : m_socket(io_ctx)
{}
