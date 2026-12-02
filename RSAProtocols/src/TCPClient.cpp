#include "TCPClient.hpp"

TCPClient::TCPClient(boost::asio::io_context& io_ctx, std::string_view host_name, std::string_view service_name)
    : m_io(io_ctx), m_res(io_ctx)
{
    async_connect(host_name, service_name);
}

void TCPClient::async_connect(std::string_view host_name, std::string_view service_name)
{
    m_host = host_name;
    m_service = service_name;
    tcp::resolver::results_type endpoints = m_res.resolve(m_host, m_service);
    
    auto inbound_connection = TCPInbound::create(m_io);

    boost::asio::async_connect(inbound_connection->socket(), endpoints, 
        std::bind(&TCPClient::on_connect, this, inbound_connection, std::placeholders::_1));
}

void TCPClient::on_connect(std::shared_ptr<TCPInbound> connection, const boost::system::error_code& e)
{
    if (!e) {
        std::cout << "Inbound message channel initialized.\n";
        m_inboundPersist = connection;
        if (m_decryptor)
            m_inboundPersist->set_decryptor(m_decryptor);
        m_inboundPersist->on_connection_start();
    }
    else {
        m_inboundPersist = nullptr;
        std::cout << "Connection failed. Attempting to reconnect to the same host.\n";
        async_connect(m_host, m_service);
    }
}

void TCPClient::check_and_reconnect()
{
    if (!m_inboundPersist || !m_inboundPersist->socket().is_open()) {
        std::cout << "Inbound connection was determined to be stale. Reconnecting.\n";
        async_connect(m_host, m_service);
    }
}

void TCPClient::set_decryption_func(std::function<std::string(std::string)> decrypt_func)
{
    m_decryptor = decrypt_func;
}

