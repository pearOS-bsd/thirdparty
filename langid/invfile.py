#!/usr/bin/env python3
"""The langid.inv file format of liblangid (macOS 26.7.2): writer, reader and a model of the reader's scoring.

SPDX-License-Identifier: BSD-2-Clause

Layout (little endian), as far as liblangid.dylib reads it (FORMAT.md has the evidence):

  0x00  "lang"
  0x04  u32 version, must be 1
  0x08  u32 offset of the first score vector     (not read by liblangid)
  0x0c  u32 end of the score vectors             (not read)
  0x10  u32 offset of the trie section
  0x14  u32 size of the trie section
  0x18  u32 offset of a second section           (not read; ours is empty)
  0x1c  u32 size of the second section           (not read)
  0x20  u32 number of languages N, at most 36
  0x24  N language codes, NUL terminated
  ....  score vectors: N bytes each, one unsigned weight per language
  trie: "trie" magic word 0x74726965, u32 0x10, u32 0x10101, u32 number of states, then nodes {u32 check, i32 base}

The trie is a double array over the bytes of UTF-16LE text.  State 1 is the root, node t is the child of state s for
byte b when t = base[s] + b + 1 and check[t] = s.  A state is the end of a key when node base[state] has
check = state; its base field is then minus the file offset of the key's score vector.
"""

import struct
import sys

MAGIC = b"lang"
TRIE_MAGIC = 0x74726965
MAX_CHARS = 400          # identifyLanguage() and liblangid look at no more than 400 start positions
MAX_MATCHES = 8          # keys matched from one start position

LANGUAGES = ("en de fr nl it es da fi nb pl pt sv hr cs hu is ro sk tr vi ja zh-Hans zh-Hant yue-Hant ko ru uk bg ar ur fa he el "
             "th hi mr").split()


def _double_array(keys):
    """keys: sorted list of (bytes, value).  Returns (check, base) lists."""
    check = [0, 0]
    base = [0, 0]
    used = bytearray(b"\x01\x01")

    def grow(n):
        if n > len(used):
            add = n - len(used) + 4096
            used.extend(bytes(add))
            check.extend([0] * add)
            base.extend([0] * add)

    start = 2
    # breadth of a node: (state, first key, last key + 1, depth)
    queue = [(1, 0, len(keys), 0)]
    head = 0
    states = 0
    while head < len(queue):
        state, lo, hi, depth = queue[head]
        queue[head] = None
        head += 1
        states += 1
        codes, ranges = [], []
        i = lo
        if len(keys[i][0]) == depth:
            codes.append(0)
            ranges.append(keys[i][1])
            i += 1
        while i < hi:
            byte = keys[i][0][depth]
            j = i + 1
            while j < hi and keys[j][0][depth] == byte:
                j += 1
            codes.append(byte + 1)
            ranges.append((i, j))
            i = j
        first = codes[0]
        pos = max(start, first + 1)
        tries = 0
        while True:
            grow(pos + 1)
            pos = used.find(0, pos)
            if pos < 0:
                pos = len(used)
                continue
            b = pos - first
            grow(b + 258)
            if all(not used[b + c] for c in codes):
                break
            pos += 1
            tries += 1
        if tries > 64:               # the low part is full: do not scan it again
            start += (pos - start) // 2
        base[state] = b
        for c, r in zip(codes, ranges):
            t = b + c
            used[t] = 1
            check[t] = state
            if c == 0:
                base[t] = -r
            else:
                queue.append((t, r[0], r[1], depth + 1))
    end = len(used)
    while end > 2 and not used[end - 1]:
        end -= 1
    end += 257                       # the reader does not check bounds: base[s] + 256 must stay inside
    grow(end)
    return check[:end], base[:end], states


def write(path, languages, table):
    """table: dict n-gram (str) -> sequence of len(languages) integers 0..255."""
    n = len(languages)
    assert 1 <= n <= 36
    head = bytearray(0x24)
    names = b"".join(code.encode("ascii") + b"\0" for code in languages)
    first = (0x24 + len(names) + 3) & ~3
    vectors = bytearray()
    seen = {}
    keys = []
    for gram, weights in table.items():
        v = bytes(weights)
        assert len(v) == n
        off = seen.get(v)
        if off is None:
            off = seen[v] = first + len(vectors)
            vectors += v
        keys.append((gram.encode("utf-16-le", "surrogatepass"), off))
    keys.sort()
    check, base, states = _double_array(keys)
    vend = first + len(vectors)
    toff = (vend + 0xfff) & ~0xfff
    nodes = bytearray(8 * len(check))
    for i, (c, b) in enumerate(zip(check, base)):
        struct.pack_into("<Ii", nodes, 8 * i, c, b)
    trie = struct.pack("<4I", TRIE_MAGIC, 0x10, 0x10101, states) + nodes
    struct.pack_into("<4s8I", head, 0, MAGIC, 1, first, vend, toff, len(trie), toff + len(trie), 0, n)
    out = bytearray(head) + names
    out += bytes(first - len(out))
    out += vectors
    out += bytes(toff - len(out))
    out += trie
    with open(path, "wb") as f:
        f.write(out)
    return len(out)


class Reader:
    """What liblangid does with a file: languages, and the summed weights of a text."""

    def __init__(self, path):
        with open(path, "rb") as f:
            self.data = d = f.read()
        if d[:4] != MAGIC or struct.unpack_from("<I", d, 4)[0] != 1:
            raise ValueError("not a langid file")
        toff, tsize = struct.unpack_from("<2I", d, 0x10)
        n = struct.unpack_from("<I", d, 0x20)[0]
        pos = 0x24
        self.languages = []
        for _ in range(n):
            end = d.index(b"\0", pos)
            self.languages.append(d[pos:end].decode("ascii"))
            pos = end + 1
        self.nodes = memoryview(d)[toff + 16:toff + tsize].cast("i")

    def matches(self, raw, start):
        nodes = self.nodes
        state = 1
        found = []
        for i in range(start, len(raw)):
            t = nodes[2 * state + 1] + raw[i] + 1
            if not 0 <= 2 * t < len(nodes) - 1 or nodes[2 * t] != state:
                break
            state = t
            leaf = nodes[2 * t + 1]
            if 0 <= 2 * leaf < len(nodes) - 1 and nodes[2 * leaf] == t and nodes[2 * leaf + 1] <= 0:
                found.append(-nodes[2 * leaf + 1])
                if len(found) == MAX_MATCHES:
                    break
        return found

    def scores(self, text):
        raw = text.encode("utf-16-le", "surrogatepass")
        n = len(self.languages)
        total = [0] * n
        for unit in range(min(len(raw) // 2, MAX_CHARS)):
            for off in self.matches(raw, 2 * unit):
                for k, w in enumerate(self.data[off:off + n]):
                    total[k] += w
        return total

    def identify(self, text):
        s = self.scores(text)
        best = max(s)
        return self.languages[s.index(best)] if best else None


if __name__ == "__main__":
    r = Reader(sys.argv[1])
    for line in sys.stdin:
        print(r.identify(line.rstrip("\n")) or "-")
