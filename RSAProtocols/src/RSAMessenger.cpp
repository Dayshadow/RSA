#include "RSAMessenger.hpp"

RSAMessenger::RSAMessenger(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port)
    : m_io(io_ctx)
{
    init_asio(p_send_port, p_connect_addr, p_recv_port);
}

void RSAMessenger::send(std::string_view p_msg)
{
    boost::asio::post(m_io, 
        std::bind(&TCPServer::process_cin_message, m_server, std::string(p_msg)));
}

void RSAMessenger::reconnect_client()
{
    if (m_client) {
        boost::asio::post(m_io, std::bind(&TCPClient::check_and_reconnect, m_client));
    }
}

void RSAMessenger::init_asio(boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port)
{
    m_server = std::make_shared<TCPServer>(m_io, p_send_port);
    m_client = std::make_shared<TCPClient>(m_io, p_connect_addr, p_recv_port);

}
