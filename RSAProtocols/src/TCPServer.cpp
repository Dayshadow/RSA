#include "TCPServer.hpp"

TCPServer::TCPServer(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_portNo)
    : m_io(io_ctx),
      m_acceptor(io_ctx, tcp::endpoint(tcp::v4(), p_portNo))
{
    async_accept();
}

void TCPServer::async_accept()
{
    auto inbound_connection = TCPOutbound::create(m_io);

    m_acceptor.async_accept(inbound_connection->socket(), 
    std::bind(&TCPServer::on_accept, this, inbound_connection, std::placeholders::_1));
}

void TCPServer::on_accept(std::shared_ptr<TCPOutbound> connection, const boost::system::error_code& e)
{
    if (!e) {
        connection->on_connection_start();
    }

    // will always wait for a new connection (many clients are possible)
    async_accept();
}
