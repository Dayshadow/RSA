#pragma once
#include "RSACrypt.hpp"

namespace Crypt {
	template <PrimeType T>
	MPuint<RSAPublicKey<T>::KEYWIDTH> RSAEncrypt(const MPuint<RSAPublicKey<T>::KEYWIDTH>& m, const RSAPublicKey<T>& key);

	template <PrimeType T>
	MPuint<RSAPrivateKey<T>::KEYWIDTH> RSADecrypt(const MPuint<RSAPrivateKey<T>::KEYWIDTH>& m, const RSAPrivateKey<T>& key);
}

template<PrimeType T>
MPuint<Crypt::RSAPublicKey<T>::KEYWIDTH> Crypt::RSAEncrypt(const MPuint<RSAPublicKey<T>::KEYWIDTH>& m, const Crypt::RSAPublicKey<T>& key)
{
	return Crypt::mod_pow_large(m, key.e, key.n);
}

template<PrimeType T>
MPuint<Crypt::RSAPrivateKey<T>::KEYWIDTH> Crypt::RSADecrypt(const MPuint<RSAPrivateKey<T>::KEYWIDTH>& m, const Crypt::RSAPrivateKey<T>& key)
{
	return Crypt::mod_pow_large(m, key.d, key.n);
}