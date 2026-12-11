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

// So o que o RELATORIO usa; parsing/amostragem vivem em bin_sections_image.*
#include "bin_sections_image.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {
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
    bool loaded = binsec::read_file(path, bytes);
    if (!loaded && path.find("build-") != std::string::npos)
        loaded = binsec::read_file(std::string("../") + path, bytes);
    if (!loaded) {
        std::printf("não consegui ler '%s'\n", path.c_str());
        return 1;
    }
    binsec::Image img;
    if (!binsec::parse_image(bytes, img)) {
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
        binsec::Scan sc{};
        const bool measurable = s.ptr_raw > 0 && s.raw_size > 0 && s.ptr_raw < bytes.size();
        if (measurable && (s.name.find(".text") == 0 || s.name.find(".data") == 0
                           || s.name.find(".rdata") == 0 || s.name.find(".bss") == 0))
            sc = binsec::scan_section(bytes, s, stride);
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