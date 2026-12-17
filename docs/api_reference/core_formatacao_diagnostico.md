# core — formatação, cabeçalhos, custo, invariantes, falhas e equivalência

Fontes: `core/format.hpp`, `core/head.hpp`, `core/complexity.hpp`, `core/node_invariants.hpp`,
`core/failure.hpp`, `core/failure_matrix.hpp`, `core/equivalence.hpp`.

## Formatador (`core/format.hpp`) — única fronteira que produz texto

Nada da semântica depende disto (comparações são estruturais/enum). Formato atual: dump prefixado
estável. Removido no perfil `SYMMATH_NO_IO` (use `format_into`).

| Função | O que devolve | Particularidades |
|---|---|---|
| `format(Expression)` | dump estável (`add(x,mul(2,y))`, `pow(x,3)`, `sin(x)`) | expressão nula imprime exatamente `"<null>"` — ausência visível, nunca string vazia ambígua; `format(rational(-1,2))=="-1/2"` |
| `format(Assumption)` / `format(Assumptions)` | hipótese/hípgese conjunta como texto diagnosticável | coleção vazia = ausência explícita |
| `format_into(e, buf, cap)` → bytes necessários | escrita SEM alocação | capacidade insuficiente ⇒ devolve o tamanho exigido e NÃO escreve truncado; capacidade 0 serve para sondar |
| `join({e1,e2,…}, sep="\n")` | dumps concatenados com separador | borda puramente textual |
| `operator<<` | via formatador | fora de `SYMMATH_NO_IO` |

Também em `engine/patterns.hpp`: `format(MatchResult)` → dump das ligações (saída real: `"{a->sin(x)}"`).

## Cabeçalhos extensíveis (`core/head.hpp`)

`NodeType` classifica a espécie (enum fechado); `Head` responde "sob qual identidade está a
expressão", incluindo definições do usuário — é a visão que o Rule Engine consulta.

- Fábricas: `Head::structural(NodeType)`, `Head::symbolic(Identifier)`, `Head::functional(const Expression&)` (por referência const — assinatura atualizada em 210610a; semântica/retorno inalterados).
- Acessores defensivos: `kind()` (`HeadKind::{Structural,Symbolic,Functional}`), `structural_type()`
  (`NodeType::Rational` quando não for estrutural), `symbolic_name()` (`Identifier()` vazio quando não
  simbolico), `functional_term()` (`Expression()` quando não funcional); `operator==` completo.
- `head(e)`: cabeçalho de QUALQUER expressão. Saída real (tour): `x*x` → `structural`; `sin(x)` →
  `functional`. `expression_head(e)` continua sendo o enumerador fechado do núcleo.
- `head_kind_name(k)` → `"structural"/"symbolic"/"functional"`.

## Complexidade (`core/complexity.hpp`) — critério como VALOR injetável

Menor custo vence; `-1` rejeita uma candidata.

- `node_count_cost()` (tamanho da AST), `leaf_count_cost()` (análogo LeafCount).
- `with_penalty(base, penalty)`: penalidade aditiva sobre outro critério — exemplo real do tour:
  Pow custa +8 explicitamente (`node_count_cost` + penalidade por tipo), não heurística escondida.
- `evaluate_cost(cost, e)` → long long.
- `estimate_footprint(e)` → bytes estimados da representação ATUAL (sizeof(Node)+controle+buffers+
  identificadores+magnitudes); muda junto com a representação — é isso que se quer medir.

## Invariantes de construção (`core/node_invariants.hpp`)

- `node_invariants_hold(e)`: true ⇔ aridades/identidades da espécie respeitadas.
  `make_add({})`/`make_mul({})` são VIOLAÇÃO reportável aqui (lado estrutural), embora poly_canon
  trate soma/produto vazios como identidades de anel (DEC-52 — convívio declarado por design).
- `invariant_violation(e)` → nome do problema ou `nullptr` quando válido (diagnóstico). Saída real:
  nó `(x+1)^3` → hold=1, violação `''`.

## Falhas (`core/failure.hpp`) — três categorias distintas

Ausência matemática → `Expression()` nula; entrada inválida → exceção na construção (trap);
limite computacional → resultado estruturado com motivo.

- `FailureKind {None, NotSupported, InvalidArgument, ResourceLimit}` + `failure_kind_name`
  (saída real: `"none not-supported invalid-argument resource-limit"`) + `is_failure(None)=false`.
- **Canal único `*_report`** (norma A1/MIGRATION): struct `FrontierReport{expression, failure, reason}`
  onde `reason` é literal ASCII canônico (matriz normativa) ou nullptr. REGRA DE PRECEDÊNCIA D14:
  sob recusa, apenas `failure`+`reason` significam — `.expression` ECOA a entrada recebida e jamais
  é resultado matemático; em sucesso (None) é byte-idêntico à face pura. Identidade legítima classe-L
  ("procurei e nada mudou") permanece None — não é erro.
- Família `try_*` PERMANECE distinta: validação sem-trap (optional/bool + FrontierReport opcional),
  acessório defensivo, não canal de fronteira.

## Matriz normativa de motivos (`core/failure_matrix.hpp`) — [B1], somente-leitura

UM lugar que tabula QUAIS literais `reason` existem, em qual FailureKind e em qual família
(`FailureFamily::{Numeric,Algebra,Solver,Calculus,Linalg,Engine}`). **75 linhas** fiéis ao código
(familias com canal tipado — solver/calculus — têm linhas `reason==nullptr` justamente para impedir
inventar literals ali). Custo zero enquanto ninguém referencia a tabela.

| Função | O que faz |
|---|---|
| `failure_family_name(f)` | nome da família; `"?"` para fora de faixa (nunca nulo) |
| `failure_matrix_lookup(literal)` → entry ou nullptr | confere se um reason observado runtime está normatizado |
| `failure_matrix_as_text()` | tabela inteira como texto humano (linkada só sob demanda) |
| `for_each_failure_matrix_entry(cb)` / `failure_matrix_entry_count()` | iteração/contagem header-only (count real medido: 75) |

Normas: token `[a-z0-9_]` snake_case; append-only (renomear literal publicado é mudança de contrato).

## Equivalência (`core/equivalence.hpp`) — igualdade MATEMÁTICA ≠ estrutural

Tipos aceitos: Rational/Integer (prova em aritmética exata) e constantes pi/e/i onde há lei canônica.
**Numeric (double) é RECUSADO por design**: payload opaco não tem prova simbólica (~√2·~√2≠2 sem
prova) — recusa é disciplina, nunca falso-positivo (pin: numeric_injection).

| Função | Semântica | Saída |
|---|---|---|
| `equivalent(l, r)` | provável-true quando a diferença canonicaliza a zero ou identidade transcendental cobre as duas formas | bool; false = "NÃO PROVEI" (ausência de prova nunca vira palpite). Saída real: `(x+1)^2 ~ expand` = 1(true); `sqrt(x^2)=x` sem hipótese = false |
| `equivalent(l, r, assumptions)` | habilita regras condicionadas seguras | saída real: `sqrt(x²)=x` com `positive(x)+real(x)` = true |
| `equivalent(l, r, EquivalenceQuery{assumptions,max_nodes=4096})` | orçamento local; fora do orçamento devolve false ("não provei") | o canal booleano NÃO carrega motivo; para equivalência com domínio publicado use `rational_equivalent` (algebra/rational.hpp) |
| `compare_values(l, r)` → `OrderResult{Less,Equal,Greater,NotComparable}` | ordenação MATEMÁTICA honesta | complexos/genéricos sem prova de positividade → `NotComparable` (saída real: `compare_values(1/3,2/3)=less`; x vs y = not-comparable) |
| `order_result_name(r)` | diagnóstico | `"less"/"not-comparable"`… |
| `structural_order(l, r)` → -1/0/+1 | ordem ESTRUTURAL TOTAL (desempate determinístico; NÃO é ordem matemática) | sempre definida; regras de payload explícitas: Rational exato; NaN ordena depois de finitos; Symbol/Const por texto+origem; Fn por enum+identity; tipos pela ordem de declaração; expressão nula ordena ANTES de tudo |
| `structural_less(l, r)` | atalho `left < right` | — |

## Notas do auditor

1. `structural_order` é estável dentro de um build mas NÃO é ABI — a ordem de declaração de NodeType
   pode mudar entre versões; não prometer persistência numérica externa.
2. `equivalent(...)` com query estourando orçamento e "formas realmente diferentes" produzem o MESMO
   `false`: distinção exige `rational_equivalent` (opcional + GuardedExpression) — documentado, mas é
   a principal fonte de mal-entendidos da superfície.
3. O formato atual é dump prefixado, ainda sem notação matemética/precedência — resultados
   "calculados" devem sair na forma MAIS SIMPLIFICADA publicamente (`format(simplify(e))`, regra do
   dono em tests/CONVENTIONS.md), exceto seções que declaram imprimir estrutura crua.