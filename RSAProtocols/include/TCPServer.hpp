#pragma once
#include "TCPOutbound.hpp"

// many-to-one tcp server
class TCPServer {
public:
    TCPServer(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_portNo);

private:
    void async_accept();
    void on_accept(std::shared_ptr<TCPOutbound> connection, const boost::system::error_code& e);
    tcp::acceptor m_acceptor;
    boost::asio::io_context& m_io;
};