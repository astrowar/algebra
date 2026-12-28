// Único fabricante de TEXTO da biblioteca — borda entre valor tipado e caracteres.
//
// Por que existe: antes deste arquivo havia quatro lugares escrevendo texto (format.cpp com dump
// recursivo, Numeric::to_string com snprintf, identifier_generator com outro snprintf e
// format(MatchResult) por concatenação). Cada um tinha sua regra de formatação, e a política
// "sem iostream no caminho embarcado" era respeitada por convenção — dava para violá-la sem que
// nenhuma ferramenta reclamasse. Agora a regra vive aqui e tools/check_text_boundary.sh falha se
// alguém voltar a abrir um stream ou snprintf fora deste TU.
//
// O que mora aqui e o que não mora:
//   * SIM: como inteiros, racionais e decimais viram caracteres; separadores de listas.
//   * NÃO: semântica. Nada aqui decide o que uma expressão SIGNIFICA (C2: texto não é semântica);
//     quem chama é sempre uma borda já decidida (formatador, impressor de visor, diagnóstico).
//
// Em alvo embarcado este módulo é o único lugar que pode tocar facility textual do libc, e hoje ele NÃO
// tem nenhum contato: a reserva com snprintf de conversão de float foi removida por decisão registrada em
// docs/size_ledger.md §13 (PROFILE POLICY). A publicação de dígitos decimais é responsabilidade do
// FRONTEND; aqui vivem apenas dígitos produzidos por aritmética inteira e os rótulos de AUSÊNCIA. Se um
// consumidor precisar de formatação decimal ampla, ele próprio formata — nunca se reabre um printf-float
// neste TU.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace symmath {

class Rational;
class Integer;

namespace text {

// Acumulador mínimo: append de views, caracteres e números. Sem formato, sem locale, sem alocação
// além do próprio buffer (que cresce como qualquer std::string — trocar por arena é decisão à parte).
class Buffer {
 public:
  /**
   * @details Acrescenta a vista de texto ao buffer.
   */
  void view(std::string_view value);
  /**
   * @details Acrescenta um caractere ao buffer.
   */
  void character(char value);

  /**
   * @details Acrescenta um inteiro de long long ao buffer em decimal.
   */
  void integer(long long value);
  /**
   * @details Acrescenta um Integer arbitrário ao buffer em decimal.
   */
  void integer(const Integer& value);

  /**
   * @details Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d".
   */
  void rational(const Rational& value);

  /**
   * @details Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato.
   */
  void fixed(double value, unsigned decimals);

  /**
   * @details Devolve o texto acumulado no buffer.
   * @return Referência constante ao texto acumulado.
   */
  const std::string& str() const;
  /**
   * @details Transfere o texto acumulado, esvaziando o buffer.
   * @return Texto acumulado.
   */
  std::string take();
  /**
   * @details Conta os caracteres acumulados no buffer.
   * @return Número de caracteres no buffer.
   */
  std::size_t size() const;

 private:
  std::string out_;
};;

/**
 * @details Formata um decimal fixo em string, sem facility de ponto flutuante do libc.
 * @param decimals Número de casas decimais (até 18).
 * @return Verdadeiro quando o texto foi produzido; falso quando o valor ou o número de casas estão fora do alcance exato.
 */
bool format_fixed(double value, unsigned decimals, std::string& out);

// [L-CORE-DEC / B-10] ÚNICO esquema de escaping de nomes grammar-safe (Decisoes.md §9).
// Grammar-safe = token de nome da gramática do REPL: primeira letra [A-Za-z_],
// restantes [A-Za-z0-9_], com a exceção documentada de identificador GERADO no
// formato da casa (base grammar-safe + '#' + contador decimal, ex. C#1, x#0).
// `escape_name` emite nomes grammar-safe verbatim (byte-idêntico) e cita todo
// outro texto com aspas duplas e escapes (\\, \", \n, \t, \r, \xNN em hex
// minúsculo para bytes fora de 0x20..0x7e). Consumido por `format()`
// (src/core/format.cpp, via dump_name), `serialize_expression`
// (src/core/serialization.cpp) e `format(MatchResult)`
// (src/engine/patterns.cpp) — nenhum desses sítios inventa um segundo esquema.
// `decode_escaped_name` é o inverso de `escape_name` apenas para a forma citada:
// valida escapes e fecha a aspa; a forma verbatim nunca passa por ele.
bool is_grammar_safe_name(std::string_view name);
std::string escape_name(std::string_view name);
bool decode_escaped_name(std::string_view quoted, std::string& decoded);

/**
 * @details Escreve um inteiro sem sinal em decimal diretamente no buffer do chamador.
 * @return Número de caracteres escritos, ou 0 quando o buffer é nulo, vazio ou sem capacidade suficiente.
 */
std::size_t write_unsigned(char* buffer, std::size_t capacity, unsigned long long value) noexcept;

/**
 * @details Conta quantos caracteres um inteiro sem sinal ocupa em decimal.
 * @return Número de dígitos decimais.
 */
std::size_t decimal_length(unsigned long long value) noexcept;

}  // namespace text
}  // namespace symmath
