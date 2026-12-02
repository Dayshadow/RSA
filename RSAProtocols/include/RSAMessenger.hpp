#include <boost/asio.hpp>
#include <string_view>
#include <functional>
#include <thread>
#include <array>
#include "RSAStringCrypt.hpp"
#include "TCPServer.hpp"
#include "TCPClient.hpp"

class RSAMessenger {
public:
    RSAMessenger(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port);

    void set_other_public_key(std::string n, std::string e, int key_size);
    void set_private_key(std::string n, std::string d, int key_size);

    void send_string(std::string_view p_msg);
    void reconnect_client();
private:
    void init_asio(boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port);
    boost::asio::io_context& m_io;
    std::shared_ptr<TCPServer> m_server;
    std::shared_ptr<TCPClient> m_client;

    // kinda have to blanket initialize these because key size is unknown until runtime
    Crypt::RSAPublicKey<MPuint<128>> pub256;
    Crypt::RSAPublicKey<MPuint<256>> pub512;
    Crypt::RSAPublicKey<MPuint<512>> pub1024;
    Crypt::RSAPublicKey<MPuint<1024>> pub2048;
    int m_publicKeywidth = 0;

    Crypt::RSAPrivateKey<MPuint<128>> priv256;
    Crypt::RSAPrivateKey<MPuint<256>> priv512;
    Crypt::RSAPrivateKey<MPuint<512>> priv1024;
    Crypt::RSAPrivateKey<MPuint<1024>> priv2048;
    int m_privateKeywidth = 0;
};