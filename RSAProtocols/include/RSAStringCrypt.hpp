#pragma once
#include <string_view>
#include <filesystem>
#include <fstream>
#include <bit>
#include "SingleCrypt.hpp"

// This is a bit silly of a way to use RSA, but it technically works as a very slow block cipher
// This is very similar to FileCrypt. Just reads from a stringstream instead.
namespace Crypt {
    template <PrimeType T>
    std::string RSAEncryptString(std::string input, Crypt::RSAPublicKey<T> key);

    template <PrimeType T>
    std::string RSADecryptString(std::string input, Crypt::RSAPrivateKey<T> key);
}
// ---------------------------------------------------------------------------------------------------------------------

template <PrimeType T>
std::string Crypt::RSAEncryptString(std::string input, Crypt::RSAPublicKey<T> key) 
{
    // I've learned that encryption is only proper when the block size is half of the key width, otherwise there are issues.
    // due to this, the encrypted file will be twice as large. This is likely due to sizeof(block) > log2(key.n)
    constexpr size_t BLOCKSIZE = std::numeric_limits<T>::digits / 8;
    constexpr size_t BLOCKSIZE2X = std::numeric_limits<T>::digits / 4;

    std::istringstream readStream(input, std::ios::in | std::ios::binary);
    readStream.seekg(0, std::ios::beg);
    std::vector<std::array<uint8_t, BLOCKSIZE>> plain_blocks;

    // filestream buffer to read into blockwise
    std::array<uint8_t, BLOCKSIZE> buff;
    buff.fill(0);

    // read plaintext as blocks into vector
    while (readStream.read(reinterpret_cast<char*>(buff.data()), buff.size() * sizeof(decltype(buff)::value_type))) {
        plain_blocks.push_back(buff);
        buff.fill(0);
    }

    // Get size of the plaintext
    size_t last_block_bytecount = readStream.gcount();
    size_t readSize = plain_blocks.size() * BLOCKSIZE + last_block_bytecount;
    plain_blocks.push_back(buff);

    // for simplicity, IV is zero
    MPuint<RSAPublicKey<T>::KEYWIDTH> chain = 0;

    std::vector<std::array<uint8_t, BLOCKSIZE2X>> cipher_blocks;

    // progress bar width
    constexpr size_t b_width = 50;
    float progress = 0.f;

    // iterate our chunked file
    std::cout << "Encrypting...\n";
    for (size_t i = 0; i < plain_blocks.size(); i++) {

        // progress bar nonsense
        progress = float(i) / (plain_blocks.size() - 1);
        if (i % ((plain_blocks.size() / 50) + 1) == 0) {
            size_t pos = size_t(b_width * progress);
            // term flush
            printf("\33[2K\r");
            std::cout << "[";
            for (size_t w = 0; w < b_width; w++) {
                if (w < pos) std::cout << "=";
                else if (w == pos) std::cout << "-";
                else std::cout << " ";
            }
            std::cout << "] " << int(progress * 100) << "%";
        }
        MPuint<RSAPublicKey<T>::KEYWIDTH> plain_num;
        boost::multiprecision::import_bits(plain_num, plain_blocks[i].begin(), plain_blocks[i].end(), 8, false);

        // RSA M^e mod N, this operation expands the data, since blocksize = keysize / 2
        // xoring "i" here means that this is a CTR mode of encryption
        // the shifting shenangans are also due to the bug mentioned in the first comment of the function
        chain = Crypt::RSAEncrypt(plain_num ^ (MPuint<RSAPublicKey<T>::KEYWIDTH>(i) << (RSAPublicKey<T>::KEYWIDTH / 2)), key);

        std::array<uint8_t, BLOCKSIZE2X> crypt_bin;
        crypt_bin.fill(0);
        boost::multiprecision::export_bits(chain, crypt_bin.begin(), 8, false);
        cipher_blocks.push_back(crypt_bin);
    }

    // Make it look nice
    printf("\33[2K\r");
    std::cout << "[";
    for (size_t w = 0; w < b_width; w++) {
        if (w < b_width) std::cout << "=";
        else std::cout << " ";
    }
    std::cout << "] 100%";

    // We need this extra bit of data to properly decrypt without leaving trailing zeros
    std::array<uint8_t, BLOCKSIZE2X> size_footer;
    std::memset(size_footer.data(), 0, sizeof(size_footer));
    *reinterpret_cast<size_t*>(size_footer.data()) = readSize;

    cipher_blocks.push_back(size_footer);

    std::ostringstream writeStream(std::ios::out | std::ios::binary);

    for (auto block : cipher_blocks) {
        for (auto byte : block) {
            writeStream << byte;
        }
    }

    std::cout << "\nDone!\n\n";
    return writeStream.str();
}

template <PrimeType T>
std::string Crypt::RSADecryptString(std::string input, Crypt::RSAPrivateKey<T> key) 
{
    if (input.empty()) {
        std::cerr << "Trying to decrypt an empty string. Something clearly went wrong here." << std::endl;
        return "";
    }
    constexpr size_t BLOCKSIZE = std::numeric_limits<T>::digits / 8;
    constexpr size_t BLOCKSIZE2X = std::numeric_limits<T>::digits / 4;

    std::istringstream readStream(input, std::ios::in | std::ios::binary);
    // we must do the reverse here, taking in the double-sized blocks
    std::vector<std::array<uint8_t, BLOCKSIZE2X>> cipher_blocks;

    // filestream buffer to read into, blockwise
    std::array<uint8_t, BLOCKSIZE2X> buff;
    buff.fill(0);

    const size_t to_read = buff.size() * sizeof(decltype(buff)::value_type);
    // read ciphertext as blocks into vector
    while (readStream.read(reinterpret_cast<char*>(&buff[0]), to_read) || readStream.gcount() > 0) {
        cipher_blocks.push_back(buff);
        buff.fill(0);
    }

    // Get size of the ciphertext
    size_t readSize = *reinterpret_cast<size_t*>(cipher_blocks[cipher_blocks.size() - 1].data());
    if (readSize > input.size()) {
        std::cerr << "String decryption read size footer is implausibly large. Could either be corrupt or malicious." << std::endl;
    }

    // for simplicity, IV is zero
    MPuint<RSAPrivateKey<T>::KEYWIDTH> chain = 0;

    std::vector<std::array<uint8_t, BLOCKSIZE>> plain_blocks;

    if (readSize > 1 << 20)
        std::cout << "\nWarning: Large file, may take a while\n";
    std::cout << "\nDecrypting...\n";

    constexpr size_t b_width = 50;
    float progress = 0.f;
    // exclude last block because it gives us the size
    for (size_t i = 0; i < cipher_blocks.size() - 1; i++) {

        // progress bar nonsense
        progress = float(i) / (cipher_blocks.size() - 1);
        if (i % ((cipher_blocks.size() / 50) + 1) == 0) {
            size_t pos = size_t(b_width * progress);
            printf("\33[2K\r");
            std::cout << "[";
            for (size_t w = 0; w < b_width; w++) {
                if (w < pos) std::cout << "=";
                else if (w == pos) std::cout << "-";
                else std::cout << " ";
            }
            std::cout << "] " << int(progress * 100) << "%";
        }

        MPuint<RSAPrivateKey<T>::KEYWIDTH> cipher_num;
        boost::multiprecision::import_bits(cipher_num, cipher_blocks[i].begin(), cipher_blocks[i].end(), 8, false);

        // RSA M^d mod N, CTR decrypt
        chain = Crypt::RSADecrypt(cipher_num, key) ^ (MPuint<RSAPrivateKey<T>::KEYWIDTH>(i) << (RSAPublicKey<T>::KEYWIDTH / 2));

        std::array<uint8_t, BLOCKSIZE> plain_bin;
        plain_bin.fill(0);
        boost::multiprecision::export_bits(chain.convert_to<MPuint<RSAPrivateKey<T>::KEYWIDTH / 2>>(), plain_bin.begin(), 8, false);
        plain_blocks.push_back(plain_bin);
    }

    // Make it look nice
    printf("\33[2K\r");
    std::cout << "[";
    for (size_t w = 0; w < b_width; w++) {
        if (w < b_width) std::cout << "=";
        else std::cout << " ";
    }
    std::cout << "] 100%";

    std::ostringstream writeStream(std::ios::out | std::ios::binary);

    size_t index = 0;
    for (auto block : plain_blocks) {
        for (auto byte : block) {
            if (index >= readSize) continue;
            writeStream << byte;
            index++;
        }
    }
    std::cout << "\nDone!\n\n";

    return writeStream.str();
}