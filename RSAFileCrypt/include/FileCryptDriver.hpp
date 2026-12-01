// CryptDriver.hpp - Top-level functionality for the application, relies on the RSA backend.
#pragma once
#include "PrintMacros.hpp"
#include "FileCrypt.hpp"
#include "RSACrypt.hpp"
#include <filesystem>
#include <fstream>
#include <array>
#include <set>

// routines
namespace Driver {
    void Keygen_Routine();
    void Encrypt_Routine();
    void Decrypt_Routine();
    void Sign_Routine();
    void Verify_Routine();
    extern std::ios init;
}

// utilities
std::vector<std::pair<std::filesystem::path, size_t>> find_key_paths(std::string_view signifier);
static std::string read_file_text(std::string_view filePath);
static bool compare_files(const std::string& p1, const std::string& p2);

template <PrimeType T>
static std::tuple<std::string, std::string, std::string> unpack_key_values(const std::tuple<Crypt::RSAPublicKey<T>, Crypt::RSAPrivateKey<T>>& tup) {
    std::stringstream n, e, d;
    n << std::hex << std::get<0>(tup).n;
    e << std::hex << std::get<0>(tup).e,
        d << std::hex << std::get<1>(tup).d;

    return { n.str(), e.str(), d.str() };
}
