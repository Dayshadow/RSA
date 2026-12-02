#pragma once
#include <iostream>
#include <ranges>
#include <boost/asio.hpp>
#include <functional>
#include "TCPInbound.hpp"


using boost::asio::ip::tcp;

class TCPClient {
public:
    TCPClient(boost::asio::io_context& io_ctx, std::string_view host_name, std::string_view service_name);
    void check_and_reconnect();
    void set_decryption_func(std::function<std::string(std::string)> decrypt_func);
private:
    void async_connect(std::string_view host_name, std::string_view service_name);
    void on_connect(std::shared_ptr<TCPInbound> connection, const boost::system::error_code& e);

    tcp::resolver m_res;
    boost::asio::io_context& m_io;
    std::shared_ptr<TCPInbound> m_inboundPersist;
    std::string m_host;
    std::string m_service;
    std::function<std::string(std::string)> m_decryptor;
};