# Desigualdades — representação, regras provadas e limites (doc ACUMULATIVO por fase)

Missão ordenada pelo dono em três fases; arbitragem arquitetural integral na spec do dono:
`docs/spec_desigualdades.md` (commit 50f56e7). Este doc registra as DECISÕES da implementação,
as regras publicadas com sua prova e os limites adiados — disciplina da casa: sem prova nada
publicado; recusa nomeada append-only; ausência ≠ palpite.

## Fase 1 — tipos, SignAnalysis, verificação por instanciação, gramática REPL

### Representação escolhida (DECISÃO registrada — pedido da missão: "node Comparison vs predicate")

As DUAS camadas existentes da casa coexistem com papéis distintos, e aspec (§1/§12) amarra a escolha:

1. **Portador EM AST**: os nós relacionais de nível Expression já existentes
   (`FnKind EvEqual/EvNotEqual/EvLess/EvGreater` + `EvAnd/EvOr/EvNot`), com DOIS valores
   APPEND-ONLY no fim do enumerador (`EvGreaterEq`, `EvLessEq`) para '>=' e '<=' — pedidos pela
   gramática da missão e pela tabela de 6 relações da spec §1. Valores 0..BigO permanecem
   bit-a-bit estáveis (disciplina append-only de enums; portão SHC-024 de bijeção nome↔kind
   atualizado à mão — corpus força cobertura total por design). Fábricas irmãs: `cond_geq`,
   `cond_leq` (core/expression.hpp). Roundtrip format/parser nome↔kind vale por construção
   (inversão derivada do MESMO switch que imprime).
2. **Face tipada do módulo** (`include/symmath/inequalities/inequality.hpp`): `enum class Relation`
   {Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual} exatamente na ordem da spec §1, com
   tabelas fechadas (`relation_reverse` inversão de sentido, `relation_negate` complemento,
   `relation_is_strict`). Sobre ela operam as regras matemáticas — nunca sobre reescrita cega AST.
3. **Predicados de HIPÓTESE** (`positive/nonzero/greater/less/equal` de core/assumptions.hpp)
   permanecem o canal de CONDIÇÕES: toda transformação publica validade via `Assumptions`
   (§objetivo final da spec). A preferência da missão ("reaproveitar predicados quando for
   semântica de hipótese; forma-expressão própria só onde necessário") fica satisfeita assim:
   desigualdade-USUÁRIO é forma-expressão (nó); condição-de-validade é predicado (hipótese).

**Desvio documentado da spec §12**: structs usam `Expression` (handle de valor com nulidade
tipada) no lugar de `NodePtr` (ponteiro cru de nó). Estruturalmente idêntico ao pedido.

### SignAnalysis (§13 — DECISÃO FUNDAMENTAL)

`Sign { Negative, NonPositive, Zero, NonNegative, Positive, NonZero, Unknown }` — categorias
distintas; **Unknown = "o sistema NÃO determinou"**, nunca "é indeterminado". Regras de
`sign_of(expr, hypotheses)` em `src/inequalities/analysis.cpp`:

- racionais decidem EXATAMENTE (portão Q, ordem canônica);
- hipóteses alimentam: positive(x)→Positive, nonzero(x)→NonZero, greater(x,0)→Positive,
  less(x,0)→Negative, equal(x,0)→Zero;
- combinações SONORAS conservadoras: soma de família-uniforme (≥1 positivo ⇒ Positive; todos
  ≥0 ⇒ NonNegative…), produto por paridade de negativos; mistura de sentidos sem dominância ⇒
  Unknown (nunca chute); x² → NonNegative, pow(x,½) → NonNegative (raiz principal), exp(x) →
  Positive (eˣ>0 em ℝ), |x| → NonNegative;
- **DOMÍNIO ℝ**: nós Complex devolvem Unknown — totalidade (§2) falha em ℂ e a rota Complex
  NÃO herda estas regras (pedido explícito da spec §2).
- π/e como CONSTANTES simbólicas não têm prova de positividade nesta face → Unknown honesto.

### Verificação por INSTANCIÁÇÃO (`verify_relation`/`verify_constraint`)

`verify_relation(rel, bindings) -> RelationWitness{verdict, exact, lhs, rhs, reason}` — tri-estado
com rótulo honesto da base da decisão:

1. **CAMADA EXATA (exact=true)**: substituição simultânea + dobra `simplify`; evaluator exato
   local (Add/Mul/Pow-inteiro sobre ℚ via `canon_rat_*` do kernel único; sen/cos/tan em
   múltiplos racionais de π via a DONA ÚNICA `internal::notable_angles::pi_special_at`, incluindo
   o lattice sextos-racionais [SHC-132]: sen(π/6)=1/2 EXATO — sem double no caminho); ordenação
   por `compare_values` sobre os VALORES avaliados (ordem canônica Rational). Reflexividade/
   identidade estrutural pós-dobra decide sem avaliação (§2 pin: x>=x verdadeiro, x>x falso).
2. **CAMADA DOUBLE ROTULADA (exact=false)**: avaliador aproximado fechado (π por Machin, e por
   série factorial — a MESMA matemática de examples/transcendent_digits.cpp, em double porque
   esta camada é rotulada); folga derivada da config única de precisão da máquina
   (`machine_default_tolerance()`). O witness carrega os doubles usados (auditoria da base).
   Promoção silenciosa entre mundos permanece proibida (lei D29).
3. **AUSÊNCIA nomeada**: `ordering_not_decidable` / `comparison_within_machine_tolerance` /
   `relation_expected` / `binding_incomplete` — literais canônicos normatizados na matriz
   (FailureFamily::Inequalities append-only no fim do enum; kFamilyNames espelhada).

Âncoras medidas no Mathematica 12.3 pelo dono, pinadas na suíte (89 verificações verdes):
`Reduce[2k+1>0]` frontal -1/2 decidida EXATA nos dois lados; `Sin[k]>0/.k→π/6 → True EXATO`;
`sin(π/6)>1/2 → False EXATO` (caso testável pedido); fronteira `>=` verdadeira exata.

### Regras de transformação (§3/§4/§5/§11) — published equivalence + condições suficientes

Cada `RuleOutcome` publica: forma equivalente + `conditions` (Assumptions) + nome canônico da
regra (prova estrutural registrada) ou recusa NOMEADA (failure+reason da matriz normativa):

| Regra | Condição publicada | Recusas nomeadas |
|---|---|---|
| `transitive_chain` (§2) | incondicional em ℝ | `middle_term_mismatch`, `chain_direction_conflict` |
| `add_both_sides` (§3) | nenhuma (prova aditiva: sinal de c IRRELEVANTE) | `addend_absent` |
| `multiply_both_sides` (§4) | positive(m) ou less(m,0) PUBLICADO | `multiplier_sign_unknown`, `zero_multiplier_collapse` |
| `divide_both_sides` (§4) | positive(d) ou less(d,0) PUBLICADO | `divisor_sign_unknown`, `zero_divisor`, `divisor_absent` |
| `combine_additive` (§5) | incondicional (orientações coerentes) | `orientation_mismatch` |
| `combine_multiplicative` (§5) | positive dos menores elos quando estritos | `sign_premise_missing`, `orientation_mismatch` |

**Inversão de sentido só nasce com sinal ESTABELECIDO** (SignAnalysis + hipóteses): multiplicar/
dividir por negativo INVERTE e publica a condição que legitimou; sinal Unknown ou fraco
(≥0/≤0 admitem zero, que colapsa a estrita) ⇒ RECUSA nomeada, jamais silêncio (spec §4).

Equivalência das regras é provada OPERACIONALMENTE nos pins: witness-a-witness, a instânciação
da fase 1 decide forma-original e forma-transformada com o MESMO veredicto em candidatos ao
redor da fronteira (2x<6 vs (2x)·2⁻¹<(6)·2⁻¹ em {-7,0,2,3,5,-4}).

### RED-first (documentação da disciplina para API inteiramente nova)

Para módulo net-new o vermelho foi demonstrado em duas frentes: (i) pins de COMPORTAMENTO
existentes que a extensão quebra por design — o portão SHC-024 (bijeção/corpus) FALHOU contra
a extensão do catálogo e foi atualizado com justificativa (corpus anti-mascaragem forcando
cobertura total); (ii) probes medidos antes/depois (tmp/desig_probe*.cpp): pré-extensão
`fn_kind_of(">=")==None`, `solve_one({2k+1>0}) → InvalidArgument`, `sin(π/6)` sem dobra — todos
capturados e invertidos pelos pins verdes da suíte `inequalities`.

### Limites adiados (fase 1) — [ADIADO] justificado

- Predicate `nonnegative(...)` NÃO existe em Assumptions hoje; `combine_multiplicative` publica
  só a parte estrita (positive) das condições. Candidato append-only futuro — registrado, não
  inventado fora da norma.
- Fold de sextos-RADICAIS (cos π/6=√3/2 etc.) permanece AUSÊNCIA nomeada da tabela canônica
  ([SHC-132] presserva a pré-negativa DEC-65/DEC-63 NÃO-arbitrada) — a verificação cai para a
  camada double rotulada nesses casos, honestamente.

### Gramática REPL ([DESIG-FASE1] — arbitragem do dono registrada em ui/docs/grammar.md)
- Nível `cmp` da gramática infix passou a reconhecer os QUATRO operadores '<' '>' '<=' '>='
  (um operador por linha; encadeamento `a<b<c` continua recusado — trailing). Tokens/nós novos
  APPEND-ONLY (`TK_LT/GT/LE/GE`, `SYM_N_LT/GT/LE/GE` após `SYM_N_EQ`; valores históricos
  estáveis). O tradutor mapeia cada nó para a fábrica cond_* da lib — AST única de verdade,
  roundtrip format→parser pelos seis relacionais.
- Guard anti-regressão ATUALIZADO com justificativa escrita (não envelhecido): o pin c31
  `relacionais_ilogiveis_por_texto` media a recusa pré-spec ("unexpected character"); a spec
  50f56e7 PUBLICOU o binding, então o pin agora mede o comportamento NOVO ('!=' segue fora —
  token '!' inexistente; dump '<(x,1)' continua ilegível, agora recusado pelo PARSER).
- Corpus REPL 102–105 (gt_afim/ge_fronteira/sin_repr/ge_polynomial) com GT Wolfram MEDIDO —
  oráculo DESPERTOU desta corrida (ao contrário da corrida anterior muda): Reduce[2k+1>0,k,
  Reals]→k>-1/2; Solve[x²-2==0&&x>0,x]→{{x→√2}}; Sin[k]>0/.k→π/6→True; Solve[Sin[k]>0,k]→
  Solve::nsmet REFUSED; Reduce[x²+1>=0]→True. Justificativas caso-a-caso no INDEX.md.
- Render: linear imprime os operadores; 2D herda via m_text (medição pela rota linear);
  pretty cai no fallback honesto para cabeçalhos que não reconhece (sem perda de informação).

## Fase 2 — manipulação (a preencher)

## Fase 3 — solve com desigualdades (a preencher)