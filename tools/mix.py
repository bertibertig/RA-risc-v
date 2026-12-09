#!/usr/bin/env python3
"""
Read Red Alert MIX archives (the game's packed data files), also the encrypted ones and MIX files
nested inside other MIX files.

    tools/mix.py list  ARCHIVE[/INNER.MIX ...]          list the entries (name if known, id, size)
    tools/mix.py get   ARCHIVE[/INNER.MIX ...] NAME OUT  extract one file
    tools/mix.py tree  ARCHIVE                          list nested MIX files recursively
    tools/mix.py hash  NAME ...                         print the id of a file name

Format (from CODE/MIXFILE.CPP of the EA source):
  - optional u16 0 + u16 flags (bit 0: SHA-1 digest at the end, bit 1: encrypted header)
  - header: u16 count, u32 data size, then count x { u32 id, u32 offset, u32 size } sorted by id
  - encrypted header: 80 bytes of RSA-encrypted Blowfish key (public key in CODE/CONST.CPP,
    exponent 65537), then the header in Blowfish ECB, padded to 8 bytes
  - id = Westwood CRC of the upper-case name: per little-endian 32-bit word,
    crc = rotl(crc, 1) + word (last word zero padded)
File names are not stored, only ids; names come from tools/mix-names.txt (collected from the
source and the data) and from names given on the command line.
"""
import base64
import os
import struct
import sys

from Crypto.Cipher import Blowfish  # pycryptodome

HERE = os.path.dirname(os.path.abspath(__file__))
# [PublicKey] 1= from CODE/CONST.CPP
PUBLIC_KEY = "AihRvNoIbTn85FZRYNZRcT+i6KpU+maCsEqr3Q5q+LDB5tH7Tz2qQ38V"


def _modulus():
    der = base64.b64decode(PUBLIC_KEY)
    assert der[0] == 2  # integer
    n = der[1]
    return int.from_bytes(der[2:2 + n], "big")


MODULUS = _modulus()
EXPONENT = 65537


def mix_id(name):
    data = name.upper().encode("ascii")
    data += b"\0" * (-len(data) % 4)
    crc = 0
    for (word,) in struct.iter_unpack("<I", data):
        crc = (((crc << 1) | (crc >> 31)) + word) & 0xFFFFFFFF
    return crc


def _blowfish_key(key_source):
    # 80 bytes = two 40-byte RSA blocks; each decrypts to 39 plain bytes (little-endian numbers)
    out = b""
    bits = MODULUS.bit_length()
    crypt_len = (bits + 7) // 8
    plain_len = (bits - 1) // 8
    for i in range(0, len(key_source), crypt_len):
        x = int.from_bytes(key_source[i:i + crypt_len], "little")
        out += pow(x, EXPONENT, MODULUS).to_bytes(crypt_len, "little")[:plain_len]
    return out[:56]


class Mix:
    def __init__(self, data, name="?"):
        """data: bytes-like or (file object, base offset, size) for big files on disk."""
        self.name = name
        if isinstance(data, tuple):
            self.f, self.base, self.size = data
        else:
            import io
            self.f, self.base, self.size = io.BytesIO(data), 0, len(data)
        self.digest = self.encrypted = False
        first, second = struct.unpack("<HH", self._read(0, 4))
        if first == 0:
            self.digest = bool(second & 1)
            self.encrypted = bool(second & 2)
            pos = 4
        else:
            pos = 0
        if self.encrypted:
            bf = Blowfish.new(_blowfish_key(self._read(pos, 80)), Blowfish.MODE_ECB)
            pos += 80
            head = bf.decrypt(self._read(pos, 8))
            count, self.data_size = struct.unpack("<HI", head[:6])
            hlen = 6 + count * 12
            enc_len = (hlen + 7) & ~7
            plain = head + bf.decrypt(self._read(pos + 8, enc_len - 8))
            table = plain[6:hlen]
            self.data_start = pos + enc_len
        else:
            count, self.data_size = struct.unpack("<HI", self._read(pos, 6))
            table = self._read(pos + 6, count * 12)
            self.data_start = pos + 6 + count * 12
        self.entries = {}
        for i in range(count):
            fid, off, size = struct.unpack_from("<III", table, i * 12)
            self.entries[fid] = (off, size)
        if self.data_start + self.data_size > self.size:
            raise ValueError(f"{name}: header does not fit the file (wrong key or not a MIX file)")

    def _read(self, off, n):
        self.f.seek(self.base + off)
        return self.f.read(n)

    def has(self, name):
        return mix_id(name) in self.entries

    def get(self, name_or_id):
        fid = name_or_id if isinstance(name_or_id, int) else mix_id(name_or_id)
        off, size = self.entries[fid]
        return self._read(self.data_start + off, size)

    def sub(self, name):
        """Nested MIX, read in place (no copy)."""
        off, size = self.entries[mix_id(name)]
        return Mix((self.f, self.base + self.data_start + off, size), name)


def load_names(extra=()):
    names = {}
    path = os.path.join(HERE, "mix-names.txt")
    if os.path.exists(path):
        for line in open(path, encoding="ascii"):
            line = line.strip()
            if line and not line.startswith("#"):
                names[mix_id(line)] = line.upper()
    for n in extra:
        names[mix_id(n)] = n.upper()
    return names


def open_path(path):
    """ARCHIVE or ARCHIVE/INNER.MIX/... (inner parts are names inside the MIX files)."""
    parts = path.split("/")
    i = len(parts)
    while i > 0 and not os.path.isfile("/".join(parts[:i])):
        i -= 1
    if i == 0:
        raise SystemExit(f"not found: {path}")
    outer = "/".join(parts[:i])
    m = Mix((open(outer, "rb"), 0, os.path.getsize(outer)), os.path.basename(outer))
    for inner in parts[i:]:
        m = m.sub(inner)
    return m


def tree(m, names, indent=""):
    for fid, (off, size) in sorted(m.entries.items(), key=lambda e: e[1][0]):
        n = names.get(fid)
        if n and n.endswith(".MIX"):
            s = m.sub(n)
            print(f"{indent}{n:16} {size:>11,}  {len(s.entries)} entries{'  (encrypted)' if s.encrypted else ''}")
            tree(s, names, indent + "  ")


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 1
    cmd = argv[1]
    if cmd == "hash":
        for n in argv[2:]:
            print(f"{mix_id(n):08X} {n.upper()}")
    elif cmd == "list":
        m = open_path(argv[2])
        names = load_names(argv[3:])
        print(f"# {m.name}: {len(m.entries)} entries, encrypted={m.encrypted}, digest={m.digest}")
        for fid, (off, size) in sorted(m.entries.items(), key=lambda e: e[1][0]):
            print(f"{fid:08X} {size:>11,}  {names.get(fid, '?')}")
    elif cmd == "get":
        m = open_path(argv[2])
        data = m.get(argv[3])
        with open(argv[4], "wb") as f:
            f.write(data)
        print(f"{argv[3].upper()}: {len(data):,} bytes -> {argv[4]}")
    elif cmd == "tree":
        m = open_path(argv[2])
        print(f"{m.name}: {len(m.entries)} entries{'  (encrypted)' if m.encrypted else ''}")
        tree(m, load_names(), "  ")
    else:
        print(__doc__)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
