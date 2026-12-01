#include <iostream>
#include "RSAMessenger.hpp"

int main(int argc, char* argv[])
{
    try {
        int port = 0;
        if (argc != 2) {
            std::cerr << "Usage: .\\<exe> <local port>\n";
            std::cout << "Type port to resolve: ";
            std::string port_str;
            std::cin >> port_str;
            port = std::stoi(port_str);
        }
        else {
            port = std::stoi(argv[1]);
        }
        RSAMessenger actor(port);

        //using boost::asio::ip::tcp;
        //boost::asio::io_context io;
        //tcp::resolver res(io);

        //tcp::resolver::results_type endpoints = res.resolve(argv[1], "13");
        //tcp::socket socket(io);
        //boost::asio::connect(socket, endpoints);

        //while (true) {
        //    std::array<char, 128> buf;
        //    boost::system::error_code err;

        //    size_t len = socket.read_some(boost::asio::buffer(buf), err);

        //    if (err == boost::asio::error::eof)
        //        break;
        //    else if (err)
        //        throw boost::system::system_error(err);

        //    std::cout.write(buf.data(), len);
        //}
    }
    catch (std::exception e) {
        std::cout << "Uncaught exception: " << e.what() << "\n";
    }
}
