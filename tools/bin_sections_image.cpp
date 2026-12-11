// ── Definicoes de <bin_sections_image.hpp> (o parser do algebra_bin_sections) ─────────
#include "bin_sections_image.hpp"

#include <algorithm>
#include <fstream>

namespace binsec {

auto read_file(const std::string& path, std::vector<std::uint8_t>& out) -> bool {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    in.seekg(0, std::ios::end);
    const std::streamoff n = in.tellg();
    in.seekg(0, std::ios::beg);
    out.resize(static_cast<std::size_t>(n));
    return static_cast<std::size_t>(in.read(reinterpret_cast<char*>(out.data()), n).gcount())
           == static_cast<std::size_t>(n);
}

namespace {
auto u16(const std::vector<std::uint8_t>& b, std::size_t o) -> std::uint32_t {
    return static_cast<std::uint32_t>(b[o]) | (static_cast<std::uint32_t>(b[o + 1]) << 8);
}
auto u32(const std::vector<std::uint8_t>& b, std::size_t o) -> std::uint32_t {
    return u16(b, o) | (u16(b, o + 2) << 16);
}
}  // namespace

auto parse_image(const std::vector<std::uint8_t>& b, Image& out) -> bool {
    if (b.size() < 64) return false;
    if (b[0] == 'M' && b[1] == 'Z') {                    // PE/COFF
        const std::uint32_t pe = u32(b, 0x3C);
        if (pe + 4 + 20 > b.size() || b[pe] != 'P' || b[pe + 1] != 'E') return false;
        const std::uint32_t nsec = u16(b, pe + 6);
        const std::uint32_t opt_size = u16(b, pe + 20);
        std::uint32_t off = pe + 4 + 20 + opt_size;
        out.is_pe = true;
        for (std::uint32_t i = 0; i < nsec && off + 40 <= b.size(); ++i) {
            Section s;
            s.name.assign(reinterpret_cast<const char*>(&b[off]), 8);
            while (!s.name.empty() && s.name.back() == '\0') s.name.pop_back();
            s.virtual_size = u32(b, off + 8);
            s.raw_size     = u32(b, off + 16);
            s.ptr_raw      = u32(b, off + 20);
            s.flags        = u32(b, off + 36);
            out.sections.push_back(s);
            off += 40;
        }
        return !out.sections.empty();
    }
    if (b[0] == 0x7F && b[1] == 'E' && b[2] == 'L' && b[3] == 'F') {   // ELF32/64
        const bool elf64 = b[4] == 2;
        const std::uint32_t shoff = elf64 ? u32(b, 0x28) : u32(b, 0x20);
        const std::uint16_t shentsize = elf64 ? static_cast<std::uint16_t>(u16(b, 0x3A))
                                              : static_cast<std::uint16_t>(u16(b, 0x2E));
        const std::uint16_t shnum = elf64 ? static_cast<std::uint16_t>(u16(b, 0x3C))
                                          : static_cast<std::uint16_t>(u16(b, 0x30));
        for (std::uint16_t i = 1; i < shnum; ++i) {
            const std::uint32_t o = shoff + static_cast<std::uint32_t>(i) * shentsize;
            if (o + shentsize > b.size()) break;
            Section s;
            s.name = "elf-section-" + std::to_string(i);   // nomes exigem .shstrtab
            s.virtual_size = elf64 ? u32(b, o + 0x1C) : u32(b, o + 0x20);
            s.ptr_raw      = elf64 ? u32(b, o + 0x18) : u32(b, o + 0x10);
            s.raw_size     = s.ptr_raw;
            out.sections.push_back(s);
        }
        return !out.sections.empty();
    }
    return false;
}

auto scan_section(const std::vector<std::uint8_t>& b, const Section& s, std::size_t stride)
    -> Scan {
    Scan r;
    const std::size_t begin = s.ptr_raw;
    const std::size_t end   = begin + s.raw_size;
    if (begin >= b.size()) return r;
    std::size_t run = 0;
    for (std::size_t o = begin; o < end && o < b.size(); o += stride) {
        const std::uint8_t v = b[o];
        ++r.sampled;
        if (v == 0) { ++r.zeros; ++run; r.longest_zero_run = std::max(r.longest_zero_run, run * stride); }
        else run = 0;
    }
    return r;
}

}  // namespace binsec