#pragma once
#include <iostream>
#include <span>
#include <sstream>
#include "TCPOutbound.hpp"

// many-to-one tcp server
class TCPServer {
public:
    TCPServer(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_portNo);
    void send_string(std::string p_msg);

private:
    void async_accept();
    void on_accept(std::shared_ptr<TCPOutbound> connection, const boost::system::error_code& e);
    tcp::acceptor m_acceptor;
    std::shared_ptr<TCPOutbound> m_outboundPersist = nullptr;
    boost::asio::io_context& m_io;
};