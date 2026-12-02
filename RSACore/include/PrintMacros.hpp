#pragma once
#include <iostream>

// macros for input commands
// could make this just a constexpr function but i didn't think about it fast enough
#define YNPROMPT(boolVal, expr)       \
    do {                              \
        std::string _response = "0";  \
        while (!(std::tolower(_response.at(0)) == 'y' || std::tolower(_response.at(0)) == 'n')) { \
            std::cout << expr << "\n> "; \
            std::cin >> _response;    \
        }                             \
        boolVal = std::tolower(_response.at(0)) == 'y' ? true : false; \
    } while (false)

#define NUMBERPROMPT(numberVal, ...) \
do { \
    while (true) { \
        std::string _response; \
        std::cin >> _response; \
        try { \
            numberVal = std::stoi(_response); \
        } \
        catch (std::invalid_argument) { \
            numberVal = 0; \
        } \
        constexpr int _valid[] = { __VA_ARGS__ }; \
        if (std::find(&_valid[0], &_valid[0] + std::size(_valid), numberVal) == (&_valid[0] + std::size(_valid))) { \
            std::cout << "Could not validate selection. Reattempting...\n> "; \
            continue; \
        } \
        break; \
    } \
} while (false)

#define NUMBERPROMPT_cond(numberVal, condition) \
do { \
    while (true) { \
        std::string _response; \
        std::cin >> _response; \
        try { \
            numberVal = std::stoi(_response); \
        } \
        catch (std::invalid_argument) { \
            numberVal = 0; \
        } \
        if (!(condition)) { \
            std::cout << "Could not validate selection. Reattempting...\n> "; \
            continue; \
        } \
        break; \
    } \
} while (false)

#define STRINGPROMPT(outStr, minLen, maxLen, failDialogue) \
do { \
while (true) { \
    \
        std::cin >> outStr; \
        if (outStr.length() < minLen || outStr.length() >= maxLen) { \
            \
                std::cout << failDialogue << "\n"; \
                continue; \
        } \
        break; \
} \
} while (false)