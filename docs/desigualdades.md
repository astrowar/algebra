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
cobertura total); (ii) probes medidos antes/depois (evidence/desig_probe*.cpp): pré-extensão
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

### [DESIG-REPL] Pretty legível + auto-redução afim no REPL (feedback do dono, RED-first)

O dono reportou o dump cru `>(add(mul(2,k),1),0)` em vez da forma legível — mesma classe do
BUG-2 (comparador novo fora do render_pretty). Correções pinadas:
- **render_pretty** reconhece os QUATRO cabeçalhos relacionais ('>' '>=' '<' '<=') como PK_REL
  infix com ESPAÇOS ao redor (`2 * k + 1 > 0`); '=='/'=' mantêm o histórico SEM espaços (goldens
  byte-a-byte intactos). Estritas e não-estritas VISUALMENTE DISTINTAS na borda (spec §1).
  Relação aninhada dentro de relação → verbatim honesto (não reparseia: gramática tem um operador
  por linha). Round-trip property ampliado: format→pretty→parse devolve a MESMA árvore relacional
  (comparação estrutural — equivalent() não canoniza nós relacionais); expoente NEG literal do
  parser interpretado pelo SIGNIFICADO (licença DEC-ROUNDTRIP já registrada para números).
- **op_eval auto-reduce**: desigualdade atômica com UMA variável livre publica a forma ISOLADA via
  normalize_linear (dono único internal::linear_form). Casos medidos pós-implementação:
  `2*k+1 > 0` → `k > -1/2` (+ condicoes: `normalize_linear; condicao: greater(2,0)`) — MESMO valor
  do GT Wolfram; `-2*k+1 > 0` → `k < 1/2` (inversão com less(-2,0) publicada); `k*a+1 > 0` sem
  hipótese PERMANECE (recusa nomeada multiplicador_sign_unknown — nunca inversão silenciosa);
  `sin(k) > 0` e `x^2 + 1 >= 0` permanecem (fora do mundo afim, ausência honesta).
- Corpus 102–105 REGRAVADOS (corpus_runner --record após análise IA de cada diff):
  102 agora espelha o GT byte-a-byte no valor reduzido; justificativas atualizadas no INDEX.md.
  Guardas c31/test_parser já pinavam a gramática infix desde a fase 1 (continvam verdes).

### [DESIG-PROVA] Descarga de condições prováveis + fronteira legível (feedback do dono)

O dono apontou que `condicoes: normalize_linear; condicao: greater(2, 0)` vazava (1) o nome interno
como texto cru e (2) condição TRIVIALLY verdadeira como obrigação pendente. Correção nas três
regras pedidas:
- **(a) descarga interna**: sinal decidido pela ordem canônica em Q NÃO é obrigação — vira parte da
  PROVA com traço registrado (TRACE_STEP "inequalities/normalize_linear" na lib, discharge
  documentado). O canal `condicoes` fica VAZIO por construção nesta rota: toda aceitação establish
  o sinal por prova ou hipótese nomeada (caso contrário é recusa `multiplier_sign_unknown`).
- **(b) borda legível**: a justificativa sai no QUALIFIER como literal canônico legível
  `<regra:normalize_linear(<base>)>` com bases `divisor_positivo` /
  `divisor_negativo_inverteu` / `sinal_estabelecido` / `sinal_via_hipotese` (campo novo
  `RuleOutcome::sign_basis`, append-only). SYM_UI_MAX_QUAL 32→64 aditivo (medida: o literal mais
  longo tem 48 chars) — side effect medido: BUG-3 (qualifier truncado, corpus 45) RESOLVIDO, expect
  regrava­do com justificativa no INDEX.
- **(c) spec §4**: a condição de sinal do divisor É publicada — COMO PARTE da justificativa
  ('divide por 2>0 preserva sentido' ≙ `(divisor_positivo)`), não como pedido ao usuário.
- Pins: suíte lib cobre sign_basis nos quatro caminhos; corpus 102/103 medem a face REPL exata;
  `k*a+1 > 0` sem hipótese PERMANECE na forma original (recusa nomeada); com `assume a > 0`
  REDUZ sob `sinal_via_hipotese` (hipóteses de sessão viajam para op_eval pelo mesmo transporte
  @spec do intg — slot posicional documentado). Ambiguidade real (dois candidatos que reduzem,
  ex. x>y) preserva a forma original — nunca se adivinha qual publicar.
- [ADIADO] cosmético: lado isolado SIMBÓLICO ('k > -1 * 1 * a^(-1)') não passa por reescrita de
  apresentação (simplify da lib não reescreve pow(a,-1) em fração); o VALOR está correto e o
  round-trip parseia — polish de apresentador fica fora deste lote.

## Fase 2 — manipulação com desigualdades (spec §14 passos 5-8 + repertório)

### isolate_variable / normalize_linear (§12 transformations) — âncora Reduce afim do WM

Regra `normalize_linear(constraint, var)`: isola a variável numa desigualdade AFIM em ℚ.
Prova algébrica registrada no código (área de prova da regra):
`D = L − Rr = a·v + b`, com `a,b ∈ ℚ` extraídos por linearização canônica (`canon_rat_*`,
kernel único); então `L R Rr ⇔ a·v+b R 0 ⇔ a·v R −b ⇔ v R'((−b)/a)` — aditividade §3 sem
condição de sinal nos dois primeiros elos; divisão por `a≠0` no terceiro, com **inversão só
quando `a<0` MEDIDO pela ordem canônica Rational** (nunca palpite de sinal). Condição publicada:
`nonzero(a_canonical)`; regra nomeada `"normalize_linear"` via `RuleOutcome::rule` (prova
estrutural registrada — sem prova nada publicado).

Âncoras pinadas (todas com GT Wolfram MEDIDO no oráculo aquecido):
- `2k+1 > 0` → **`k > -1/2`** EXATO (GT: `Reduce[2k+1>0,k,Reals] → k > -1/2`) + equivalência
  witness-a-witness ao redor da fronteira {-3/2,-1/2,0};
- `-2x < 6` → **`x > -3`** (GT: `Reduce[-2x<6,x,Reals] → x > -3`; spec §13 literal);
- parâmetro simbólico atravassa como constante opaca (espelha `Reduce[...,v]`);
- recusas nomeadas: `non_affine_in_variable` (sin(x)+x>0 — espelha Solve[Sin[k]>0,k]; x²>0),
  `variable_not_present`, `coefficient_vanishes`, `multiplier_sign_unknown`. Coeficiente com sinal
  DESCONHECIDO (`k*a+1>0` sem hipótese sobre a): RECUSA nomeada — jamais inversão silenciosa;
  sob hipóteses positive(a)/less(a,0) REDUZ preservando/invertendo e PUBLICA o sinal que
  legitimou (requisito 4 do dono — pins na suíte).

### Potenciação/recíproco (§6) e monotonia (§7 catálogo mínimo sonoro)

| Regra | Prova registrada | Condições publicadas | Recusas |
|---|---|---|---|
| `power_odd_exponent` | xⁿ ímpar estritamente crescente em ℝ (derivada n·xⁿ⁻¹ ≥0, zero só em 0 isolado) ⇒ bijetora: preserva ATÉ =/≠ | incondicional em ℝ | `exponent_not_odd` |
| `power_even_exponent` | par NÃO é globalmente monótono (-5<2 mas 25>4); só sob 0≤a<b | NonNegative nos extremos (hipóteses); positive(...) quando estrito | `power_even_requires_nonnegative` (NotEqual incluso: a≠b⊬aⁿ≠bⁿ) |
| `reciprocal_transform` | 1/x decrescente EM cada componente (0<a<b ⇒ 1/a>1/b) | positive(a)+positive(b) publicados | `reciprocal_sign_premise_missing` |
| `exp_monotone` | eˣ estritamente crescente E injetora em ℝ (eˣ>0 já no SignAnalysis) | incondicional | — |

Catálogo §7 completo: x³ cobre por power_odd; √x/[0,∞) e ln x/(0,∞) exigem condição não-estrita
(`nonnegative`) — gap do vocabulário Assumptions registrado; [ADIADO] justificado (mesma linha
do gap de combine_multiplicative na fase 1).

### Valor absoluto (§8 AbsoluteValueExpansion)

`absolute_value_expansion` — análise de casos estrutural registrada no código (É a prova):
- `|x| < r ⇔ −r<x ∧ x<r` e `|x| <= r ⇔ ...`: equivalem para TODO r∈ℝ (r≤0 colapsa ambos os
  lados — janela vazia); sistema AND;
- `|x| > r ⇔ x<−r ∨ x>r` e `>=`: idem ∀r (união cobre ℝ); sistema OR;
- `|x| = r` / `!=`: EXIGEM `NonNegative(r)` estabelecido — r<0 quebra a equivalência (medido:
  |x|=−2 falso vs disjunção Verdadeira em x=2) ⇒ `sign_premise_missing`.
GT medido: `Reduce[Abs[x]<3,x,Reals] → -3<x<3` — sistema AND espelha exatamente; pin
witness-a-witness nas fronteiras {-4,-3,0,3,4} via verify_relation da fase 1.

### GT de referência coletados (oráculo aquecido)

- `Reduce[Sin[k]>0,k,Reals]` → `Element[C[1],Integers] && 2π·C[1] < k < π+2π·C[1]` — união
  paramétrica periódica: fora do alcance deste módulo (transcendental); Fase 3 publica a
  RECUSA espelhando `Solve` (medido: Solve::nsmet), nunca um palpite de intervalo.
- Demais GTs: ver fase 1 (Reduce afim/notas) eINDEX.md do corpus.

### RED-first da fase 2

Pins escritos ANTES das implementações (normalize_linear/power_*/reciprocal/abs inexistiam —
o TU não linkava até o header+implementação entrarem); probes evidence/desig_probe6.cpp mediram as
três falhas reais do primeiro implementation pass (lado isolado (rhs−b)/a em vez de (−b)/a,
falta de dobra canônica, raio mul(-1,3)) e foram corrigidas uma a uma — suíte final 120/120.

## Fase 3 — solve com desigualdades (spec §14 passos 9-12) + apresentação da trilha

### solve com filtro/conjunção de desigualdades (§14 passo 12)

`solve([eq, ineq...], var)` (e `solve_one`) separam ENTRADA em equações × filtros:
- **Filtros** = nós relacionais ≠ Equal (EvLess/EvLessEq/EvGreater/EvGreaterEq/EvNotEqual);
  junk continua InvalidArgument (contrato histórico intacto).
- O caminho escalar resolve as equações e aplica cada filtro solução-a-solução via
  `verify_relation` (machinery da fase 1): Verdadeiro mantém; Falso DESCARTA com prova;
  Indecidível impede fechar (recusa NotSupported tipada — publicar seria alegar não-provado,
  descartar em bloco seria ausência fingida). Zero sobreviventes ⇒ `closed_set({})` —
  `proven_empty()==true` é PROVA de insatisfabilidade (fato, não silêncio). Traço TRACE_STEP
  registra cada decisão.
- **Desigualdade PURA** (sem equação) espelha a recusa MEDIDA do WM: Solve[Sin[k]>0,k] →
  Solve::nsmet REFUSED; Solve[2k+1>0,k] também devolve {{}} com aviso full-dim (intervalos são
  papel do Reduce/isolate — a face de avaliação já publica 'k>-1/2' via normalize_linear).
- Sistemas multi-desconhecido com filtro: [ADIADO] documentado (spec §14 passo 12 parcial —
  anti-bloqueio do dono vale; o canal escalar cobre a âncora pedida).
- **Âncora WM pinada**: Solve[x²−2==0 && x>0, x] → {{x→√2}} — `solve([x^2-2==0, x>0], x)` fecha
  SOMENTE √2 COM PROVA (filtro exato na instância −√2/√2 decide os dois lados); espelho simétrico
  com x<−1/2 mantém somente −√2; vazio provado medido (|x|>2 sobre x²−1==0 ⇒ proven_empty).
  Corpus REPL 107/108 com GT medidos no oráculo aquecido.
- Coordenação quantico-1d FECHADA: as condições paramétricas algébricas permanecem nonzero(...);
  positive(...) aparece só onde o SINAL é semântico para regra (confirmado por agent_send).

### Apresentação da trilha (arbitrações do dono, RED-first por feedback)

Evolução medida em três passes (corpus 102/103/109 pinam o estado final):
1. dump cru na borda → forma legível reduzida ('k > -1/2') via render_pretty + op_eval auto-reduce;
2. vazamento de condição trivial como obrigação (`greater(2,0) ???`) → descarga interna: sinal
   decidido em Q vira PARTE DA PROVA (TRACE_STEP na lib), fronteira nunca publica AST crua;
3. arbitration final: **padrão = saída limpa** (só obrigações genuínas de outras portas aparecem);
   verbo de sessão `verbose on|off|status` expõe a trilha completa ('regra:normalize_linear;
   divide pelo lider positivo preserva o sentido; condicao discharged'). Semântica idêntica nos
   dois modos — verbose muda apenas verbosidade. Hipóteses de sessão ('assume a > 0') viajam para
   op_eval pelo transporte posicional do intg: 'k*a+1 > 0' reduz sob positive(a) com base
   'sinal_via_hipotese'; sem hipótese PERMANECE (recusa multiplier_sign_unknown — requisito 4).

### Limites adiados consolidados (missões posteriores candidatas)

- Sistemas AND/OR com múltiplas desconhecidas + filtros (passo 12 parcial — recusa honesta hoje);
- Determinação de tautologias polinomiais ('x²+1>=0' → True) e uniões paramétricas periódicas
  (referência GT: Reduce[Sin[k]>0,k,Reals] → Element[C[1],Integers] && 2πC[1]<k<π+2πC[1]);
- Predicate `nonnegative(...)` em Assumptions (gaps de power_even/combine_multiplicative/√x/ln x);
- Representação de lado isolado simbólico ('-1 * 1 * a^(-1)' → '-1/a') — cosmético de apresentador;
- Repertório clássico §9 (triangular/AM-GM/etc.): exige motor geral de provas de desigualdades —
  fora do alcance medido desta missão ([ADIADO] justificado pela regra anti-bloqueio do dono).