#include <boost/asio.hpp>
#include <string_view>
#include <functional>
#include <thread>
#include <array>
#include "TCPServer.hpp"

class RSAMessenger {
public:
    RSAMessenger(boost::asio::ip::port_type p_port);
    void init_asio(boost::asio::ip::port_type p_port);

private:
    boost::asio::io_context m_io;
    std::shared_ptr<TCPServer> m_server;
};