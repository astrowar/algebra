// parse.cpp — parser público texto→Expression (DEC-49 fatia-α). Mecanismo e fronteiras:
//
// GRAMÁTICA PINADA ANTES DO CÓDIGO pela arbitragem DEC-49 (contrato no header core/parse.hpp):
//   expr := termo (('+'|'-') termo)*          // '-' espelha operator-(a,b)=add(a,mul(-1,b))
//   termo := unario (('*'|'/') unario)*       // esquerda; '/' espelha operator/: mul(a,pow(b,-1))
//   unario := ('-'|'+') unario | potencia     // L1: unário MAIS FRACO que potência (-2^2=-(2^2))
//   potencia := atomo ['^' unario]            // L2: direita-associativa (2^3^2=2^(3^2))
//   atomo := numero | nome | '(' expr ')' | '|' expr '|'
// Sinal colado a literal numérico vira RACIONAL NEGATIVO canônico, SALVO quando o literal é
// seguido de '^' (aí o sinal desce como unário sobre a potência inteira — razão da linha L1).
//
// POR QUE try_parse nunca toca o canal trap: em SYMMATH_NO_EXCEPTIONS um reject() aborta o
// processo; logo toda recusa é DETECTADA ANTES de invocar fábricas que validam (denominador
// zero, comprimento de identificador, corrente de dígitos, orçamento de profundidade). O açúcar
// parse() roteia pelo ponto único D8/D17: ResourceLimit → reject_overflow, demais → reject().
//
// ORÇAMENTOS (degeneradas vinculantes DEC-49 — recusa-JAMAIS-crash):
//   * profundidade de RECURSÃO textual guarda o canal ÚNICO D4 (internal::stack_budget.hpp — A3:
//     mesmo teto que node_build/CORE-DEPTH-ABORT lê; nenhum número literal duplicado);
//   * criações de NÓ ficam abaixo do teto defensivo de AST do node_build (push_operand recusa
//     operando com altura >= max_depth; a guarda aqui dispara antes de qualquer tal construção);
//   * correntes de dígitos acima de kMaxLiteralDigits recusam (truncamento silencioso proibido).
#include "symmath/core/parse.hpp"

// A3 (CONVENTIONS): interna lida porque o parser PRECISA do mesmo teto defensivo que o resto da
// casa usa para profundidade — duplicar o número criaria segunda verdade sobre o orçamento D4.
#include "internal/stack_budget.hpp"

#include "symmath/core/constants.hpp"

#include "symmath/core/trap.hpp"

#include <string>
#include <string_view>

namespace symmath {
namespace {

// Teto declarado da fronteira pública: Integer é arbitrário (D7), então não há overflow aritmético
// possível — o teto existe para recusar consumo desproporcional de memória em uma única corrente.
constexpr std::size_t kMaxLiteralDigits = 1024;

// Motivos NOMEADOS ASCII (o offset viaja no ParseOutcome; nada de format dinâmico na biblioteca).
constexpr char kR_vazia[] = "parser: entrada vazia ou apenas espacos";
constexpr char kR_truncada[] = "parser: entrada truncada (expressao esperada)";
constexpr char kR_inesperado[] = "parser: caractere inesperado";
constexpr char kR_implicita[] = "parser: multiplicacao implicita fora da fatia-alfa (DEC-49 Q2)";
constexpr char kR_cientifica[] = "parser: notacao cientifica fora da fatia-alfa (DEC-49 Q5)";
constexpr char kR_unicode[] = "parser: byte nao-ASCII (>=0x80) recusado (DEC-49 Q6)";
constexpr char kR_desconhecido[] =
    "parser: nome desconhecido seguido de '(' (DEC-49 Q7 / COR-01b)";
constexpr char kR_constante[] = "parser: constante pi/e/i seguida de '(' nao e aplicavel na alfa";
constexpr char kR_parenteses[] =
    "parser: funcao do catalogo exige chamada com parenteses";
constexpr char kR_multiarg[] = "parser: funcoes da fatia-alfa aceitam um unico argumento";
constexpr char kR_denom[] = "parser: fracao literal com denominador zero";
constexpr char kR_decimal[] = "parser: decimal malformado (espera-se digito apos '.')";
constexpr char kR_nome[] = "parser: identificador excede Identifier::max_length";
constexpr char kR_digitos[] =
    "parser: corrente de digitos excede o teto declarado da fronteira";
constexpr char kR_profundidade[] =
    "parser: aninhamento excede o orcamento de profundidade (D4)";

bool eh_digito(char c) { return c >= '0' && c <= '9'; }
bool eh_letra(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool eh_nome_char(char c) { return eh_letra(c) || c == '_' || eh_digito(c); }
bool eh_espaco(char c) { return c == ' ' || c == '\t'; }

// Subconjunto unário ESCALAR do catálogo: relacionais/lógicos (Ev*) e BigO NÃO são funções
// escalares aplicáveis na α — seus nomes seguem sendo símbolos opacos (sem segunda verdade).
bool kind_eh_unario_escalar(FnKind kind) {
  switch (kind) {
    case FnKind::Sin:
    case FnKind::Cos:
    case FnKind::Tan:
    case FnKind::Exp:
    case FnKind::Log:
    case FnKind::Gamma:
    case FnKind::Abs:
    case FnKind::ArcSin:
    case FnKind::ArcCos:
    case FnKind::ArcTan:
    case FnKind::Sinh:
    case FnKind::Cosh:
    case FnKind::Tanh:
    case FnKind::Erf:
    case FnKind::Floor:
    case FnKind::Sign:
      return true;
    default:
      return false;
  }
}

class Parser {
 public:
  explicit Parser(std::string_view text) : texto_(text) {
    orcamento_nos_ = internal::stack_budget_max_depth();
    orcamento_recursao_ = internal::stack_budget_max_depth();
  }

  Expression executar() {
    pular_espacos();
    if (pos_ == texto_.size()) {
      registrar(FailureKind::InvalidArgument, kR_vazia, texto_.size() + 1);
      return Expression();
    }
    const Expression valor = expr();
    if (erro_) return Expression();
    pular_espacos();
    if (pos_ != texto_.size()) residue();
    return erro_ ? Expression() : valor;
  }

  bool erro() const { return erro_; }
  FailureKind kind() const { return kind_; }
  const char* motivo() const { return motivo_; }
  std::size_t offset() const { return offset_; }

 private:
  std::string_view texto_;
  std::size_t pos_ = 0;
  bool erro_ = false;
  FailureKind kind_ = FailureKind::None;
  const char* motivo_ = nullptr;
  std::size_t offset_ = 0;
  int nos_ = 0;              // criações de nó desde a entrada (teto: node_build/CORE-DEPTH)
  int recursao_ = 0;         // descidas TEXTUAIS de grupo/sinal (teto: pilha D4)
  int orcamento_nos_ = 0;
  int orcamento_recursao_ = 0;
  std::size_t grupo_aberto_ = 0;  // '(' mais externo (1-based) p/ erros de orçamento
  // Fração-literal (dígitos/dígitos ⇒ Rational exato) existe SOMENTE como primeiro fator de um
  // termo: após um operador, a barra pertence à OPERação esquerda-associativa (L3 pinada —
  // "x/2/3" = (x/2)/3; expoentes também desligam: "x^2/3" = (x²)/3). Contexto, não lookahead.
  bool fracao_permitida_ = true;

  std::size_t tam() const { return texto_.size(); }

  void registrar(FailureKind kind, const char* motivo, std::size_t offset) {
    if (!erro_) {  // Q3: primeiro erro vence
      erro_ = true;
      kind_ = kind;
      motivo_ = motivo;
      offset_ = offset;
    }
  }

  bool reserve_no() {
    if (++nos_ > orcamento_nos_) {
      registrar(FailureKind::ResourceLimit, kR_profundidade, grupo_aberto_ != 0 ? grupo_aberto_ : 1);
      return false;
    }
    return true;
  }

  // Profundidade textual real (abre-grupo / barra-abs / sinal-unário): cada um desses sítios é
  // recursão genuína na pilha; os estágios fixos do pipeline (expr→termo→…) não são contados.
  struct Grupo {
    Parser& self;
    explicit Grupo(Parser& p) : self(p) {
      ++p.recursao_;
      if (p.recursao_ > p.orcamento_recursao_)
        p.registrar(FailureKind::ResourceLimit, kR_profundidade,
                    p.grupo_aberto_ != 0 ? p.grupo_aberto_ : 1);
    }
    ~Grupo() { --self.recursao_; }
    bool ok() const { return !self.erro_; }
  };

  void pular_espacos() {
    while (pos_ < tam() && eh_espaco(texto_[pos_])) ++pos_;
  }

  bool fim() const { return pos_ >= tam(); }
  char atual() const { return texto_[pos_]; }

  // Fronteira de bytes defensivas (Q6): EOF ⇒ truncada(size+1); ≥0x80 ⇒ recusa nomeada; senão ok.
  bool byte_fronteira() {
    if (fim()) {
      registrar(FailureKind::InvalidArgument, kR_truncada, tam() + 1);
      return false;
    }
    if (static_cast<unsigned char>(atual()) >= 0x80u) {
      registrar(FailureKind::InvalidArgument, kR_unicode, pos_ + 1);
      return false;
    }
    return true;
  }

  bool inesperado() {
    if (!byte_fronteira()) return false;
    registrar(FailureKind::InvalidArgument, kR_inesperado, pos_ + 1);
    return false;
  }

  void inesperado_ou_fim() {
    if (fim()) registrar(FailureKind::InvalidArgument, kR_truncada, tam() + 1);
    else inesperado();
  }

  Expression expr() {
    Expression acc = termo();
    while (!erro_) {
      pular_espacos();
      if (fim() || (atual() != '+' && atual() != '-')) break;
      const bool soma = atual() == '+';
      ++pos_;
      if (!reserve_no()) return Expression();
      const Expression rhs = termo();
      if (erro_) return Expression();
      acc = soma ? make_add({acc, rhs})
                 : make_add({acc, make_mul({number(-1), rhs})});  // espelha operator-(a,b)
    }
    return acc;
  }

  Expression termo() {
    fracao_permitida_ = true;  // novo termo: o PRIMEIRO fator pode ser fração-literal
    Expression acc = unario();
    while (!erro_) {
      pular_espacos();
      if (fim() || (atual() != '*' && atual() != '/')) break;
      const bool vezes = atual() == '*';
      ++pos_;
      if (!reserve_no()) return Expression();
      const bool salvo = fracao_permitida_;
      fracao_permitida_ = false;  // lado direito de operador: barra é operação, não literal
      const Expression rhs = unario();
      fracao_permitida_ = salvo;
      if (erro_) return Expression();
      acc = vezes ? make_mul({acc, rhs})
                  : make_mul({acc, make_pow(rhs, number(-1))});  // espelha operator/
    }
    return acc;
  }

  Expression unario() {
    pular_espacos();  // ws antes do token unário é parte da gramática explícita
    if (!byte_fronteira()) return Expression();
    const char c = atual();
    if (c == '-' || c == '+') {
      // Sinal colado a literal vira racional negativo canônico QUANDO o literal não segue de '^'
      // (linha L1 pinada: -2^2 precisa descer o sinal como unário sobre a potência INTEIRA).
      if (eh_digito_proximo() && !(c == '-' && literal_seguido_de_potencia(pos_ + 1))) {
        ++pos_;
        const Expression literal = numero();
        if (erro_ || c == '+') return literal;
        return rational_negado(literal);
      }
      ++pos_;
      Grupo grupo(*this);           // cadeia de sinais é recursão textual genuína
      if (!grupo.ok()) return Expression();
      const Expression filho = unario();
      if (erro_) return Expression();
      return c == '-' ? negate(filho) : filho;
    }
    return potencia();
  }

  bool eh_digito_proximo() const {
    return pos_ + 1 < tam() && eh_digito(texto_[pos_ + 1]);
  }

  // Varredura SEM CONSUMIR do literal numa posição: responde se '^' o segue (ws intermediário).
  bool literal_seguido_de_potencia(std::size_t inicio) const {
    std::size_t p = inicio;
    while (p < tam() && eh_digito(texto_[p])) ++p;
    if (p + 1 < tam() && texto_[p] == '.' && eh_digito(texto_[p + 1])) {
      ++p;
      while (p < tam() && eh_digito(texto_[p])) ++p;
    } else if (p + 1 < tam() && texto_[p] == '/' && eh_digito(texto_[p + 1])) {
      p += 2;
      while (p < tam() && eh_digito(texto_[p])) ++p;
    }
    while (p < tam() && eh_espaco(texto_[p])) ++p;
    return p < tam() && texto_[p] == '^';
  }

  Expression potencia() {
    const Expression base = atomo();
    if (erro_) return Expression();
    pular_espacos();
    if (fim() || atual() != '^') return base;
    ++pos_;
    if (!reserve_no()) return Expression();
    const bool salvo = fracao_permitida_;
    fracao_permitida_ = false;  // expoente não gruda fração-literal: x^2/3 = (x²)/3
    const Expression expoente = unario();  // L2: expoente é sub-expressão (cadeia à direta)
    fracao_permitida_ = salvo;
    if (erro_) return Expression();
    return make_pow(base, expoente);
  }

  Expression atomo() {
    if (!byte_fronteira()) return Expression();
    const char c = atual();
    if (eh_digito(c)) return numero();
    if (eh_letra(c) || c == '_') return nome();
    if (c == '(') {
      ++pos_;
      if (grupo_aberto_ == 0) grupo_aberto_ = pos_;  // '(' mais externo p/ erros de orçamento
      Grupo grupo(*this);
      if (!grupo.ok()) return Expression();
      const Expression inner = expr();
      if (erro_) return Expression();
      pular_espacos();
      if (!fim() && atual() == ')') {
        ++pos_;
        return inner;
      }
      inesperado_ou_fim();
      return Expression();
    }
    if (c == '|') return modulo();
    inesperado_ou_fim();
    return Expression();
  }

  Expression modulo() {  // |expr| -> nó Abs do catálogo (fronteira declarada da α)
    ++pos_;
    Grupo grupo(*this);
    if (!grupo.ok()) return Expression();
    const Expression inner = expr();
    if (erro_) return Expression();
    pular_espacos();
    if (!fim() && atual() == '|') {
      ++pos_;
      if (!reserve_no()) return Expression();
      return make_fn(FnKind::Abs, {inner});
    }
    inesperado_ou_fim();
    return Expression();
  }

  // ---- léxico numérico: inteiro | decimal-exato (Q1) | fração-literal exata ----------------
  Expression numero() {
    const std::string_view inteiro = escanear_digitos();
    if (inteiro.empty()) return Expression();  // erro já registrado pelo escanner
    if (!fim() && atual() == '.') {
      ++pos_;  // consome o '.' antes de classificar o dano (offset aponta o caractere ofensor)
      if (fim()) {
        registrar(FailureKind::InvalidArgument, kR_truncada, tam() + 1);
        return Expression();
      }
      if (!eh_digito(atual())) {
        registrar(FailureKind::InvalidArgument, kR_decimal, pos_ + 1);
        return Expression();
      }
      const std::string_view frac = escanear_digitos();
      if (frac.empty()) return Expression();
      return construa_decimal(inteiro, frac);
    }
    if (!fim() && atual() == '/' && fracao_permitida_ && pos_ + 1 < tam() &&
        eh_digito(texto_[pos_ + 1]))
      return fracao_literal(inteiro);
    return simples_apos_literal(number(Integer::from_decimal(inteiro)));
  }

  // Fracao-literal SOMENTE no primeiro fator do termo (disciplina de contexto); "1/2" vira
  // Rational exato; "x/2/3" e "x^2/3" permanecem cadeias de operacoes a esquerda.
  Expression fracao_literal(std::string_view inteiro) {
    const std::size_t barra = pos_;
    ++pos_;
    const std::string_view den = escanear_digitos();
    if (den.empty()) {  // "1/x": a barra pertence à OPERAÇÃO, não à fração-literal
      if (erro_) return Expression();
      pos_ = barra;
      return simples_apos_literal(number(Integer::from_decimal(inteiro)));
    }
    return construa_fracao(inteiro, den, barra);
  }

  Expression simples_apos_literal(Expression valor) {
    adjacencia_de_pos_literal();
    return erro_ ? Expression() : valor;
  }

  std::string_view escanear_digitos() {
    const std::size_t ini = pos_;
    std::size_t p = pos_;
    while (p < tam() && eh_digito(texto_[p])) ++p;
    if (p - ini > kMaxLiteralDigits) {
      registrar(FailureKind::ResourceLimit, kR_digitos, ini + 1);
      pos_ = p;
      return {};
    }
    pos_ = p;
    return texto_.substr(ini, p - ini);
  }

  Expression decimal_malformado() {
    if (fim()) registrar(FailureKind::InvalidArgument, kR_truncada, tam() + 1);
    else registrar(FailureKind::InvalidArgument, kR_decimal, pos_ + 1);
    return Expression();
  }

  // Decimal finito ⇒ Rational EXATO por extensão decimal (Q1): dígitos+dÍgitos / 10^dÍgitos.
  Expression construa_decimal(std::string_view inteiro, std::string_view frac) {
    std::string concatenado(inteiro);
    concatenado.append(frac);
    Integer denominador{10};
    denominador = denominador.pow(static_cast<unsigned>(frac.size()));
    if (!reserve_no()) return Expression();
    return simples_apos_literal(rational(Integer::from_decimal(concatenado), denominador));
  }

  Expression construa_fracao(std::string_view numerador, std::string_view denominador,
                             std::size_t barra) {
    const Integer den = Integer::from_decimal(denominador);
    if (den.is_zero()) {  // pré-detecção local: try_parse jamais pode tocar o trap
      registrar(FailureKind::InvalidArgument, kR_denom, barra + 1);
      return Expression();
    }
    if (!reserve_no()) return Expression();
    return simples_apos_literal(rational(Integer::from_decimal(numerador), den));
  }

  // Q2/Q5 no léxico: dígito COLADO a letra/'(' é adência/científica — recusa nomeada c/ sítio.
  void adjacencia_de_pos_literal() {
    if (fim()) return;
    const char c = atual();
    if (c == 'e' || c == 'E') registrar(FailureKind::InvalidArgument, kR_cientifica, pos_ + 1);
    else if (eh_nome_char(c) || c == '(')
      registrar(FailureKind::InvalidArgument, kR_implicita, pos_ + 1);
  }

  Expression rational_negado(const Expression& literal) {
    const Rational r = literal.rational_value();
    if (!reserve_no()) return Expression();
    return rational(-r.numerator(), r.denominator());
  }

  Expression negate(const Expression& valor) {
    if (!reserve_no()) return Expression();
    return make_mul({number(-1), valor});  // espelha operator-(Expression)
  }

  // ---- resolução de nomes: constantes / catálogo-unário / símbolo / Q7 -----------------------
  Expression nome() {
    const std::size_t ini = pos_;
    std::size_t p = pos_;
    while (p < tam() && eh_nome_char(texto_[p])) ++p;
    const std::string_view cruo = texto_.substr(ini, p - ini);
    pos_ = p;
    if (cruo.size() > Identifier::max_length) {
      registrar(FailureKind::InvalidArgument, kR_nome, ini + 1);
      return Expression();
    }
    const FnKind kind = fn_kind_of(cruo);
    if (kind_eh_unario_escalar(kind)) return chamada(kind);
    if (cruo == "pi") return constante(pi());
    if (cruo == "e") return constante(euler());
    if (cruo == "i") return constante(imaginary_unit());
    return simbolo(cruo);
  }

  Expression constante(const Expression& valor) {
    if (!fim() && atual() == '(') {  // pi/e/i NÃO são aplicáveis na α (aplicação-vs-produto é β)
      registrar(FailureKind::InvalidArgument, kR_constante, pos_ + 1);
      return Expression();
    }
    if (!reserve_no()) return Expression();
    return valor;
  }

  Expression simbolo(std::string_view cruo) {
    if (!fim() && atual() == '(') {  // Q7: protege COR-01b contra fabricação-de-chamadas
      registrar(FailureKind::InvalidArgument, kR_desconhecido, pos_ + 1);
      return Expression();
    }
    if (!reserve_no()) return Expression();
    return symbol(cruo);
  }

  Expression chamada(FnKind kind) {
    pular_espacos();  // ws tolerado antes do '(' (coerente com o resto da gramática)
    if (fim() || atual() != '(') {  // nome reservado sem forma de chamada NÃO vira símbolo
      if (fim()) registrar(FailureKind::InvalidArgument, kR_parenteses, tam() + 1);
      else registrar(FailureKind::InvalidArgument, kR_parenteses, pos_ + 1);
      return Expression();
    }
    ++pos_;
    if (!reserve_no()) return Expression();
    const Expression arg = expr();
    if (erro_) return Expression();
    pular_espacos();
    if (!fim() && atual() == ',') {
      registrar(FailureKind::InvalidArgument, kR_multiarg, pos_ + 1);
      return Expression();
    }
    if (!fim() && atual() == ')') {
      ++pos_;
      if (!reserve_no()) return Expression();
      return make_fn(kind, {arg});
    }
    inesperado_ou_fim();
    return Expression();
  }

  // Resíduo após a expressão completa: adências são a fronteira Q2 nomeada; o demais é caractere
  // inesperado — ambos medem a posição do primeiro byte não consumido (primeiro erro vence).
  void residue() {
    const char c = atual();
    if (static_cast<unsigned char>(c) >= 0x80u)
      registrar(FailureKind::InvalidArgument, kR_unicode, pos_ + 1);  // Q6 vale também p/ resíduo
    else if (eh_nome_char(c) || c == '(')
      registrar(FailureKind::InvalidArgument, kR_implicita, pos_ + 1);
    else registrar(FailureKind::InvalidArgument, kR_inesperado, pos_ + 1);
  }
};

}  // namespace

ParseOutcome try_parse(std::string_view text) {
  Parser parser(text);
  const Expression valor = parser.executar();
  ParseOutcome outcome;
  if (parser.erro()) {
    outcome.failure = parser.kind();
    outcome.reason = parser.motivo();
    outcome.offset = parser.offset();
    return outcome;
  }
  outcome.expression = valor;
  outcome.failure = FailureKind::None;
  return outcome;
}

Expression parse(std::string_view text) {
  const ParseOutcome outcome = try_parse(text);
  if (outcome.failure == FailureKind::None) return outcome.expression;
  const std::string message =
      std::string(outcome.reason ? outcome.reason : "parser: recusa") + " [offset=" +
      std::to_string(outcome.offset) + "]";
  if (outcome.failure == FailureKind::ResourceLimit) reject_overflow(message.c_str());
  reject(message);
}

}  // namespace symmath