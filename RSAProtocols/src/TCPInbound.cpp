#include "TCPInbound.hpp"
#include <iostream>

std::shared_ptr<TCPInbound> TCPInbound::create(boost::asio::io_context& io_ctx)
{
    return std::make_shared<TCPInbound>(io_ctx);
}

void TCPInbound::on_connection_start()
{
    boost::asio::async_read_until(m_socket, boost::asio::dynamic_buffer(m_inboundMsg), '\n',
        std::bind(
            &TCPInbound::handle_read,
            shared_from_this(), // this parameter for method call
            std::placeholders::_1, // error code
            std::placeholders::_2 // bytes transferred
        ));
}

void TCPInbound::handle_read(const boost::system::error_code& e, size_t bytes_transferred)
{
    if (!e) {
        std::cout << "[Other]: " << m_inboundMsg;
        m_inboundMsg = "";
        // read loop
        on_connection_start();
    }
    else {
        std::cerr << "Recieved a non-user TCP message: " << e << std::endl;
        std::cerr << "You may want to run /reconnect to fix the connection, assuming the other side is up.\n";
        m_socket.close();
    }

}

TCPInbound::TCPInbound(boost::asio::io_context& io_ctx)
    : m_socket(io_ctx)
{}
