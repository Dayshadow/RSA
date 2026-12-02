#include "TCPInbound.hpp"
#include <print>
std::shared_ptr<TCPInbound> TCPInbound::create(boost::asio::io_context& io_ctx)
{
    return std::make_shared<TCPInbound>(io_ctx);
}

void TCPInbound::on_connection_start()
{
    boost::asio::async_read_until(m_socket, boost::asio::dynamic_buffer(m_inboundMsg), '\n',
        std::bind(
            &TCPInbound::handle_read,
            shared_from_this(), // this parameter for method call
            std::placeholders::_1, // error code
            std::placeholders::_2 // bytes transferred
        ));
}

void TCPInbound::handle_read(const boost::system::error_code& e, size_t bytes_transferred)
{
    if (!e) {
        std::vector<char> inbound_buf;
        if (m_inboundMsg.back() == '\n') {
        m_inboundMsg.pop_back();
            inbound_buf = deserialize(m_inboundMsg);
        }
        else {
            std::cerr << "Inbound message missing terminator character." << std::endl;
            return;
        }
        std::string inbound_str = "";
        // convert from arbitrary char buffer to str. I coulda just kept it as a string to be honest.
        for (auto elm : inbound_buf)
            inbound_str += elm;
        
        if (m_decryptor) 
            inbound_str = m_decryptor(inbound_str);

        std::cout << "[Other]: " << inbound_str << "\n";
        m_inboundMsg = "";
        // read loop
        on_connection_start();
    }
    else {
        std::cerr << "\nRecieved a non-user TCP message: " << e << std::endl;
        std::cerr << "You may want to run /reconnect to fix the connection, assuming the other side is up.\n";
        m_socket.close();
    }

}

TCPInbound::TCPInbound(boost::asio::io_context& io_ctx)
    : m_socket(io_ctx)
{}

// very basic, hex to 0-255 bytes
std::vector<char> TCPInbound::deserialize(std::string p_str)
{
    if (p_str.starts_with("0x") || p_str.starts_with("0X")) {
        p_str.erase(0, 2);
    }
    std::vector<char> out;
    if (p_str.size() % 2 != 0) {
        std::cerr << "Trying to deserialize string with an odd number of characters. This shouldn't be possible, because it's a string of 8-bit hex.\n";
        return out;
    }
    for (auto hex : p_str | std::views::chunk(2)) {
        std::string digit = "";
        digit += hex[0];
        digit += hex[1];
        try {
            out.push_back(static_cast<char>(std::stoi(digit, nullptr, 16)));
        }
        catch (std::exception e) {
            std::cerr << "Deserialization message parse error! Invalid message character." << std::endl;
            continue;
        }
    }
    return out;
}

void TCPInbound::set_decryptor(std::function<std::string(std::string)> p_decryptor)
{
    m_decryptor = p_decryptor;
}
