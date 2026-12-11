#pragma once
// ── bin_sections_image — leitura crua de PE/COFF e ELF, sem toolchain externa ─────────
// Metade do `algebra_bin_sections`: só o parsing e a amostragem de zeros. O relatorio
// (o que importa para embedded: flash vs RAM por seção) fica no executavel. Separado
// porque as duas metades tem razoes de mudar diferentes -- e o gate de 200 linhas quer
// arquivos com UM motivo cada.
#include <cstdint>
#include <string>
#include <vector>

namespace binsec {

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

// Leitura crua do arquivo: sem mapeamento, sem dependencia de Win32.
[[nodiscard]] auto read_file(const std::string& path, std::vector<std::uint8_t>& out) -> bool;

// Secciona a imagem (PE/COFF ou ELF32/64). Falso quando nem uma das assinaturas casa.
[[nodiscard]] auto parse_image(const std::vector<std::uint8_t>& b, Image& out) -> bool;

// Amostra section-wise: conta zeros em blocos de `stride` bytes (rapido e suficiente
// para distinguir "bloco estatico de zeros" de "dados reais").
struct Scan {
    std::size_t sampled = 0;
    std::size_t zeros   = 0;
    std::size_t longest_zero_run = 0;
};

[[nodiscard]] auto scan_section(const std::vector<std::uint8_t>& b, const Section& s,
                                std::size_t stride) -> Scan;

}  // namespace binsec