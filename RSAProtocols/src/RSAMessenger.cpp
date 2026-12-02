#include "RSAMessenger.hpp"

RSAMessenger::RSAMessenger(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port)
    : m_io(io_ctx)
{
    init_asio(p_send_port, p_connect_addr, p_recv_port);
}

void RSAMessenger::set_other_public_key(std::string n, std::string e, int key_size)
{
    if (!m_client) {
        std::cerr << "Somehow, the client member class wasn't initialized before attempting to set it's public key." << std::endl;
        return;
    }
    switch (key_size) {
    case 256:
        pub256.n = MPuint<256>(n);
        pub256.e = MPuint<256>(e);
        break;
    case 512:
        pub512.n = MPuint<512>(n);
        pub512.e = MPuint<512>(e);
        break;
    case 1024:
        pub1024.n = MPuint<1024>(n);
        pub1024.e = MPuint<1024>(e);
        break;
    case 2048:
        pub2048.n = MPuint<2048>(n);
        pub2048.e = MPuint<2048>(e);
        break;
    default:
        std::cerr << "Tried to set the other party's public key with an invalid key size. Did a previous call fail?" << std::endl;
        return;
    }
    m_publicKeywidth = key_size;
}

void RSAMessenger::set_private_key(std::string n, std::string d, int key_size)
{
    switch (key_size) {
    case 256:
        priv256.n = MPuint<256>(n);
        priv256.d = MPuint<256>(d);
        m_client->set_decryption_func(
            std::bind(
                &Crypt::RSADecryptString<MPuint<128>>,
                std::placeholders::_1,
                priv256
            ));
        break;
    case 512:
        priv512.n = MPuint<512>(n);
        priv512.d = MPuint<512>(d);
        m_client->set_decryption_func(
            std::bind(
                &Crypt::RSADecryptString<MPuint<256>>,
                std::placeholders::_1,
                priv512
            ));
        break;
    case 1024:
        priv1024.n = MPuint<1024>(n);
        priv1024.d = MPuint<1024>(d);
        m_client->set_decryption_func(
            std::bind(
                &Crypt::RSADecryptString<MPuint<512>>,
                std::placeholders::_1,
                priv1024
            ));
        break;
    case 2048:
        priv2048.n = MPuint<2048>(n);
        priv2048.d = MPuint<2048>(d);
        m_client->set_decryption_func(
            std::bind(
                &Crypt::RSADecryptString<MPuint<1024>>,
                std::placeholders::_1,
                priv2048
            ));
        break;
    default:
        std::cerr << "Tried to set the other party's public key with an invalid key size. Did a previous call fail?" << std::endl;
        return;
    }
    m_privateKeywidth = key_size;
}

void RSAMessenger::send_string(std::string_view p_msg)
{
    std::string encrypted;
    switch (m_publicKeywidth) {
    case 256:
        encrypted = Crypt::RSAEncryptString(std::string(p_msg), pub256);
        break;
    case 512:
        encrypted = Crypt::RSAEncryptString(std::string(p_msg), pub512);
        break;
    case 1024:
        encrypted = Crypt::RSAEncryptString(std::string(p_msg), pub1024);
        break;
    case 2048:
        encrypted = Crypt::RSAEncryptString(std::string(p_msg), pub2048);
        break;
    default:
        std::cerr << "Tried to send encrypted message with invalid public key width. Did a previous call fail?" << std::endl;
        return;
    }
    boost::asio::post(m_io, 
        std::bind(&TCPServer::send_string, m_server, encrypted));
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
