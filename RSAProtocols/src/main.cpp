#include <iostream>
#include "RSAMessenger.hpp"
#include "ProtocolsDriver.hpp"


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

        auto [private_keysize, priv_n, priv_d] = Driver::prompt_private_keypair();
        auto [public_keysize, pub_n, pub_e] = Driver::prompt_public_keypair();

        RSAMessenger actor(io, listen_port, connect_addr, send_port);
        
        actor.set_private_key(priv_n, priv_d, private_keysize);
        actor.set_other_public_key(pub_n, pub_e, public_keysize);

        // must be put in the bg to keep console input active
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
                continue;
            }

            if (!console_line.empty())
                actor.send_string(console_line);
        }

        io_bg.join();
    }
    catch (std::exception e) {
        std::cout << "Uncaught exception: " << e.what() << "\n";
    }
}
