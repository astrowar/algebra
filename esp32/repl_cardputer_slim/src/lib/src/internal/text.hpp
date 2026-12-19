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
  void view(std::string_view value) { out_.append(value.data(), value.size()); }
  void character(char value) { out_.push_back(value); }

  // Inteiros: signed vai por delegação ao Integer quando disponível (aritmética exata); o overload
  // de long long serve para contadores e diagnósticos, onde não há valor matemático envolvido.
  void integer(long long value);
  void integer(const Integer& value);

  // Racional na convenção pública: inteiro vira numeral, fração vira "n/d". Era regra duplicada
  // dentro do formatador; agora é definida uma vez, aqui.
  void rational(const Rational& value);

  // Decimal fixo com N casas: o mesmo caminho usado pelo visor de calculadora e pelo dump.
  void fixed(double value, unsigned decimals);

  const std::string& str() const { return out_; }
  std::string take() { return std::move(out_); }
  std::size_t size() const { return out_.size(); }

 private:
  std::string out_;
};

// Decimal fixo em string, com falha explícita: retorno false significa "a facility não conseguiu",
// e quem chama decide se devolve vazio ou reporta. Era regra escondida dentro de Numeric::to_string.
bool format_fixed(double value, unsigned decimals, std::string& out);

// Escrita direta em buffer do chamador, para quem tem capacidade fixa (identificadores gerados,
// visores embarcados) e não pode alocar. Devolve quantos caracteres foram escritos; 0 se não couber.
std::size_t write_unsigned(char* buffer, std::size_t capacity, unsigned long long value) noexcept;

// Quantos caracteres `value` ocupa em decimal — permite conferir a capacidade antes de escrever.
std::size_t decimal_length(unsigned long long value) noexcept;

}  // namespace text
}  // namespace symmath
