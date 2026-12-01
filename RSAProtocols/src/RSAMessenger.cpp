#include "RSAMessenger.hpp"

RSAMessenger::RSAMessenger(boost::asio::ip::port_type p_port)
    : m_io()
{
    init_asio(p_port);
    m_io.run();
}

void RSAMessenger::init_asio(boost::asio::ip::port_type p_port)
{
    m_server = std::make_shared<TCPServer>(m_io, p_port);
}
