#include <iostream>
#include "RSAMessenger.hpp"

int main(int argc, char* argv[])
{
    try {

        int listen_port = 0;
        std::string connect_addr;
        std::string send_port;
        if (argc == 4) {
            listen_port = std::stoi(argv[1]);
            connect_addr = argv[2];
            send_port = argv[3];
        } else {
            std::cout << "Type port to recieve messages on: ";
            std::string cinstr;
            std::cin >> cinstr;
            listen_port = std::stoi(cinstr);

            std::cout << "Type address to connect to (try 127.0.0.1): ";
            std::cin >> cinstr;
            connect_addr = cinstr;

            std::cout << "Type port to send to: ";
            std::cin >> cinstr;
            send_port = cinstr;
        }

        boost::asio::io_context io;

        RSAMessenger actor(io, listen_port, connect_addr, send_port);

        std::thread io_bg([&] {
            io.run();
        });

        std::string console_line;
        while (std::getline(std::cin, console_line)) {
            if (console_line == "/exit") {
                io.stop();
                break;
            }
            else if (console_line == "/reconnect") {
                actor.reconnect_client();
            }
            actor.send_string(console_line + "\n");
        }

        io_bg.join();
    }
    catch (std::exception e) {
        std::cout << "Uncaught exception: " << e.what() << "\n";
    }
}
