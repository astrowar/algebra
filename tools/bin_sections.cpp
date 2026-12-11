// ── bin_sections — quanto do IMAGE é que custa mesmo? ────────────────────────
// Por que existe: as medições de footprint desta casa sempre vieram de
// objdump/nm em shell (tools/bin_size.py, tools/bin_code_hogs.py). Isso responde
// uma pergunta melhor e mais barata, sem toolchain externa:
//
//   UMA seção ocupada não custa o mesmo em toda plataforma. `.text` vira flash;
//   `.data` INICIALIZADA com zeros vira flash no PE host mas vai para .bss (RAM
//   zero-custosa) no ELF/ESP32 — e o registry de símbolos deste projeto tem
//   exatamente esse perfil (medido 2026-12-11: 1075.8 KB de .data, >99.9% zeros).
//   Então o número honesto por seção é: bytes alocados E bytes que realmente têm
//   conteúdo. Este exe mede os dois.
//
// O que ele faz:
//   1. lê o cabeçalho PE/COFF (ou ELF) e lista cada seção: tamanho virtual,
//      tamanho cru no arquivo, flags relevantes;
//   2. amostra cada seção alocada e reporta % de zeros + maior run contíguo de
//      zeros (bloco estático tipo registry aparece aqui, visível e nomeado);
//   3. imprime o RESUMO QUE IMPORTA PARA EMBEDDED:
//        code      = .text + exceções/pdata
//        ro        = .rdata (+ .idata/.reloc)
//        rw-zero   = dados inicializados só com zeros  -> RAM pura, flash grátis no ELF
//        rw-live   = dados com conteúdo real           -> flash E RAM no alvo
//
// Uso:  algebra_bin_sections [caminho-do-exe] [--zeros-sample N] [--top K]
// Sem argumentos usa build-gcc/algebra_demo.exe (o consumidor de referência).

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

struct Section {
    std::string name;
    std::uint32_t virtual_size = 0;
    std::uint32_t raw_size     = 0;
    std::uint32_t flags        = 0;
    std::uint32_t ptr_raw      = 0;
};

struct Image {
    std::vector<std::uint8_t> bytes;
    std::vector<Section>      sections;
    bool is_pe = false;
};

// Leitura crua do arquivo: sem mapeamento, sem dependência de Win32.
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

auto u16(const std::vector<std::uint8_t>& b, std::size_t o) -> std::uint32_t {
    return static_cast<std::uint32_t>(b[o]) | (static_cast<std::uint32_t>(b[o + 1]) << 8);
}
auto u32(const std::vector<std::uint8_t>& b, std::size_t o) -> std::uint32_t {
    return u16(b, o) | (u16(b, o + 2) << 16);
}

constexpr std::uint32_t kImg32Bit   = 0x0100u;   // Characteristics
constexpr std::uint32_t kCntInitData = 0x40u;
constexpr std::uint32_t kCntRead    = 0x40000000u;

// Flags COFF que decidem se a seção ocupa arquivo (e portanto flash).
auto parses_coff(const Image& img, std::uint32_t entry_off) -> bool {
    if (img.bytes.size() < entry_off + 2) return false;
    return true;
}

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
        (void)kImg32Bit; (void)kCntInitData; (void)kCntRead;
        (void)parses_coff;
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

// Amostra section-wise: conta zeros em blocos de 64 KiB (rápido e suficiente para
// distinguir "bloco estático de zeros" de "dados reais").
struct Scan {
    std::size_t sampled = 0;
    std::size_t zeros   = 0;
    std::size_t longest_zero_run = 0;
};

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

auto kb(std::uint64_t bytes) -> double { return static_cast<double>(bytes) / 1024.0; }

}  // namespace

int main(int argc, char** argv) {
    std::string path = "build-gcc/algebra_demo.exe";
    std::size_t stride = 65536;
    int top = 12;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--zeros-sample" && i + 1 < argc) stride = static_cast<std::size_t>(std::atoi(argv[++i]));
        else if (a == "--top" && i + 1 < argc) top = std::atoi(argv[++i]);
        else path = a;
    }

    std::vector<std::uint8_t> bytes;
    // O exe roda de qualquer pasta: o caminho default é tentado como está e com um
    // nível a mais para cima (build-gcc/ visto de dentro do diretório de build).
    bool loaded = read_file(path, bytes);
    if (!loaded && path.find("build-") != std::string::npos)
        loaded = read_file(std::string("../") + path, bytes);
    if (!loaded) {
        std::printf("não consegui ler '%s'\n", path.c_str());
        return 1;
    }
    Image img;
    if (!parse_image(bytes, img)) {
        std::printf("'%s' não é PE/ELF reconhecido\n", path.c_str());
        return 1;
    }

    std::printf("== %s (%.1f KB no arquivo) ==\n\n", path.c_str(), kb(bytes.size()));
    std::printf("%-10s %10s %10s %8s %s\n", "secao", "virt(KB)", "arq(KB)", "%zero", "maior run de zeros");

    std::uint64_t code = 0, ro = 0, rw_zero = 0, rw_live = 0, virt_total = 0;
    std::uint64_t debug_total = 0;      // secoes sem papel em runtime (debug$*, /N)
    int debug_count = 0;
    std::vector<std::pair<std::string, std::uint64_t>> biggest;

    for (const auto& s : img.sections) {
        if (s.virtual_size == 0 && s.raw_size == 0) continue;
        const bool alloc_like = !s.name.empty() && s.name[0] != '.';   // ELF sem nomes ainda
        (void)alloc_like;
        // Seção sem nome útil ("/4", "/29"...) é depuração/link metadata: agregada,
        // porque poluir a tabela com dez linhas irrelevantes esconde o que importa.
        const bool named = !s.name.empty() && s.name[0] == '.';
        if (!named) {
            debug_total += s.virtual_size;
            ++debug_count;
            continue;
        }

        Scan sc{};
        const bool measurable = s.ptr_raw > 0 && s.raw_size > 0 && s.ptr_raw < bytes.size();
        if (measurable && (s.name.find(".text") == 0 || s.name.find(".data") == 0
                           || s.name.find(".rdata") == 0 || s.name.find(".bss") == 0))
            sc = scan_section(bytes, s, stride);

        const double pct = sc.sampled ? 100.0 * static_cast<double>(sc.zeros)
                                      / static_cast<double>(sc.sampled) : -1.0;
        std::printf("%-10s %10.1f %10.1f %7.1f%% %8.1f KB\n", s.name.c_str(),
                    kb(s.virtual_size), kb(s.raw_size), pct, kb(sc.longest_zero_run));

        virt_total += s.virtual_size;
        biggest.emplace_back(s.name, s.virtual_size);

        const bool writable_data = s.name.find(".data") == 0 || s.name.find(".bss") == 0;
        if (s.name.find(".text") == 0 || s.name.find(".eh_frame") == 0
            || s.name.find(".pdata") == 0 || s.name.find(".xdata") == 0)
            code += s.virtual_size;
        else if (s.name.find(".rdata") == 0 || s.name.find(".idata") == 0
                 || s.name.find(".reloc") == 0)
            ro += s.virtual_size;
        else if (writable_data) {
            // Sem conteudo no arquivo (.bss/NOLOAD) custa igual a dados-zeros para a
            // imagem: RAM sim, flash nao.
            if (s.raw_size == 0 || pct >= 99.9) rw_zero += s.virtual_size;
            else                               rw_live += s.virtual_size;
        }
    }

    std::sort(biggest.begin(), biggest.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    if (top > 0) {
        std::printf("\n== maiores secoes ==\n");
        for (int i = 0; i < top && i < static_cast<int>(biggest.size()); ++i)
            std::printf("  %10.1f KB  %s\n", kb(biggest[i].second), biggest[i].first.c_str());
    }

    std::printf("\n== resumo para embarcado ==\n");
    std::printf("  total virtual        %9.1f KB\n", kb(virt_total));
    std::printf("  code (.text+eh/pdata) %9.1f KB   -> flash\n", kb(code));
    std::printf("  ro (.rdata et al)     %9.1f KB   -> flash\n", kb(ro));
    std::printf("  rw SOMENTE zeros      %9.1f KB   -> RAM; no ELF vira .bss (flash gratis)\n",
                kb(rw_zero));
    std::printf("  rw COM conteudo       %9.1f KB   -> flash E RAM no alvo\n", kb(rw_live));
    std::printf("  debug/metadata        %9.1f KB   (%d secoes, fora do image)\n",
                kb(debug_total), debug_count);
    std::printf("\nNotas:\n"
                "  * %%zero vem de amostragem a cada %zu bytes: em .text ele mede PADDING de\n"
                "    alinhamento, nao codigo; em .data denuncia blocos estaticos (o registry\n"
                "    de simbolos — include/algebra/core/algebra_config.hpp).\n"
                "  * Attribution por FUNCAO nao cabe aqui: um exe PE nao guarda secao por\n"
                "    simbolo. Para isso use nm --print-size (tools/bin_code_hogs.py) ou o map\n"
                "    do linker (tools/link_map.py com -Wl,-Map=...).\n",
                stride);
    return 0;
}