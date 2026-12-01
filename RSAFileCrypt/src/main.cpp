#include "FileCryptDriver.hpp"

enum AppMode {
    _MODESTART = 0,
    NEW_KP = 1,
    ENCRYPT = 2,
    DECRYPT = 3,
    SIGN = 4,
    VERIFY = 5,
    _MODEEND
};

int main() {
    // store default console formatting for recovery
    Driver::init.copyfmt(std::cout);
    std::cout << "- RSA Encrypt-Decrypt -\n";

    AppMode mode = _MODESTART;
    while (true) { // Input loop
        std::cout << "Pick a mode (1-5):\n"
            << " 1. Generate New Keypair\n"
            << " 2. Encrypt File\n"
            << " 3. Decrypt File\n"
            << " 4. Sign File\n"
            << " 5. Verify Signature\n> ";
        std::string mode_text;
        std::cin >> mode_text;
        try {
            mode = (AppMode)std::stoi(mode_text);
        }
        catch (std::invalid_argument) {
            mode = _MODESTART;
        }
        if (mode <= _MODESTART || mode >= _MODEEND) {
            std::cout << "Invalid mode. Pick a correct option.\n\n";
            continue;
        }

        switch (mode) {
        case NEW_KP:
            Driver::Keygen_Routine();
            break;
        case ENCRYPT:
            Driver::Encrypt_Routine();
            break;
        case DECRYPT:
            Driver::Decrypt_Routine();
            break;
        case SIGN:
            Driver::Sign_Routine();
            break;
        case VERIFY:
            Driver::Verify_Routine();
            break;
        default:
            assert("unreachable" && 0);
            return 0;
        }
        bool quit;
        YNPROMPT(quit, "\nExit? (y/n)");
        if (quit) break;
    }

    return 0;
}
