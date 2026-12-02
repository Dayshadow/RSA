#include <boost/asio.hpp>
#include <string_view>
#include <functional>
#include <thread>
#include <array>
#include "TCPServer.hpp"
#include "TCPClient.hpp"

class RSAMessenger {
public:
    RSAMessenger(boost::asio::io_context& io_ctx, boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port);

    void send_string(std::string_view p_msg);
    void reconnect_client();
private:
    void init_asio(boost::asio::ip::port_type p_send_port, std::string_view p_connect_addr, std::string_view p_recv_port);
    boost::asio::io_context& m_io;
    std::shared_ptr<TCPServer> m_server;
    std::shared_ptr<TCPClient> m_client;
};