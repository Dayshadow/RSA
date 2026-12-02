#pragma once
#include "PrintMacros.hpp"
#include "RSACrypt.hpp"
#include <filesystem>
#include <fstream>
#include <array>
#include <set>

namespace Driver {
    std::tuple<int, std::string, std::string> prompt_public_keypair();
    std::tuple<int, std::string, std::string> prompt_private_keypair();
    extern std::ios init;
}

std::vector<std::pair<std::filesystem::path, size_t>> find_key_paths(std::string_view signifier);
static std::string read_file_text(std::string_view filePath);
