#!/usr/bin/env python3
"""Remove segmentos PADDING (endereco 0x00000000) de uma imagem ESP32-S3.

O esptool elf2image insere um segmento PADDING (addr 0) para alinhar o
proximo segmento a 64 KB de arquivo. O bootloader do ESP32-S3 aborta em
mmu_hal_map_region ao tentar mapear a regiao de um segmento com endereco
0 (nao alinhado). Este script reescreve o header (segment_count), remove
os segmentos addr==0 e recalcula o checksum (XOR dos bytes apos o header,
excluindo o proprio byte de checksum).
"""
import struct
import sys


def main() -> int:
    if len(sys.argv) != 3:
        print(f"uso: {sys.argv[0]} entrada.bin saida.bin", file=sys.stderr)
        return 2
    data = bytearray(open(sys.argv[1], "rb").read())
    if not data or data[0] != 0xE9:
        print("nao e uma imagem ESP (magic != 0xE9)", file=sys.stderr)
        return 1
    count = data[1]
    off = 24
    segments = []
    for _ in range(count):
        addr, length = struct.unpack_from("<II", data, off)
        segments.append((addr, length, off + 8))
        off += 8 + length
    keep = [(a, l) for a, l, _ in segments if a != 0]
    if len(keep) == count:
        print("nenhum segmento PADDING; copia verbatim")
        open(sys.argv[2], "wb").write(bytes(data))
        return 0
    # Reconstroi: header + segmentos nao-PADDING + checksum.
    out = bytearray(data[:24])
    out[1] = len(keep)
    for addr, length, data_off in segments:
        if addr == 0:
            continue
        out += struct.pack("<II", addr, length)
        out += data[data_off : data_off + length]
    checksum = 0xEF
    for b in out[24:]:
        checksum ^= b
    out.append(checksum)
    # Alinha a imagem a 16 bytes (padding 0xFF, como o esptool faz).
    while len(out) % 16:
        out.append(0xFF)
    open(sys.argv[2], "wb").write(bytes(out))
    print(f"removidos {count - len(keep)} segmento(s) PADDING; {len(out)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
