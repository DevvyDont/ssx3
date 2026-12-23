"""The connect token's cipher against RFC 8439's vector and the `cryptography` package."""
import os

from .. import tokens


def self_test():
    # RFC 8439 section 2.8.2's test vector, then the Python AEAD against the cryptography package on random inputs
    key = bytes(range(0x80, 0xa0))
    nonce = bytes.fromhex("070000004041424344454647")
    ad = bytes.fromhex("50515253c0c1c2c3c4c5c6c7")
    plain = (b"Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, "
             b"sunscreen would be it.")
    tag = tokens.aead_encrypt_py(key, nonce, plain, ad)[-16:]
    ok = tag.hex() == "1ae10b594f09e26a7e902ecbd0600691"
    print(f"RFC 8439 2.8.2 tag: {'OK' if ok else 'WRONG ' + tag.hex()}")
    if tokens._Crypto is None:
        print("cryptography not installed here: the comparison runs where it is (WSL)")
        return 0 if ok else 1
    for i in range(200):
        k, n, p, a = os.urandom(32), os.urandom(12), os.urandom(i % 150), os.urandom(i % 40)
        if tokens.aead_encrypt_py(k, n, p, a) != tokens._Crypto(k).encrypt(n, p, a):
            print(f"case {i}: the Python AEAD differs from cryptography's")
            return 1
    print("200 random cases: the Python AEAD equals cryptography's ChaCha20Poly1305")
    return 0 if ok else 1
