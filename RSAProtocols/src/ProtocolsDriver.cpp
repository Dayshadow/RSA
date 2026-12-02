#include "ProtocolsDriver.hpp"

std::ios Driver::init(NULL);

std::vector<std::pair<std::filesystem::path, size_t>> find_key_paths(std::string_view signifier);

std::tuple<int, std::string, std::string> Driver::prompt_public_keypair()
{
    std::cout << "What's the signature for your client's public key? For example, 2048_Bob.public would have the signature of Bob.\n> ";
    std::string signifier;

    std::vector<std::pair<std::filesystem::path, size_t>> foundPaths;
    while (true) {
        std::cin >> signifier;
        if (signifier.length() == 0 || signifier.length() > 64) {
            std::cout << "Invalid signifier length, keep it under 64 characters, and make sure you type something.\n";
            continue;
        }

        foundPaths = find_key_paths(signifier);
        if (foundPaths.size() == 0) {
            std::cout << "Error: signifier not found.\n> ";
            continue;
        }
        break;
    }

    int disambauguation;
    if (foundPaths.size() > 2) {
        std::cout << "Multiple keys share the signifier with different sizes, disambiguation required.\n";

        std::set<size_t> seenSizes;
        for (auto& [path, keysize] : foundPaths) {
            seenSizes.insert(keysize);
        };

        std::cout.copyfmt(init);
        std::cout << "Available bit sizes: \n";
        for (size_t size : seenSizes) {
            std::cout << " - " << (int)size << "bit\n";
        }
        std::cout << "> ";
        NUMBERPROMPT(disambauguation, 256, 512, 1024, 2048);
    }
    else {
        disambauguation = (int)foundPaths[0].second;
    }

    std::stringstream publicFileText{ read_file_text(std::string("./keys/") + std::to_string(disambauguation) + std::string("_") + signifier + std::string(".public")) };
    if (publicFileText.str().empty()) {
        std::cout << "Error: Key file could not be read.\n";
        return { 0, "", "" };
    }

    std::string n = "";
    std::string e = "";
    std::getline(publicFileText, n, '\n');
    std::getline(publicFileText, e, '\n');

    n = std::string("0x") + n;
    e = std::string("0x") + e;

    return { disambauguation, n, e };
}

std::tuple<int, std::string, std::string> Driver::prompt_private_keypair()
{
    std::cout << "What's the signifier for your private key? For example, if you see 2048_Alice.private in ./keys/, your signifier is Alice.\n> ";
    std::string signifier;
    std::vector<std::pair<std::filesystem::path, size_t>> foundPaths;
    while (true) {
        std::cin >> signifier;
        if (signifier.length() == 0 || signifier.length() > 64) {
            std::cout << "Invalid signifier length, keep it under 64 characters, and make sure you type something.\n";
            continue;
        }

        foundPaths = find_key_paths(signifier);
        if (foundPaths.size() == 0) {
            std::cout << "Error: signifier not found.> \n";
            continue;
        }
        break;
    }

    int disambauguation;
    if (foundPaths.size() > 2) {
        std::cout << "Multiple keys share the signifier with different sizes, disambiguation required.\n";

        std::set<size_t> seenSizes;
        for (auto& [path, keysize] : foundPaths) {
            seenSizes.insert(keysize);
        };

        std::cout.copyfmt(init);
        std::cout << "Available bit sizes: \n";
        for (size_t size : seenSizes) {
            std::cout << " - " << (int)size << "bit\n";
        }
        std::cout << "> ";
        NUMBERPROMPT(disambauguation, 256, 512, 1024, 2048);
    }
    else {
        disambauguation = (int)foundPaths[0].second;
    }

    std::stringstream privateFileText{ read_file_text(std::string("./keys/") + std::to_string(disambauguation) + std::string("_") + signifier + std::string(".private")) };
    if (privateFileText.str().empty()) {
        std::cout << "Error: Key file could not be read.\n";
        return { 0, "", "" };
    }

    std::string n = "";
    std::string d = "";
    std::getline(privateFileText, n, '\n');
    std::getline(privateFileText, d, '\n');

    n = std::string("0x") + n;
    d = std::string("0x") + d;

    return { disambauguation, n, d };
}

std::vector<std::pair<std::filesystem::path, size_t>> find_key_paths(std::string_view signifier) {
    std::vector<std::pair<std::filesystem::path, size_t>> ret;
    for (auto const& entry : std::filesystem::directory_iterator{ "./keys" }) {
        auto& path = entry.path();
        if (!(path.extension().string() == ".private" || path.extension().string() == ".public"))
            continue;
        bool prefixParsed = false;
        std::string prefix = "";
        std::string rest = "";
        for (auto letter : path.filename().string()) {
            if (letter == '.') break;
            if (letter == '_') {
                prefixParsed = true;
                continue;
            }
            if (!prefixParsed)
                prefix += letter;
            else
                rest += letter;
        }
        // invalid filename condition
        if (rest == "") {
            return {};
        }
        size_t keySize = 0;
        try {
            keySize = std::stoi(prefix);
        }
        catch (std::invalid_argument) {}

        constexpr std::array<int, 5> valid1[] = { 256, 512, 1024, 2048 };
        if (std::find(valid1->begin(), valid1->end(), keySize) == valid1->end())
            return {};

        if (rest == signifier)
            ret.emplace_back(path, keySize);
    }

    return ret;
}

std::string read_file_text(std::string_view filePath)
{
    std::string content;
    std::ifstream fileStream(std::filesystem::path(filePath), std::ios::in);

    if (!fileStream.is_open()) {
        std::cerr << "Could not read file " << filePath << ". File does not exist." << std::endl;
        return "";
    }

    std::string line = "";
    while (!fileStream.eof()) {
        std::getline(fileStream, line);
        content.append(line + "\n");
    }

    fileStream.close();
    return content;
}