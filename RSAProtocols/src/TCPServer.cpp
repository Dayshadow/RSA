#include "TCPServer.hpp"
#include <iostream>

TCPServer::TCPServer(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_portNo)
    : m_io(io_ctx),
      m_acceptor(io_ctx, tcp::endpoint(tcp::v4(), p_portNo))
{
    async_accept();
}

void TCPServer::process_cin_message(std::string p_msg)
{
    if (m_outboundPersist) {
        m_outboundPersist->m_outboundMsg = p_msg;
        m_outboundPersist->write_outbound();
    }
}

void TCPServer::async_accept()
{
    auto outbound_connection = TCPOutbound::create(m_io);

    m_acceptor.async_accept(outbound_connection->socket(), 
    std::bind(&TCPServer::on_accept, this, outbound_connection, std::placeholders::_1));
}

void TCPServer::on_accept(std::shared_ptr<TCPOutbound> connection, const boost::system::error_code& e)
{
    if (!e) {
        m_outboundPersist = connection;
        // force it to stay alive
        m_outboundPersist->on_connection_start();
    }
    else {
        m_outboundPersist = nullptr;
        std::cerr << "Connection accept error: " << e << "\n";
    }

    // will always wait for a new connection (many clients are possible)
    async_accept();
}
