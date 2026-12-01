#include "FileCryptDriver.hpp"

std::ios Driver::init(NULL);

void Driver::Keygen_Routine() {
    std::cout << "Pick a key size. These options are equivalent to sizeof(p) + sizeof(q). For example, if you select 2048 bits, p and q are 1024 bits each.\n"
        << " - 256 bits\n"
        << " - 512 bits\n"
        << " - 1024 bits\n"
        << " - 2048 bits\n"
        << "Do note that larger values will require a longer prime search.\n"
        << "> ";

    int bitwidth_selection = 0;
    NUMBERPROMPT(bitwidth_selection, 256, 512, 1024, 2048);


    // I'm unpacking it here, simply because its the easiest way to do it dynamically
    std::tuple<std::string, std::string, std::string> tup;
    switch (bitwidth_selection) {
    case 256:
        tup = unpack_key_values(Crypt::RSA_KeyGen<MPuint<128>>());
        break;
    case 512:
        tup = unpack_key_values(Crypt::RSA_KeyGen<MPuint<256>>());
        break;
    case 1024:
        tup = unpack_key_values(Crypt::RSA_KeyGen<MPuint<512>>());
        break;
    case 2048:
        tup = unpack_key_values(Crypt::RSA_KeyGen<MPuint<1024>>());
        break;
    default:
        assert("unreachable" && 0);
        return;
    }
    auto [n, e, d] = std::move(tup);

    std::cout << "Public key: \n    n = " << std::hex << n << "\n    e = " << e << '\n';
    std::cout << "Private key: \n    n = " << std::hex << n << "\n    d = " << d << '\n';

    bool fileStore;
    YNPROMPT(fileStore, "Store as files? (y/n)");

    if (!fileStore) return;

    std::filesystem::create_directory(std::filesystem::path("./keys"));
    std::cout << "Give the keys a signifier for later use:\n> ";
    std::string signifier;
    STRINGPROMPT(signifier, 1, 64, "Keep signifier length in range 1-63.");

    std::stringstream filepath1;
    filepath1 << "./keys/" << bitwidth_selection << "_" << signifier << ".private";
    std::stringstream filepath2;
    filepath2 << "./keys/" << bitwidth_selection << "_" << signifier << ".public";

    bool shouldReplaceFiles = true;
    if (std::filesystem::exists(filepath1.str())) {
        YNPROMPT(shouldReplaceFiles, "Key files already exist! Replace? ('n' will create new files an extra '_new' at the end. It will replace these if they already exist too!)");
    }

    if (shouldReplaceFiles) {
        std::ofstream file_private(filepath1.str());
        file_private << n << "\n" << d;
        file_private.close();

        std::ofstream file_public(filepath2.str());
        file_public << n << "\n" << e;
        file_public.close();

        std::cout << "Files \"" << filepath1.str() << "\" and \"" << filepath2.str() << "\" created.\n";
    }
    else {
        std::ofstream file_private(filepath1.str() + std::string("_new"));
        file_private << n << "\n" << d;
        file_private.close();

        std::ofstream file_public(filepath2.str() + std::string("_new"));
        file_public << n << "\n" << e;
        file_public.close();

        std::cout << "Files \"" << filepath1.str() << "\" and \"" << filepath2.str() << "\" created.\n";
    }

}

void Driver::Encrypt_Routine()
{

    std::cout << "Input the chosen signifier for the key, excluding the key size prefix.\n> ";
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
        return;
    }

    std::string n = "";
    std::string e = "";
    std::getline(publicFileText, n, '\n');
    std::getline(publicFileText, e, '\n');

    n = std::string("0x") + n;
    e = std::string("0x") + e;

    std::string inFile;
    std::string outFile;
    while (true) {
        std::cout << "Provide an input file to encrypt, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(inFile, 1, 260, "Filepath is not between 1 and 260 characters long");
        std::cout << "Provide an output file, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(outFile, 1, 260, "Filepath is not between 1 and 260 characters long");

        std::ifstream inputProd(std::filesystem::path(inFile), std::ios::in);
        if (!inputProd.is_open()) {
            std::cout << "Failed to open input file. Try again.\n";
            continue;
        }
        inputProd.close();
        break;
    }
    Crypt::RSAPublicKey<MPuint<128>> pub256;
    Crypt::RSAPublicKey<MPuint<256>> pub512;
    Crypt::RSAPublicKey<MPuint<512>> pub1024;
    Crypt::RSAPublicKey<MPuint<1024>> pub2048;

    switch (disambauguation) {
    case 256:
        pub256.n = MPuint<256>(n);
        pub256.e = MPuint<256>(e);
        Crypt::RSAEncryptFile(inFile, outFile, pub256);
        break;
    case 512:
        pub512.n = MPuint<512>(n);
        pub512.e = MPuint<512>(e);
        Crypt::RSAEncryptFile(inFile, outFile, pub512);
        break;
    case 1024:
        pub1024.n = MPuint<1024>(n);
        pub1024.e = MPuint<1024>(e);
        Crypt::RSAEncryptFile(inFile, outFile, pub1024);
        break;
    case 2048:
        pub2048.n = MPuint<2048>(n);
        pub2048.e = MPuint<2048>(e);
        Crypt::RSAEncryptFile(inFile, outFile, pub2048);
        break;
    default:
        break;
    }

}

void Driver::Decrypt_Routine()
{
    std::cout << "Input the chosen signifier for the key, excluding the key size prefix.\n> ";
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
        return;
    }

    std::string n = "";
    std::string d = "";
    std::getline(privateFileText, n, '\n');
    std::getline(privateFileText, d, '\n');

    n = std::string("0x") + n;
    d = std::string("0x") + d;

    std::string inFile;
    std::string outFile;
    while (true) {
        std::cout << "Provide an input file to decrypt, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(inFile, 1, 260, "Filepath is not between 1 and 260 characters long");
        std::cout << "Provide an output file, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(outFile, 1, 260, "Filepath is not between 1 and 260 characters long");

        std::ifstream inputProd(std::filesystem::path(inFile), std::ios::in);
        if (!inputProd.is_open()) {
            std::cout << "Failed to open input file. Try again.\n";
            continue;
        }
        inputProd.close();
        break;
    }
    Crypt::RSAPrivateKey<MPuint<128>> priv256;
    Crypt::RSAPrivateKey<MPuint<256>> priv512;
    Crypt::RSAPrivateKey<MPuint<512>> priv1024;
    Crypt::RSAPrivateKey<MPuint<1024>> priv2048;

    switch (disambauguation) {
    case 256:
        priv256.n = MPuint<256>(n);
        priv256.d = MPuint<256>(d);
        Crypt::RSADecryptFile(inFile, outFile, priv256);
        break;
    case 512:
        priv512.n = MPuint<512>(n);
        priv512.d = MPuint<512>(d);
        Crypt::RSADecryptFile(inFile, outFile, priv512);
        break;
    case 1024:
        priv1024.n = MPuint<1024>(n);
        priv1024.d = MPuint<1024>(d);
        Crypt::RSADecryptFile(inFile, outFile, priv1024);
        break;
    case 2048:
        priv2048.n = MPuint<2048>(n);
        priv2048.d = MPuint<2048>(d);
        Crypt::RSADecryptFile(inFile, outFile, priv2048);
        break;
    default:
        break;
    }
}

void Driver::Sign_Routine()
{
    std::cout << "Input the chosen signifier for the key, excluding the key size prefix.\n> ";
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

    std::stringstream privateFileText{ read_file_text(std::string("./keys/") + std::to_string(disambauguation) + std::string("_") + signifier + std::string(".private")) };
    if (privateFileText.str().empty()) {
        std::cout << "Error: Key file could not be read.\n";
        return;
    }

    std::string n = "";
    std::string d = "";
    std::getline(privateFileText, n, '\n');
    std::getline(privateFileText, d, '\n');

    n = std::string("0x") + n;
    d = std::string("0x") + d;

    std::string inFile;
    std::filesystem::path inPath;
    while (true) {
        std::cout << "Provide an input file to sign, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(inFile, 1, 260, "Filepath is not between 1 and 260 characters long");
        std::cout << "The signature will appear in the same directory, with extension \".signature\"\n";

        inPath = std::filesystem::path(inFile);
        std::ifstream inputProd(inPath, std::ios::in);
        if (!inputProd.is_open()) {
            std::cout << "Failed to open input file. Try again.\n";
            continue;
        }
        inputProd.close();
        break;
    }
    std::filesystem::path outPath = inPath.parent_path().string() + std::string("\\") + inPath.filename().string() + std::string(".signature");

    // changing the role of the private key to "act" like a public key
    Crypt::RSAPublicKey<MPuint<128>> priv256;
    Crypt::RSAPublicKey<MPuint<256>> priv512;
    Crypt::RSAPublicKey<MPuint<512>> priv1024;
    Crypt::RSAPublicKey<MPuint<1024>> priv2048;

    // to sign a chunk of data, it must be encrypted by using the private key, (n, d)
    switch (disambauguation) {
    case 256:
        priv256.n = MPuint<256>(n);
        priv256.e = MPuint<256>(d);
        Crypt::RSAEncryptFile(inFile, outPath, priv256);
        break;
    case 512:
        priv512.n = MPuint<512>(n);
        priv512.e = MPuint<512>(d);
        Crypt::RSAEncryptFile(inFile, outPath, priv512);
        break;
    case 1024:
        priv1024.n = MPuint<1024>(n);
        priv1024.e = MPuint<1024>(d);
        Crypt::RSAEncryptFile(inFile, outPath, priv1024);
        break;
    case 2048:
        priv2048.n = MPuint<2048>(n);
        priv2048.e = MPuint<2048>(d);
        Crypt::RSAEncryptFile(inFile, outPath, priv2048);
        break;
    default:
        break;
    }

}

void Driver::Verify_Routine()
{
    std::cout << "The input file will be verified against the signature which exists within the same directory.\n";
    std::cout << "Input the signifier for the key used to sign this file, excluding the key size prefix. This will be the filename of the public key after the initial underscore.\n> ";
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
    std::cout << "How many bits is the key used to sign? This will be the value of the key file's prefix.\n";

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



    std::stringstream publicFileText{ read_file_text(std::string("./keys/") + std::to_string(disambauguation) + std::string("_") + signifier + std::string(".public")) };
    if (publicFileText.str().empty()) {
        std::cout << "Error: Key file could not be read.\n";
        return;
    }

    std::string n = "";
    std::string e = "";
    std::getline(publicFileText, n, '\n');
    std::getline(publicFileText, e, '\n');

    n = std::string("0x") + n;
    e = std::string("0x") + e;

    std::string inFile;
    std::filesystem::path inPath;
    while (true) {
        std::cout << "Provide an input file to verify, either relative or absolute. Please omit spaces:\n> ";
        STRINGPROMPT(inFile, 1, 260, "Filepath is not between 1 and 260 characters long");

        inPath = std::filesystem::path(inFile);
        std::ifstream inputProd(inPath, std::ios::in);
        if (!inputProd.is_open()) {
            std::cout << "Failed to open input file. Try again.\n";
            continue;
        }
        inputProd.close();
        break;
    }

    std::filesystem::path sigPath = inPath.parent_path().string() + std::string("\\") + inPath.filename().string() + std::string(".signature");
    std::ifstream sigProd(sigPath, std::ios::in);
    if (!sigProd.is_open()) {
        std::cout << "Couldn't find an existing signature in the same directory as the original file.\n";
        return;
    }
    sigProd.close();

    // create a temporary file to compare against, since doing it in-memory would take extra work due to how I decrypt to files directly.
    std::filesystem::path tmpPath = "./tmp_sig_verify";
    Crypt::RSAPrivateKey<MPuint<128>> pub256;
    Crypt::RSAPrivateKey<MPuint<256>> pub512;
    Crypt::RSAPrivateKey<MPuint<512>> pub1024;
    Crypt::RSAPrivateKey<MPuint<1024>> pub2048;

    switch (disambauguation) {
    case 256:
        pub256.n = MPuint<256>(n);
        pub256.d = MPuint<256>(e);
        Crypt::RSADecryptFile(sigPath, tmpPath, pub256);
        break;
    case 512:
        pub512.n = MPuint<512>(n);
        pub512.d = MPuint<512>(e);
        Crypt::RSADecryptFile(sigPath, tmpPath, pub512);
        break;
    case 1024:
        pub1024.n = MPuint<1024>(n);
        pub1024.d = MPuint<1024>(e);
        Crypt::RSADecryptFile(sigPath, tmpPath, pub1024);
        break;
    case 2048:
        pub2048.n = MPuint<2048>(n);
        pub2048.d = MPuint<2048>(e);
        Crypt::RSADecryptFile(sigPath, tmpPath, pub2048);
        break;
    default:
        break;
    }

    bool wasSame = compare_files("./tmp_sig_verify", inPath.string());
    if (wasSame) {
        std::cout << "File verified - The private key with signifier \"" << signifier << "\" was used to sign this.\n";
    }
    else {
        std::cout << "File could not be verified. The signature does not match the contents of the file.";
    }

    // cstdio remove function
    remove(tmpPath.string().c_str());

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

// borrowed this code, but it's really simple anyways
bool compare_files(const std::string& p1, const std::string& p2)
{
    std::ifstream f1(p1, std::ifstream::binary | std::ios::ate);
    std::ifstream f2(p2, std::ifstream::binary | std::ios::ate);

    if (f1.fail() || f2.fail())
        return false;

    if (f1.tellg() != f2.tellg()) {
        return false;
    }

    f1.seekg(0, std::ifstream::beg);
    f2.seekg(0, std::ifstream::beg);
    return std::equal(std::istreambuf_iterator<char>(f1.rdbuf()),
        std::istreambuf_iterator<char>(),
        std::istreambuf_iterator<char>(f2.rdbuf()));
}