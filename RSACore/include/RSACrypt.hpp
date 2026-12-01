#pragma once
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/random.hpp>
#include <random>
#include <exception>
#include <type_traits>
#include <tuple>

#include "Primes.hpp"

template <typename T>
concept PrimeType = requires(T t) {
    requires boost::multiprecision::is_unsigned_number<T>::value;
    requires std::numeric_limits<T>::is_integer;
};

template <size_t Bitwidth>
using MPuint = boost::multiprecision::number<boost::multiprecision::cpp_int_backend<Bitwidth, Bitwidth, boost::multiprecision::unsigned_magnitude, boost::multiprecision::unchecked, void>>;
template <size_t Bitwidth>
using MPint = boost::multiprecision::number<boost::multiprecision::cpp_int_backend<Bitwidth, Bitwidth, boost::multiprecision::signed_magnitude, boost::multiprecision::unchecked, void>>;

namespace Crypt {

    // Populates a given boost multiprecision type with values taken from std::random_device. Should be ran infrequently.
    template <PrimeType T>
    T generate_hardware_key();

    // A faster way of generating new randomized keys, using a different key as a base.
    template <PrimeType T>
    T cycle_key(const T& p_seedKey);

    // I need to do some preprocessing here to prevent overflow, this is the easiest way to do so (doubling the size of the operand datatype during intermediate calculation)
    template <PrimeType T>
    T mult_mod_huge(const T& a, const T& b, const T& n);

    // need to use a modular algo involving repeated squaring when using numbers this big
    template <PrimeType T>
    T mod_pow_large(const T& p_base, const T& p_exp, const T& n);

    // A more involved algo for checking the primality of a large number. More expensive than the simple case, but provides a probabilistic manner of ensuring the key is prime for longer than the first few hundred.
    // https://www.geeksforgeeks.org/primality-test-set-3-miller-rabin/
    template <PrimeType T>
    bool miller_rabin_prime_test(const T& n, T d, size_t s);

    template <PrimeType T>
    bool is_probably_prime(T p_input, size_t p_iterations);

    // RSA requires large primes with sufficient confidence. An iterative approach can be used to find probabilistically good primes.
    template <PrimeType T>
    T generate_RSA_prime();

    // super simple euclidean algo
    template <PrimeType T>
    T GCD(T a, T b);

    // input and mod must be coprime, based on the euclidean algorithm
    // Has to create a lot of extra variables so might not scale to large keys well
    // an adapted version of the recursive algo, a little hard to wrap head around
    template <PrimeType T>
    T mod_inverse(T input, T p_mod);

    template <PrimeType T>
    struct RSAPublicKey {
        constexpr static size_t KEYWIDTH = std::numeric_limits<T>::digits * 2;
        using PrimeProduct_t = MPuint<KEYWIDTH>;
        PrimeProduct_t n = 0;
        PrimeProduct_t e = 0;
    };

    // for extra security, this could be further obfuscated in memory, but I won't here
    template <PrimeType T>
    struct RSAPrivateKey {
        constexpr static size_t KEYWIDTH = std::numeric_limits<T>::digits * 2;
        using PrimeProduct_t = MPuint<KEYWIDTH>;

        PrimeProduct_t n = 0;
        PrimeProduct_t d = 0;
    };

    template <PrimeType T>
    std::tuple<RSAPublicKey<T>, RSAPrivateKey<T>> RSA_KeyGen();

}
// ---------------------------------------------------------------------------------------------------------------------

// defs
template <PrimeType T>
T Crypt::generate_hardware_key() {
    constexpr size_t keySize = std::numeric_limits<T>::digits;

    // note: if there is no hardware-implemented random number generator, this might be deterministic.
    std::random_device rnd;
    T key = 0;
    constexpr size_t hardwareKeySize = sizeof(std::random_device::result_type) * 8;

    // Populate the entire key with hardware-random numbers, since the value returned by std::random_device is typically 32bit
    for (size_t bit = 0; bit < keySize; bit += hardwareKeySize) {
        key = key << hardwareKeySize;
        key = key ^ rnd();
    }

    return key;
}
template<PrimeType T>
T Crypt::cycle_key(const T& p_seedKey)
{
    constexpr size_t keySize = std::numeric_limits<T>::digits;

    // We will use the least significant 32 bits as a seed to cycle the rest of the key
    // It doesn't have to have the full key size, because we're only using it to re-attempt primality.
    uint32_t trunc_seed = (uint32_t)p_seedKey;
    std::mt19937 pseudo{ trunc_seed };
    T newKey = p_seedKey;

    // Close to what I did before, but now using the existing seed as a base for the pseudorandom generator.
    for (size_t bit = 0; bit < keySize; bit += 32) {
        newKey = newKey ^ pseudo();
        // Do not bitshift after filling in the final value
        if (bit != keySize - 32) newKey = newKey << 32;
    }

    return newKey;
}

template<PrimeType T>
T Crypt::mult_mod_huge(const T& a, const T& b, const T& n)
{
    using HUGE = MPuint<std::numeric_limits<T>::digits * 2>;
    return (((HUGE)a * (HUGE)b) % (HUGE)n).convert_to<T>();
}

template<PrimeType T>
T Crypt::mod_pow_large(const T& p_base, const T& p_exp, const T& n)
{
    if (n < 1) throw std::exception("Bad modulo divisor");

    // This method works by breaking down the expression into powers of two multiplied together, which is much easier to calculate and gives the same result
    // ex. 24 ^ 57 mod 19:
    // 57 = 0b0011 1001
    // 57 = 2^1 + 2^4 + 2^5 + 2^6
    //    =  1     8    16    32
    // calculate 24^1 mod 19, 24^8 mod 19, 24^16 mod 19, 24^32 mod 19 through repeated self-multiplication
    // multiply each of those factors for the end result

    T ret = 1;
    T e = p_exp;
    // initial reduction, important to prevent a bug
    T b = p_base % n;

    while (e > 0) {
        // if the current leading exp bit we are reading is a 1, include it in the final product
        if (e % 2 == 1)
            ret = mult_mod_huge(ret, b, n);
        // update base to be b^a mod n, crawling until we hit the last bit of the exponent
        b = mult_mod_huge(b, b, n);
        e /= 2;
    }

    return ret;
}

template<PrimeType T>
bool Crypt::miller_rabin_prime_test(const T& n, T d, size_t s)
{
    // doesn't have to be an advanced seed function, just needed for picking a random number in range
    static std::mt19937 pseudo{ static_cast<uint32_t>(rand()) };
    boost::random::uniform_int_distribution<T> dist(2, n - 2);
    T rand = dist(pseudo);
    T x = mod_pow_large(rand, d, n);

    if (x == 1 || x == n - 1) return true;

    while (d != n - 1) {
        x = mult_mod_huge(x, x, n);
        d *= 2;
        if (x == 1) return false;
        if (x == n - 1) return true;
    }
    return false;
}

template<PrimeType T>
bool Crypt::is_probably_prime(T p_input, size_t p_iterations)
{
    // these are disasterously unlikely but might as well include them for the purpose of being pedantic
    if (p_input <= 1 || p_input == 4) return false;
    if (p_input <= 3) return true; // case 2 and 3

    T d = p_input - 1; // an even number due to originally picking an odd one
    size_t s = 0;
    while (d % 2 == 0) {
        d /= 2;
        s += 1;
    }

    for (size_t i = 0; i < p_iterations; i++) {
        if (!miller_rabin_prime_test<T>(p_input, d, s))
            return false; // number is composite
    }

    return true; // was unable to disprove it being a prime
}

template<PrimeType T>
T Crypt::generate_RSA_prime()
{

    // Create a base for the large, prime number. Making sure it's odd, because its easy to do.
    T candidate = generate_hardware_key<T>() | 0b1;

    size_t attempt = 0;
    while (true) {
        // Basic primality test.
        bool simpleScreenPassed = false;
        // We will keep attempting basic divisor checks until they all pass, only then move to the more expensive Miller-Rabin test.
        while (!simpleScreenPassed) {
            simpleScreenPassed = true;
            for (auto smallPrime : PRIMES_10K) {
                if (candidate % smallPrime == 0) {
                    simpleScreenPassed = false;
                    // regenerate key and try again
                    candidate = cycle_key(candidate) | 0b1;
                    attempt++;
                    break;
                }
            }

        }

        // advanced primality test
        if (is_probably_prime(candidate, 128)) {
            break; // We found a sufficiently good prime!
        }
        else {
            candidate = cycle_key(candidate) | 0b1;
            attempt++;
        }
    }
    //std::cout << attempt << std::endl;
    return candidate;
}

template<PrimeType T>
T Crypt::GCD(T a, T b)
{
    T tmp = 0;
    while (a > 0) {
        tmp = a;
        a = b % a;
        b = tmp;
    }
    return b;
}

template<PrimeType T>
T Crypt::mod_inverse(T input, T p_mod)
{
    T runningRemainder = p_mod;
    // must be even larger due to its signed nature, otherwise I risk overflow really bad
    MPint<std::numeric_limits<T>::digits * 2> x = 1;
    MPint<std::numeric_limits<T>::digits * 2> y = 0;

    if (runningRemainder == 1)
        return 0;

    while (input > 1) {
        T quotient = input / runningRemainder;
        T tmp = runningRemainder;

        // swapping the two after updating the running remainder, similar to what happens in the simple version
        runningRemainder = input % runningRemainder;
        input = tmp;
        // need a new, wider signed tmp
        MPint<std::numeric_limits<T>::digits * 2> tmp2 = y;
        y = x - quotient * y;
        x = tmp2;
    }

    if (x < 0) x += p_mod;

    return x.convert_to<T>();
}

template<PrimeType T>
std::tuple<Crypt::RSAPublicKey<T>, Crypt::RSAPrivateKey<T>> Crypt::RSA_KeyGen()
{
    using PrimeProduct_t = MPuint<std::numeric_limits<T>::digits * 2>;

    T p = generate_RSA_prime<T>();
    T q = generate_RSA_prime<T>();
    //std::cout << p << "\n" << q << "\n";

    PrimeProduct_t n = PrimeProduct_t(p) * PrimeProduct_t(q);
    // assume they are truly prime, phi(p * q) = phi(p) * phi(q) = (p - 1) * (q - 1)
    PrimeProduct_t totient = (PrimeProduct_t(p - 1) * PrimeProduct_t(q - 1)) / GCD<T>(p - 1, q - 1);

    // choosing an encryption exponent for public key
    PrimeProduct_t e = 65537;

    // e is now proper and can be used for public encryption.
    PrimeProduct_t d = mod_inverse<PrimeProduct_t>(e, totient);

    return { RSAPublicKey<T>{n, e}, RSAPrivateKey<T>{n, d} };
}