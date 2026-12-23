"""The connect tokens a client shows a race server (docs/online/TOKENS.md; tools/online/token_check.py's layout), and
ChaCha20-Poly1305 in Python for a machine without the `cryptography` package.
"""
import os
import struct
import time


try:
    from cryptography.hazmat.primitives.ciphers.aead import ChaCha20Poly1305 as _Crypto
except ImportError:
    _Crypto = None

# ---- connect tokens (docs/online/TOKENS.md; the layout of tools/online/token_check.py's issue) ----------------------

MAGIC = b"SSX3TOK1"
PROTOCOL_ID = 0x0000000133585353          # pc/net/secure.h kSecProtocolId
VERSION = 1
TOKEN_BYTES = 308
PRIV_PLAIN = 128
MAX_ADDRS = 4
SPECTATOR_SLOT = 0xFF   # round SV2: a spectator's slot byte (pc/net/protocol.h kNetSpectator)
TOKEN_SPECTATE = 1      # round SV2: the token's spectator flag (pc/net/secure.h kSecTokenSpectate)
M32 = 0xFFFFFFFF


def _rotl(v, n):
    return ((v << n) & M32) | (v >> (32 - n))


def _rounds(s, double_rounds=10):
    def qr(a, b, c, d):
        s[a] = (s[a] + s[b]) & M32
        s[d] = _rotl(s[d] ^ s[a], 16)
        s[c] = (s[c] + s[d]) & M32
        s[b] = _rotl(s[b] ^ s[c], 12)
        s[a] = (s[a] + s[b]) & M32
        s[d] = _rotl(s[d] ^ s[a], 8)
        s[c] = (s[c] + s[d]) & M32
        s[b] = _rotl(s[b] ^ s[c], 7)
    for _ in range(double_rounds):
        qr(0, 4, 8, 12), qr(1, 5, 9, 13), qr(2, 6, 10, 14), qr(3, 7, 11, 15)
        qr(0, 5, 10, 15), qr(1, 6, 11, 12), qr(2, 7, 8, 13), qr(3, 4, 9, 14)


def hchacha20(key, nonce16):
    """HChaCha20 (draft-irtf-cfrg-xchacha 2.2), as token_check.py's."""
    s = list(struct.unpack("<4I", b"expand 32-byte k")) + list(struct.unpack("<8I", key)) \
        + list(struct.unpack("<4I", nonce16))
    _rounds(s)
    return struct.pack("<8I", *(s[0:4] + s[12:16]))


def _chacha_block(key, counter, nonce12):
    init = list(struct.unpack("<4I", b"expand 32-byte k")) + list(struct.unpack("<8I", key)) + [counter] \
        + list(struct.unpack("<3I", nonce12))
    s = list(init)
    _rounds(s)
    return struct.pack("<16I", *[(a + b) & M32 for a, b in zip(s, init)])


def _poly1305(key32, msg):
    r = int.from_bytes(key32[:16], "little") & 0x0ffffffc0ffffffc0ffffffc0fffffff
    s = int.from_bytes(key32[16:], "little")
    p, acc = (1 << 130) - 5, 0
    for i in range(0, len(msg), 16):
        acc = (acc + int.from_bytes(msg[i:i + 16] + b"\x01", "little")) * r % p
    return ((acc + s) & ((1 << 128) - 1)).to_bytes(16, "little")


def aead_encrypt_py(key, nonce12, plain, ad):
    """ChaCha20-Poly1305 (RFC 8439 section 2.8) in Python."""
    out = bytearray()
    for i in range(0, len(plain), 64):
        ks = _chacha_block(key, 1 + i // 64, nonce12)
        out += bytes(a ^ b for a, b in zip(plain[i:i + 64], ks))
    pad = lambda b: b + b"\0" * (-len(b) % 16)
    mac = pad(ad) + pad(bytes(out)) + struct.pack("<QQ", len(ad), len(out))
    return bytes(out) + _poly1305(_chacha_block(key, 0, nonce12)[:32], mac)


def aead_encrypt(key, nonce12, plain, ad):
    if _Crypto is not None:
        return _Crypto(key).encrypt(nonce12, plain, ad)
    return aead_encrypt_py(key, nonce12, plain, ad)


def _addr_bytes(text):
    host, port = text.rsplit(":", 1)
    a = [int(x) for x in host.split(".")]
    return struct.pack("<IH", (a[0] << 24) | (a[1] << 16) | (a[2] << 8) | a[3], int(port))


def issue_token(key, race, servers, slot, player, expire, now=None, rand=os.urandom, flags=0):
    """A 308-byte connect token: token_check.py's issue() (XChaCha20-Poly1305 over the private part). Round SV2: FLAGS
    (TOKEN_SPECTATE with slot SPECTATOR_SLOT: a spectator's, pc/net/secure.h kSecTokenSpectate)."""
    now = int(time.time()) if now is None else now
    expiry = now + expire
    keys, nonce, tid = rand(64), rand(24), rand(8)
    addrs = b"".join(_addr_bytes(s) for s in servers).ljust(6 * MAX_ADDRS, b"\0")
    plain = (tid + struct.pack("<QQ", player, race) + bytes([slot, flags, len(servers), 0]) + addrs + keys) \
        .ljust(PRIV_PLAIN, b"\0")
    ad = MAGIC + struct.pack("<QQ", PROTOCOL_ID, expiry)
    sealed = aead_encrypt(hchacha20(key, nonce[:16]), b"\0\0\0\0" + nonce[16:], plain, ad)
    t = (MAGIC + struct.pack("<QQQ", PROTOCOL_ID, now, expiry) + nonce + sealed
         + bytes([len(servers), slot, flags, VERSION]) + addrs + keys + struct.pack("<QQ", race, player))
    assert len(t) == TOKEN_BYTES
    return t
