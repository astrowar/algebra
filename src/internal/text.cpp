// Implementação da borda textual única. Ver internal/text.hpp para o porquê de centralizar aqui.
#include "internal/text.hpp"

#include <cmath>

// PROFILE POLICY (docs/size_ledger.md §13, "PROFILE POLICY: decimal digit publication"):
// the library publishes NO decimal digits through the libc in ANY profile. Publishing decimal digits for
// presentation belongs to the FRONTEND; the library keeps only the diagnostic minimum: true digits inside
// the reach of integer arithmetic and honest absence outside it. Two reasons: "%.*f" drags __gdtoa and
// the __pformat_emit_* family into the image (~10 KB measured), and its presence created behaviour that
// branched per build profile — the same value received digits on host and absence on flash. With the
// fallback removed, observable behaviour is identical in both profiles.

#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace text {
// Declaracoes locais (uso so neste TU; removidas do header de detalhe).
bool is_grammar_safe_name(std::string_view name);


/**
 * @details Acrescenta um inteiro de long long ao buffer em decimal.
 */
void Buffer::integer(long long value) {
  if (value == 0) {
    out_.push_back('0');
    return;
  }
  const bool negative = value < 0;
  // Magnitude em unsigned: negar o inteiro mais negativo representável seria overflow silencioso.
  unsigned long long magnitude =
      negative ? ~static_cast<unsigned long long>(value) + 1ull : static_cast<unsigned long long>(value);
  char digits[24];
  std::size_t count = 0;
  while (magnitude != 0 && count < sizeof(digits)) {
    digits[count++] = static_cast<char>('0' + (magnitude % 10u));
    magnitude /= 10u;
  }
  if (negative) out_.push_back('-');
  for (std::size_t index = count; index > 0; --index) out_.push_back(digits[index - 1]);
}

/**
 * @details Acrescenta um Integer arbitrário ao buffer em decimal.
 */
void Buffer::integer(const Integer& value) {
  // Integer já sabe se escrever em decimal sem fluxo: reaproveitar evita uma segunda regra de
  // formatação para inteiros arbitrários (D7).
  out_.append(value.to_decimal());
}

/**
 * @details Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d".
 */
void Buffer::rational(const Rational& value) {
  if (value.is_integer()) {
    integer(value.numerator());
    return;
  }
  integer(value.numerator());
  character('/');
  integer(value.denominator());
}

namespace {

/**
 * @details Testa se um valor está dentro da faixa nominal de formatação decimal exata.
 * @return Verdadeiro para valores em [-1e18, 1e18].
 */
bool within_exact_range(double value) { return value >= -1e18 && value <= 1e18; }

}  // namespace

namespace {

bool is_name_base_char(char c, bool first) {
  const bool alpha = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
  if (first) return alpha;
  return alpha || (c >= '0' && c <= '9');
}

int hex_value(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

}  // namespace

bool is_grammar_safe_name(std::string_view name) {
  if (name.empty() || !is_name_base_char(name[0], true)) return false;
  for (std::size_t i = 1; i < name.size(); ++i) {
    if (name[i] == '#') {
      // Sufixo GERADO: '#' exatamente uma vez, só no fim, seguido de >=1 dígito.
      if (i + 1 >= name.size()) return false;
      for (std::size_t k = i + 1; k < name.size(); ++k)
        if (name[k] < '0' || name[k] > '9') return false;
      return true;
    }
    if (!is_name_base_char(name[i], false)) return false;
  }
  return true;
}

std::string escape_name(std::string_view name) {
  if (is_grammar_safe_name(name)) return std::string(name);
  static const char kHex[] = "0123456789abcdef";
  std::string out;
  out.push_back('"');
  for (const unsigned char c : name) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\t': out += "\\t"; break;
      case '\r': out += "\\r"; break;
      default:
        if (c >= 0x20 && c <= 0x7e) {
          out.push_back(static_cast<char>(c));
        } else {
          out += "\\x";
          out.push_back(kHex[(c >> 4) & 0xF]);
          out.push_back(kHex[c & 0xF]);
        }
    }
  }
  out.push_back('"');
  return out;
}

bool decode_escaped_name(std::string_view quoted, std::string& decoded) {
  if (quoted.size() < 2 || quoted.front() != '"') return false;
  decoded.clear();
  decoded.reserve(quoted.size());
  for (std::size_t i = 1; i < quoted.size(); ++i) {
    const unsigned char c = static_cast<unsigned char>(quoted[i]);
    if (c == '"') {
      if (i + 1 != quoted.size()) return false;  // aspa fechada antes do fim
      return true;
    }
    if (c == '\\') {
      if (++i >= quoted.size()) return false;
      switch (quoted[i]) {
        case '"': decoded.push_back('"'); break;
        case '\\': decoded.push_back('\\'); break;
        case 'n': decoded.push_back('\n'); break;
        case 't': decoded.push_back('\t'); break;
        case 'r': decoded.push_back('\r'); break;
        case 'x': {
          if (i + 2 >= quoted.size()) return false;
          const int hi = hex_value(quoted[i + 1]);
          const int lo = hex_value(quoted[i + 2]);
          if (hi < 0 || lo < 0) return false;
          decoded.push_back(static_cast<char>((hi << 4) | lo));
          i += 2;
          break;
        }
        default: return false;  // escape desconhecido
      }
      continue;
    }
    if (c < 0x20 || c > 0x7e) return false;  // escape_name nunca emite byte bruto fora da faixa
    decoded.push_back(static_cast<char>(c));
  }
  return false;  // aspa não fechada
}

/**
 * @details Formata um decimal fixo em string, sem facility de ponto flutuante do libc.
 * @param decimals Número de casas decimais (até 18).
 * @return Verdadeiro quando o texto foi produzido; falso quando o valor ou o número de casas estão fora do alcance exato.
 */
bool format_fixed(double value, unsigned decimals, std::string& out) {
  if (std::isnan(value)) {
    out = "nan";
    return true;
  }
  if (std::isinf(value)) {
    out = value > 0 ? "inf" : "-inf";
    return true;
  }
  // Beyond the reach of truthful integer arithmetic: answer honestly instead of printing digits.
  if (decimals > 18 || !within_exact_range(value)) return false;

  // Potências de 10 tabeladas: evita pow() (outra dependência de float) e mantém o arredondamento em
  // um único sítio. Arredonda em meio-para-cima, que é o comportamento esperado do visor.
  static constexpr unsigned long long kScale[19] = {
      1ull, 10ull, 100ull, 1000ull, 10000ull, 100000ull, 1000000ull, 10000000ull, 100000000ull,
      1000000000ull, 10000000000ull, 100000000000ull, 1000000000000ull, 10000000000000ull,
      100000000000000ull, 1000000000000000ull, 10000000000000000ull, 100000000000000000ull,
      1000000000000000000ull};

  // REVIEW(contract)[likely]: format_fixed(-1.5, 0) -> "-2" (arredonda a magnitude, ou seja, afastado de zero); expected meio-para-cima (-1), como o comentario acima promete.
  const bool negative = value < 0;
  const double magnitude = negative ? -value : value;
  // SCALE GUARD [SHC-186]: before narrowing into u64, require that |x|·10^d+0.5 fits in u64; otherwise
  // the integer part would COLLAPSE-A-ZERO-SILENTLY (measured in c36: approximate(1e15) → '~0.000000';
  // d=6 ceiling floor((2^64−1)/10^6)=18446744073709 OK, +2 ulp printed '0.000000'; d=18 lied for |x|≥19).
  // On trigger the honest absence channel takes over; the '~' marker survives untouched here because the
  // caller puts it ON TOP of whatever this layer produces.
  // EB-03: escalar `magnitude * 10^d` em double perde os dígitos baixos quando
  // o produto passa de 2^53 (ex.: 999999999999 * 1e6 arredonda para
  // ...000064, e o visor imprimia .000064 com erro_acotado 0.0). Separar a
  // parte inteira (exata via modf, Sterbenz) e escalar só a fração: a
  // multiplicação parte_inteira * 10^d é aritmética INTEIRA u64, sem perda.
  // O guard de u64 fica sobre a parte inteira (int*scale + frac_round ≤ u64).
  double int_part_d, frac_part;
  std::modf(magnitude, &int_part_d);
  frac_part = magnitude - int_part_d;   // exata (Sterbenz: frac_part ∈ [0,1))
  const unsigned long long scale = kScale[decimals];
  const unsigned long long int_part = static_cast<unsigned long long>(int_part_d);
  if (int_part > UINT64_MAX / scale) return false;   // parte inteira escalada estoura u64
  const unsigned long long frac_round =
      static_cast<unsigned long long>(frac_part * static_cast<double>(scale) + 0.5);
  if (frac_round > UINT64_MAX - int_part * scale) return false;  // arredondamento estoura u64
  const unsigned long long total = int_part * scale + frac_round;

  Buffer scratch;
  if (negative) out.push_back('-');
  scratch.integer(total / kScale[decimals]);
  out.append(scratch.str());
  if (decimals == 0) return true;

  out.push_back('.');
  unsigned long long rest = total % kScale[decimals];
  unsigned long long divisor = kScale[decimals - 1];
  while (divisor != 0) {
    out.push_back(static_cast<char>('0' + static_cast<int>(rest / divisor)));
    rest %= divisor;
    divisor /= 10ull;
  }
  return true;
}

/**
 * @details Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato.
 */
void Buffer::fixed(double value, unsigned decimals) {
  std::string rendered;
  if (!format_fixed(value, decimals, rendered)) {
    out_.append("?");   // marcavisível: melhor "?" do que um número truncado parecendo válido
    return;
  }
  out_.append(rendered);
}

/**
 * @details Conta quantos caracteres um inteiro sem sinal ocupa em decimal.
 * @return Número de dígitos decimais.
 */
std::size_t decimal_length(unsigned long long value) noexcept {
  std::size_t length = 1;
  while (value >= 10ull) {
    value /= 10ull;
    ++length;
  }
  return length;
}

/**
 * @details Escreve um inteiro sem sinal em decimal diretamente no buffer do chamador.
 * @return Número de caracteres escritos, ou 0 quando o buffer é nulo, vazio ou sem capacidade suficiente.
 */
std::size_t write_unsigned(char* buffer, std::size_t capacity, unsigned long long value) noexcept {
  if (buffer == nullptr || capacity == 0) return 0;
  const std::size_t needed = decimal_length(value);
  if (capacity < needed) return 0;   // quem chama confere antes; nada de truncar em silêncio
  std::size_t index = needed;
  do {
    buffer[--index] = static_cast<char>('0' + static_cast<int>(value % 10ull));
    value /= 10ull;
  } while (value != 0 && index > 0);
  return needed;
}

}  // namespace text

// --- métodos extraídos do header (declarações ficam no .hpp) ---
namespace text {

/**
 * @details Acrescenta a vista de texto ao buffer.
 */
void Buffer::view(std::string_view value) { out_.append(value.data(), value.size()); }

/**
 * @details Acrescenta um caractere ao buffer.
 */
void Buffer::character(char value) { out_.push_back(value); }

/**
 * @details Devolve o texto acumulado no buffer.
 * @return Referência constante ao texto acumulado.
 */
const std::string& Buffer::str() const { return out_; }

/**
 * @details Transfere o texto acumulado, esvaziando o buffer.
 * @return Texto acumulado.
 */
std::string Buffer::take() { return std::move(out_); }

/**
 * @details Conta os caracteres acumulados no buffer.
 * @return Número de caracteres no buffer.
 */
std::size_t Buffer::size() const { return out_.size(); }

}  // namespace text
}  // namespace symmath
