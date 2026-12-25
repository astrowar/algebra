> **Status (revisão 2026-12-25, HEAD `32b52bad`):** contrato vivo; as migrações `*_report` expandiram-se além dos 9 símbolos de §5.2 (hoje ~25 faces `*_report` em `include/symmath/`). As tabelas §2 seguem como inventário de referência; confira a assinatura atual no header antes de citar `file:line`.

# Contrato DES-12 — Identidade vs ausência na fronteira das APIs algébricas

> **STATUS DES12-FRONTIER (doc vivo):** a decisão D5 foi SUPERADA PARCIALMENTE pelo usuário
> (`docs/decisiones.md` §PACOTE PÓS-QUESTIONÁRIO): a frente agora executa a peça (B) — sinalização
> ESTRUTURADA de erro via `FrontierReport` + funções adjacentes `<api>_report`. As APIs JÁ MIGRADAS
> estão marcadas **[MIGRADA DES12-F]** nas tabelas abaixo; o mecanismo, os sítios nomeados e o plano
> de migração dos consumers vivem em §5. O contrato R/A/L antigo permanece VÁLIDO e pinado enquanto
> as APIs puras viverem (compatibilidade aditiva absoluta).
>
> Lote **DES-12-CONTRATO** · decisão fundadora: pacote D5 = híbrido **(D)+(C)**
> (`docs/decisiones.md` §PACOTE PÓS-QUESTIONÁRIO, linha "D5 DES-12"; fila: `docs/TODO.md`
> linha DES-12/T05 e item "D5 contrato escrito" em Itens-com-condições). Este documento é a
> peça (D): o contrato ESCRITO que lista API-por-API quais superfícies usam a IDENTIDADE DA
> ENTRADA como sinal de recusa — sem esta lista, um contrato genérico não teria valor
> (exigência literal do usuário: "o contrato escrito PRECISA listar QUAIS APIs usam identidade
> como recusa"). A peça (C) — campo trailing opcional nos options structs — foi avaliada e sua
> análise está na seção "Fronteiras"; a peça (B) — FrontierReport dedicado — fica ADIADA por
> decisão registrada para F9/DES-01.
>
> Convenção de leitura dos pins: cada API cita seu teste dourado que FIXA o comportamento hoje
> pinado (arquivo:cena). Pins NÃO seafrouxam neste lote; os comentários `[DES-12]` adicionados
> apontam para cá.

---

## 1. As três classes do contrato

Toda superfície de topo que devolve `Expression` puro termina em exatamente UM destes estados:

| Classe | Sinal observável | Significado | Onde é legítima |
| --- | --- | --- | --- |
| **R — Recusa-by-identidade** | saída == entrada (estruturalmente igual) | "não transformei; NÃO publiquei parcial nem palpite" | APIs de MANIPULAÇÃO cujo alvo pode legitimately não existir/decompor (apart/together/cancel/factor/collect-fora-do-domínio/trig fora-de-alcance/power_expand sem hipótese) |
| **A — Ausência explícita** | saída nula (`Expression()`, `is_null()`) | "não há resultado": domínio violado, variável fora do domínio, orçamento/profundidade cortou | numeração/extração (`numerator`/`denominator`/`coefficient`), variável NÃO-atômica em collect, truncamento em simplify/complex_expand, overflow/divisão-zero em evaluate_numeric |
| **L — Identidade-legítima** | saída == entrada porque a resposta É a entrada | "avaliei/procurei e nada mudou" | expand sem nada distributivo, simplify sem candidata melhor, evaluate_numeric de símbolo livre, refine sem hipótese útil |

**Regra-mestre da casa:** ausência ≠ neutro mágico; identidade disfarçada de recusa é tolerada
APENAS na classe R e apenas onde não existe canal melhor (FailureKind/Guarded) disponível na
superfície — ver §4 (fronteiras). A distinção R-vs-L é exatamente o ponto cego registrado na
fila DES-12 ("INDistinguível do caso em que identidade É a resposta correta"): o consumidor que
recebe `expr` de volta não consegue saber, pela API pura, se houve recusa ou sucesso vacío.
Este contrato congela QUAL API é R e QUAL é L hoje; qualquer flip requer mudança de semantics +
regen + OK do lead (nada disso foi feito aqui).

Carriers alternativos JÁ disponíveis (quando a API os expõe — usar em preferencia à API pura):

- `GuardedExpression{expression, conditions}` (`algebra/rational.hpp:30`) + overloads consumidores
  de `substitute`/`simplify` (COR-05 / DEC-05 fase 1, `structural.hpp:55-60`, `simplify.hpp:74`);
- `rational_equivalent` → `std::optional<GuardedExpression>` com domínio publicado (DEC-01=B, `d5ffeea`);
- corte por orçamento em simplify/best_candidate ⇒ **ausência** via `CandidateSearch.truncated`
  interno (`src/algebra/simplify.cpp:181-193, 263-266`, COR-02) — separa "corte" de "nada melhor";
- truncamento em complex_expand ⇒ ausência (`src/algebra/complex.cpp:296-307`, COR-02).

---

## 2. Inventário API-a-API (nomes e assinaturas lidos do código em HEAD do lote)

### 2.1 Família racional — `include/symmath/algebra/rational.hpp` (classe R, PINADA)

| API | Assinatura real | Quando devolve identidade | Carrier alternativo existente |
| --- | --- | --- | --- |
| `together` **[MIGRADA DES12-F]** | `Expression together(const Expression&)` | fora do domínio racionalizável (`rational_form` falha) OU rebuild falha — `src/algebra/rational.cpp:286-291`, comentário "identidade honesta" | nenhum na API pura; **canal adjunto `together_report` → FrontierReport (§5)** com reason `not_rationalizable`/`rebuild_failed` |
| `apart` (1 e 2 args) **[MIGRADA DES12-F]** | `Expression apart(const Expression&[, const Expression& variable])` | SEIS pontos internos, todos → identidade: sem forma racional; sem símbolo único (na forma automática); numerador não-univariado; base não-case; forma/polos distintos falham; grau fora de `(0, kMaxPoleCount]`; divisão/parciais falham — `rational.cpp:261-283`. GAP ANTIGO RESOLVIDO E PINADO (lote DES12-F, probe+golden): `apart((x²+1)/(x²+x))` agora DECOMPÕE via fatoração sobre Q (`35eaba5`) — saiu da fronteira de recusa; NOTA DEC-12 (lote da correção S1/ALG-001): a decomposição é agora COMPLETA `Q(x)+Σ Kᵢ/(x−rᵢ)` — o quociente polinomial NÃO é mais descartado (`apart((x²+1)/(x²+x)) = 1 + 1/x − 2/(x+1)`; golden :1092 repinado no MESMO lote, known_defect ALGN-R01/R02 removido do corpus net); canais `apart_report` nomeiam cada sítio remanescente (`no_unique_symbol`, `numerator_not_univariate`, `pole_shape_unsupported`, `variable_absent_from_denominator`, … §5) | nenhum na API pura; parciais internas ganharam INT-02 (múltiplas quadráticas) SEM mudar esta superfície |
| `cancel` **[MIGRADA DES12-F]** | `Expression cancel(const Expression&)` | fora do domínio OU redução falha — `rational.cpp:303-311` | **SIM**: `cancel_with_domain` → `GuardedExpression` (condição Nonzero publicada; goldens `api_shape_test.cpp:798`, `algebra_simplify_rational_test.cpp:377-384`); `domain_restrictions(expr)`; **canal adjunto `cancel_report` (§5)** com reason `not_rationalizable`/`reduce_failed`/`rebuild_failed` |

Pins que fixam R nesta família: `algebra_simplify_rational_test.cpp` (~L360 denominador quadrático
irredutível estrutural; ~L365 factorização multivariada → identidade honesta — ambos rotulados
`[DES-12]`). NOTA DE ATUALIZAÇÃO: o pin antigo `api_shape_test.cpp:225` "apart recusa irredutível"
foi SUBSTITUÍDO durante este lote por golden de decomposição ([regressão API-apart]:
`apart(1/(x²−1))` fecha em 1/(2(x−1))−1/(2(x+1)) via fatoração sobre Q) — ou seja, um caso R
virou caso resolvido e saiu da fronteira de recusa; os comentários `[DES-12]` nos pins vizinhos
desse arquivo (power_expand/complex_expand/evaluate_numeric) ficam pendentes até a working tree
do arquivo liberar (evitar hunk misturado com WIP alheio — registrado no relatório do lote).

Classe pós-D5: **R declarada formalmente**. Justificativa de permanência: estas APIs têm o canal
`GuardedExpression` para quem precisa de domínio, mas NENHUM carrier de FailureKind na assinatura
pura; introduzir um exigiria símbolos novos (opção B — adiada). O risco residual (consumidor não
distingue "irredutível" de "ainda não sei") é ACCEPTED-BY-CONTRACT até F9/DES-01.

### 2.2 Fatoração — `include/symmath/algebra/factor.hpp` (classe R, PINADA)

| API | Assinatura | Recusa → identidade | Observações |
| --- | --- | --- | --- |
| `factor` (2 overloads) | `Expression factor(const Expression&[, const Assumptions&])` | normalização canônica falha OU polinômio nulo OU átomo-da-variável não reconstruível — `src/algebra/factor.cpp:95-97` | assumptions = canal de hipóteses DISPONÍVEL aqui |
| `factor_terms` | `Expression factor_terms(const Expression&, const Expression& variable)` | idem (`factor_terms_impl`) | |
| `factor_complete` (2 overloads) | sobre extensão algébrica permitida pelas hypotheses | idem padrão | |
| `factor_list` | `std::vector<FactorEntry> factor_list(...)` | contêiner vazio quando sem fatores | ⚠️ F5 (findings): `factor()`≠null enquanto `factor_list()=={}` era contradição de stub — hoje ambos reais; contrato: lista vazia = "nenhum fator", NOCAUSA |
| `factor_terms_list` | `FactorTermsResult{content, primitive_part}` | conteúdo/primitivo ausentes distinguíveis por null | melhor shape da família (papéis nomeados) |

Pin: `api_shape_test.cpp:211-212` (factor_terms_list dourado), bloco check_expand_factor_goldens.
Classe pós-D5: **R declarada**; assumptions já dão ao usuário o canal condicional que as irmãs
racionais não têm.

### 2.3 Polinômios/estrutura — `algebra/polynomial.hpp` + `algebra/structural.hpp` (mixta R/A/L)

| API | Classe | Comportamento hoje (fonte) |
| --- | --- | --- |
| `collect(e, var)` / `collect(e, vector)` **[MIGRADA DES12-F]** | **R fora do domínio polinomial; A para variável inválida** | variável NÃO-atômica ⇒ AUSÊNCIA alinhada com coefficient/exponent [COR-02, `polynomial.cpp:394-398`]; fora do domínio (Numeric presente etc.) ⇒ identidade honesta (`:400-401`, pin `algebra_simplify_rational_test.cpp:~197`); falha de agrupamento/renderização ⇒ ausência (`:387-389`). ALG-04: coeficientes paramétricos Fundem via canon. Canal adjunto `collect_report` (§5) NOMEIA as três frentes (`non_atomic_variable`, `outside_polynomial_domain`, `collect_render_failed`) |
| `coefficient(e, v, n)` | **A** | null sem resultado — pin `api_shape_test.cpp:227` |
| `numerator` / `denominator` | **A/L** | extração REAL desde ALG-01 (`8254bf4`): `1/x`→num 1/den x (pin `api_shape_test.cpp:240`); fora do domínio → null, nunca identidade |
| `polynomial_quotient`/`remainder` (paramétricas, ALG-05) | **A** | ausência explícita (`polynomial.cpp:101, 230, 270` — "nunca zero mágico"); identidade de divisão provada |
| `gcd` | **A** | primitivo; ausência estruturada |
| `substitute` (overloads puros) | **L** | substituição realizada; forma resultante pode coincidir com entrada legitimamente |
| `substitute(GuardedExpression…)` (COR-05) | canal preferido | consume condições como premissas e REPROPAGA restrições (`structural.hpp:45-60`); malformado ⇒ `GuardedExpression{}` explícito |
| `evaluate_numeric(e[, assumptions])` | **L para símbolo/literal; A para violação** | símbolo livre ⇒ identidade TOTAL legítima (`structural.cpp:501-503`, pin api_shape :241); literal puro dobra bottom-up; divisão-zero/domínio/overflow ⇒ null (`:336-377`); assumptions IGNORADAS explicitamente (GAP F4 declarado no próprio header-comment) |
| `part/first/last/part_path/length` | **A** | ausência contratual de limites (core/index.hpp) |

Esta é a família que ILUMINA a regra-mestre: `coefficient` devuelve null onde `collect`devolvería
identidade — COR-02 alinhou exatamente essa assimetria histórica e o contrato a formaliza:
**onde a irmã tem canal de ausência, a API pura também deve ter** (precedente aplicável a futuras
migrations, sem mudança neste lote).

### 2.4 Transcendentais condicionais — `algebra/trigonometric.hpp` + `algebra/complex.hpp` (classe R/D3-fiel)

| API | Assinatura | Recusa → identidade | Canal |
| --- | --- | --- | --- |
| `trig_expand` | `Expression trig_expand(const Expression&)` | fórmulas de adição só por par reconhecível; desvio ⇒ entrada intacta (`trigonometric.cpp:239` "Qualquer desvio devolve a entrada intacta (ausência honesta)") | nenhuma |
| `trig_reduce` | `Expression trig_reduce(const Expression&)` | idem potências pares/ângulo-duplo | nenhuma |
| `power_expand` | `(const Expression&, const Assumptions&)` e `(const Expression&, bool allow_conditional=false)` | SEM hipóteses Adequadas e sem allow_conditional ⇒ identidade (`trigonometric.cpp:586`); pin `api_shape_test.cpp` bloco test_stub_contract ("power_expand sem hipoteses") | **Assumptions SIM** (canal de hipóteses disponível) |
| `refine` | `Expression refine(const Expression&, const Assumptions&)` | sem hypothesis útil ⇒ identidade (análogo Refine) | Assumptions SIM |
| `complex_expand` (2 overloads) | fecha aritmética LITERAL em ℚ(i); fora do fechamento ⇒ identidade; TRUNCADO por orçamento/profundidade ⇒ **ausência** (`complex.cpp:296-307` [COR-02]); pin `api_shape_test.cpp` ("complex_expand (stub)" — rótulo "(stub)" obsoleto desde o fechamento literal de complex_analysis §6; comentário `[DES-12]` corrigidor pendente junto do lote que liberar o arquivo) | nenhuma além do null de truncamento |
| `complex_conjugate` / `complex_abs` | funções livres aditivas (decisão de superfície complex_analysis §4) | fora do alcance ⇒ AUSÊNCIA (`Expression()`), nunca `z` devolvido (seria mentira sem nó inerte) | — |

Classe pós-D5: **R mantida por design D3** ("fiel à identidade; ausência honesta"): são APIs de
EXPANSÃO condicional — a identidade significa "premissas insuficientes", e o canal correto para
exigir transformação é FORNECER Assumptions (já suportado nas assinaturas). Nenhum flip possível
sem mudança de semantic.

### 2.5 Expansão/simplificação — `algebra/expand.hpp` + `algebra/simplify.hpp` (classe L + canal COR-02)

| API | Classe | Detalhe |
| --- | --- | --- |
| `expand` / `expand_all` (4 overloads) | **L** | motor distributivo real; identidade Legítima quando não há nada distributivo; assumptions aceitas |
| `simplify` / `full_simplify` (6 overloads puros + guarded) **[MIGRADA DES12-F]** | **L + corte→A** | busca de candidatas com `SimplifyOptions{cost, transformations, limits, scope}`; `ResourceLimits` CORTOU candidata ⇒ AUSÊNCIA (`choose_searched`, `simplify.cpp:263-266` [COR-02]); sem candidata melhor ⇒ identidade Legítima (pin `api_shape_test.cpp:221` "prefere a forma compacta"). Canais adjacentes `simplify_report`/`full_simplify_report` (§5): corte sai NAMED `ResourceLimit "candidate_search_truncated"`, entrada nula `InvalidArgument "null_expression"`; identidade classe-L permanece `None` |
| `best_candidate` | **L + corte→A** | idem via CandidateSearch |
| `candidate_forms` | lista observável | corte visível pelo TAMANHO da lista (pin existente; comentário em `simplify.cpp:291-294`) |
| `simplify(GuardedExpression…)` | canal COR-05 | premissas consumidas + restrição repropagada; malformado ⇒ GuardedExpression{} |

### 2.6 Fora do perímetro algébrico (referência cruzada, NÃO reescrita aqui)

- Engine (`rewrite`/`transform`/`fixed_point`/`nest_while`): contratos próprios em
  `engine/{rules,composition}.hpp`; pins de NÃO-null sob oscilação (`engine_runtime_test.cpp:~291`
  — fixed_point devolve forma observável, bound defensivo) citados na fila DES-12 como bloqueio
  de flip direto; qualquer mudança ali é lote engine dedicado.
- Solve/Linalg publicam `SolutionSet`/`MatrixStatus`/`FailureKind` tipados — NÃO pertencem à
  ambiguidade identidade-vs-ausência (têm carriers próprios desde F4/F8/F9).
- Numéricos (numeric/**): fora deste lote por proibição de escrita; F10/NUM-05 owns aquela fronteira.

---

## 3. Tabela-síntese pós-D5 (para auditoria rápida)

| API | Classe congelada | Canal melhor disponível? | Flip futuro exige |
| --- | --- | --- | --- |
| together/apart/cancel | R **[MIGRADAS DES12-F §5]** | cancel: Guarded (sim); reports Frontier (§5) | novo símbolo (B — PARCIALMENTE entregue em §5) |
| factor/factor_terms/factor_complete | R | Assumptions (sim) | novo símbolo (B) |
| collect (fora-domínio) | R **[MIGRADA DES12-F §5]** | variável-inválida já → A; report nomeia ambas | — |
| coefficient/numerator/denominator/quotient/remainder/gcd | A | já é o canal | — |
| substitute(puro) | L | Guarded overload (COR-05) | — |
| evaluate_numeric | L(símbolo)/A(violação) | — | — |
| trig_expand/trig_reduce | R (D3) | — | mudança de semantic |
| power_expand/refine | R→L condicional | Assumptions | — |
| complex_expand | R + truncamento→A | — | — |
| simplify/full_simplify/best_candidate | L + corte→A **[report MIGRADO §5]** | CandidateSearch/COR-02; report NOMEIA o corte | — |

## 4. Fronteiras — por que (D)+(C) é sonora e o que fica fora

1. **Ausência > palpite** manda em tudo: nenhuma API desta lista fabrica valor. Na classe R a
   identidade NÃO é um valor matemático afirmado — é "trabalho não realizado", e o consumidor
   sábio trata `saída == entrada` como "use o canal melhor ou furnize hipóteses". Esse é exatamente
   o uso que os goldens fazem (pins citados acima).
2. **Identidade ≠ ausência disfarçada** — e vice-versa. A confusão só é segura quando alguém PODE
   distinguir; hoje quem distingue é o teste (pins nomeados), não o tipo. Por isso o contrato
   declara a classe por API em vez de declarar uma política abstrata: um doc genérico ("recusas
   devolvem identidade") seria justamente o erro que a decisão D5 evitou ao exigir a lista.
3. **Por que a peça (C) não acrescentou campos trailing**: verificadas as options structs públicas
   (`SimplifyOptions`, `RewriteOptions`, `TransformOptions`, `IntegrateOptions`, `LimitOptions`,
   `SolveOptions`, `LinalgOptions`, `NumericOptions`+derivados), NENHUMA das APIs da classe R
   (together/apart/cancel/factor*/collect/trig_*) RECEBE options struct — logo não há onde plugar
   um campo aditivo alcançável. Nas APIs que receb SimplifyOptions, o corte já vira AUSÊNCIA
   público observável via COR-02 (`CandidateSearch.truncated`) e a identidade remanescente é
   legítima (L) — um campo opcional tipo `report_truncated` não teria PORTADOR na assinatura
   `Expression f(...)`: informação que não pode ser lida é ceremony, não contrato. Conclusão
   registrada: **(C) satisfeita-via-COR-02**; regen NÃO rodada (zero símbolos novos, zero headers
   tocados). Se um dia a peça (B) vier com F9/DES-01, o campo trailing reaparece naturalmente
   dentro do report.
4. **(B) FrontierReport fica para F9/DES-01** por decisão registrada (D5): um report estruturado
   `{expression, FailureKind, LimitExceeded}` atravessando a fronteira algébrica só vale com a tag
   de origem List/matriz resolvida na representação (F9), pois senão o report herda a ambiguidade
   container-vs-solução que F9 documentou. Até lá, este contrato + os carriers existentes
   (Guarded/optional/CandidateSearch) cobrem todos os casos medidos da fila.
5. **Pins preservados**: nenhum assert foi relaxado/regenerado. Os comentário `[DES-12]` adicionados
   em `algebra_simplify_rational_test.cpp` (collect + dois apart) apenas apontam para este documento;
   D01/D04 (core_integrity) e F10 (numeric) intocados, conforme mandato.

---

## 5. Execução DES12-FRONTIER — sinalização estruturada (peça B entregue, aditiva)

> Lote **DES12-FRONTIER** · gatilho: D5 SUPERADA PARCIALMENTE (`docs/decisiones.md`:"a Lib já está
> madura o suficiente para retornar uma Expression que informa um erro ao invés de retornar a
> identidade"). Mecanismo escolhido: opção (i) do briefing — struct rica adjunta reusando enums
> EXISTENTES; a opção (ii) (Expressão-documental rotulada / nó-sentinel no AST) foi REJEITADA com
> registro de prós/contras em `.szwork/des12f_design.md`: um sentinel colidiria em
> `equivalent()`/`expr_equal`/canon e entraria como VALOR matemático em `substitute`/`expand` —
extamente a poluição do AST que a decisão D5 temeu.

### 5.1 O canal: `FrontierReport` (`include/symmath/core/failure.hpp`, aditivo)

```cpp
struct FrontierReport {
  Expression expression;          // forma transformada; sob recusa, eco da entrada RECEBIDA
  FailureKind failure = FailureKind::None;   // enum existente — NENHUM enum novo
  const char* reason = nullptr;   // sítio de recusa NOMEADO (literal diagnóstico ASCII)
  bool failed() const;            // is_failure(failure): cobre InvalidArgument E ResourceLimit
};
```

Regra de precedência (mesma do `TransformResult`, D14): com `failed()==true`, apenas
`failure`+`reason` são significativos; `.expression` devolve a árvore recebida para o consumidor
não precisar recompor, mas nunca é resultado matemático. Mapeamento: `InvalidArgument` = recusa
antiga-classe-R/A fora do domínio; `ResourceLimit` = corte por orçamento; `None` = sucesso (a
identidade legítima classe-L permanece `None` — "procurei e nada mudou" não é erro). Pura e
determinística (C1), NO_EXCEPTIONS-safe (não lança).

### 5.2 API-a-API antes/depois (9 símbolos aditivos totais, zero assinaturas alteradas)

| API antiga (contrato intacto, pinada) | Canal adjunto novo | Sítios nomeados (`reason`) |
| --- | --- | --- |
| `together(e)` → identidade | `together_report(e)` | `not_rationalizable`, `rebuild_failed` |
| `apart(e[, v])` → identidade | `apart_report(e[, v])` | `not_rationalizable`, `no_unique_symbol`, `variable_absent_from_denominator`, `numerator_not_univariate`, `denominator_base_not_matched`, `pole_shape_unsupported`, `poles_not_distinct`, `degree_out_of_range`, `poly_division_failed`, `partial_fractions_failed` |
| `cancel(e)` → identidade | `cancel_report(e)` | `not_rationalizable`, `reduce_failed`, `rebuild_failed` |
| `collect(e, var/list)` → R+A mudos | `collect_report(e, var/list)` | `non_atomic_variable`, `outside_polynomial_domain`, `collect_render_failed` |
| `simplify/full_simplify(e,…)` → A mudo no corte | `simplify_report(e[, assumptions[, options]])`, `full_simplify_report(e[, assumptions])` | `candidate_search_truncated` (ResourceLimit), `null_expression` |

Notas semânticas registradas:
- **Delegação por construção**: as APIs antigas e os reports leem do MESMO corpo interno
  (`apart_tagged`/`together_tagged`/`cancel_tagged` em `rational.cpp`; `collect_internal` em
  `polynomial.cpp`; `build_candidates`/`choose_best` em `simplify.cpp`) — comportamento old-contract
  byte-idêntico garantido e PROVADO por goldens [DES12-F] (`.expression == api_antiga(input)` em
  sucesso + pins negativos antigos ao lado de cada recusa nomeada).
- **Collect multi-variável (política conservadora)**: se QUALQUER variável do vetor caiu fora do
  domínio, o report marca a operação inteira `InvalidArgument "outside_polynomial_domain"` com eco
  da entrada ORIGINAL (ausência > palpite: saída parcial não pode ser lida como coleta completa).
  No caso univariado isto coincide exatamente com a identidade antiga.
- **Orçamento canônico grosseiro**: esgotamento de `CanonBudget` dentro de `rf_from_expr` cai sob
  `not_rationalizable` (o internals não expõe "corte" vs "forma") — gap honesto registrado, flip
  futuro exigiria propagação de motivo no kernel canon (lote dedicado).
- **Sítios pinados**: todos os `reason` acima que aparecem nos goldens foram conferidos por probe
  executável ANTES do pin (valores reais capturados em `evidence/probe_des12f.cpp` durante o lote).

### 5.3 Plano de migração dos consumers antigos

1. Consumers hoje: tratam `saída == entrada` como recusa. Isso CONTINUA válido — as APIs puras
   permanecem vivas e pinadas (compatibilidade aditiva absoluta deste lote).
2. Novos consumers: usam `*_report` e checam `failed()` ANTES de interpretar `.expression`.
3. Migração gradual: cada call-site troca `f(x) == x ? …` por `auto r = f_report(x); r.failed() ? …`
   mantendo o mesmo resultado matemático (delegação pinada ⇒ troca sem risco de regressão).
4. Flip definitivo (NÃO neste lote): promover a sinalização nas APIs puras exige mudança de
   semantic + regen + OK do lead (regra-mestre §1); decisão humana/F9 pendente.

### 5.4 O que NÃO migrou (e por quê)

- `trig_expand`/`trig_reduce`/`power_expand`/`refine`/`complex_expand`: classe R/D3-fiel mantida por
  design (premissas insuficientes ≠ erro; o canal correto é furnecer Assumptions). Candidates claros
  para um lote FUTURO DES12-F-trig se o usuário pedir.
- Família fatoração (`factor*`): já tem `Assumptions` + `FactorTermsResult` (melhor shape da casa);
  migrar quando houver demanda medida.
- Engine/numeric/solver: publicam carriers tipados próprios (`StopReason`, `NumericStatus`,
  `SolutionSet`) — fora da ambiguidade identidade-vs-ausência (§2.6 do contrato original).

*Gerado pelo lote DES-12-CONTRATO (sessão estudo-decisoes, REG-01) + extensão DES12-FRONTIER (§5).*