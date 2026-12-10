# TODO — Funções não interpretadas (axiomas, recorrências, deduções)

Companion executável de `PLANO_FUNCOES_IMPLICITAS.md` (análise/batches) e
`DESIGN_FUNCOES_NAO_INTERPRETADAS.md` (contratos e fronteiras matemáticas). Estilo da
casa: cada item com critério de aceitação verificável; fechado só com evidência.

## Batch A — Registro de axiomas declarativo

- [x] `struct Axiom { UExpr lhs; UExpr rhs; Condition domain; std::string id; }` +
      `AxiomSet` em `include/algebra/rules/axioms.hpp` — AST pura (UCond do módulo
      condition, nunca strings como armazenamento); `make_axiom`/`make_axiom_from_text`.
      Evidência: AXM-01/02 verdes; api_gate compila o header standalone.
- [x] Recusa de axioma SEM domínio declarado (consistência é relativa ao domínio —
      DESIGN §5.1): domínio nulo ou constant-false ⇒ nullopt. Evidência: AXM-02.
- [x] Bundle por função: `declare_axioms(name, axioms)` + `axiom_name_vetoed` — nomes
      do funclib vetados exatamente como em `define_function`; nome vazio/conjunto
      vazio/axiom nulo recusados. Evidência: AXM-03 (`sin`/`log` vetoed, `f` livre).
- [x] `find_axiom_conflicts`: pares de mesmo LHS cujos RHS o motor de igualdade
      refute DECISIVAMENTE (NotEqual ⇒ conflito com ids "A1 vs A2"; Equal é
      redundância e Unknown é inconclusivo — nenhum dos dois reporta). Escopo Batch A
      documentado: comparação direta do que os axiomas AFIRMAM; instanciação de
      recorrência em nó (f(x)=x·f(x−1) ⊢ f(0)=0) é Batch C/D. Cap
      `kMaxAxiomCompare`=64 com `complete=false` honesto. Evidência: AXM-04/05/06/07.

**Batch A concluído (commit 8b71caf):** registry declarativo + veto de shadowing +
relatório de conflito mesmo-LHS; AXM-01…07 verdes. Re-verificação sob ASan feita
(arvore atual, MSVC /fsanitize=address): suíte completa limpa, exit 0.

## Batch B — Avaliação literal por recorrência (recorte 6a)

- [x] Avaliador dirigido por nó: `eval_recurrence(fa, arg)` para k Int ≥ 0 desdobra
      via axioma funcional até hitting o nó de contorno, sob orçamento de firing
      (`AxiomEvalBudget{max_fires,max_depth}`, campos ≤ 0 = default da casa).
      Aceite: `f(5)`→ valor exato; `f(100)` resolve sem estourar (budget coberto por
      teste de ResourceLimit forçado). Evidência: AXM-08 (f(5)=120 exato) e AXM-11
      (g(100)=100 em 101 firings; budget{10} ⇒ ResourceLimit honesto, nunca valor).
- [x] Fora do domínio do nó/axioma → recusa honesta: `f(-1)`, `f(0.5)`, `f(x)` simbólico
      permanecem como estão (nada de "simplificação" fabricada); toda recusa carrega
      `reason`. Domínio NÃO verificável também não dispara (precedente NonZero/Positive).
      Aceite: tabela do blueprint lado UNKNOWN reproduzida em testes. Evidência:
      AXM-09 (as três recusas com motivo, value nulo) + AXM-10 (domínio x>2 dispara
      dentro, recusa abaixo — gate de disparo por domínio).
- [x] Expansão dirigida limitada: `expand_recurrence(e, fa, steps)` (parâmetro de
      profundidade explícito, clamp [1, kMaxAxiomExpandSteps]; símbolo nunca some).
      Aceite: teste pinna a forma expandida E a permanência de f. Evidência: AXM-12
      (`expand(f(x),2)` = `x·(x−1)·f(x−2)` pinna por printed form; depth 1 deixa um
      descascado). Nota registrada: `equals()` responde Unknown para f não interpretada
      até o Batch C levar os axiomas como premissas — o pin usa a forma impressa.
- [x] `f(x+1)/f(x) → x+1` quando f≠0 decorre do axioma (guarda NonZero derivada, não
      assumida). Evidência: AXM-13 — `derive_shift_quotient` compila a regra via
      make_rule e devolve `DomainGuard{NonZero, f(t)}` + provenance id, estilo
      cancel_checked; aplicação pinna `x+1`. Integração no check_equality é Batch C
      (aceite total lá: guard reportado pelo motor).

**Batch B concluído:** `rules/axiom_eval.hpp` (+ `axiom_eval_detail.hpp` interno)
e três TUs dentro do contrato de 200 linhas (`axiom_eval_domain.cpp` 82,
`axiom_eval_literal.cpp` 148, `axiom_eval_expand.cpp` 101) — avaliador literal com
budget, recusas honestas com motivo, expansão dirigida limitada e quociente
derivado com guarda NonZero.

Evidência: AXM-08…13 (`expression_axiom_eval_tests.cpp`) + AXM-14…21
(`expression_axiom_edge_tests.cpp`: Overflow int64 sem wrap, NoAxiom, cap de
profundidade, domínio não verificável recusa, knot-only/non-recurrence refusals,
recorrência via built-in `fact` fold exato (34560 = produto dos fatoriais),
sqrt→Real honesto, fronteiras do parser). Bundle compartilhado em
`expression_axiom_bundle.hpp`. Suíte completa verde sob GCC -Werror (Release),
MSVC e **ASan** (MSVC /fsanitize=address, exit 0); ctest 3/3; clang++ ausente
nesta máquina (preset `clang` fica para CI).

Achismo de parser registrado (AXM-21): `default_variable_names()` = {x,y,z,w,a,b,c}
e o parser lê `<var>(expr)` como produto implícito (`w(x)` = w·x) e `fact(5)`
como `5!` — nomes de funções axiomáticas precisam ficar fora desse conjunto.

Pendência registrada: integração no check_equality (Batch C).

## Batch C — Axiomas no motor de igualdade

- [x] `EqualityContext.axioms` carrega o `AxiomSet` por função (valor-copiável:
      clone profundo via `clone_axiom_bundle`; o contexto permanece um tipo de
      valor para todos os callers existentes). O passo 1b do pipeline dobra
      chamadas LITERAIS f(knot) antes dos tiers, com eventos
      `TraceStepKind::AxiomPremiss` nomeando os ids disparados + nota de
      proveniência no summary/diagnostic. Aceite:
      `check_equality(f(10), 0, ctx)==Equal` com certificado referenciando A1/A2.
      Evidência: AXM-C01/C02 verdes (`expression_axiom_eq_tests.cpp`).
- [x] DISPROVED path: `check_equality(f(2), 1, ctx)==NotEqual` via refutação
      direta pelo nó+axioma (o valor dobrado chega à maquinaria de witness
      verificado como qualquer constante). Evidência: AXM-C02.
- [~] UNKNOWN garantido onde o blueprint exige: simbólico permanece Unknown
      (AXM-C03 pinna `f(x)` vs `x*f(x−1)` — DESIGN §5.2, nada reescreve).
      Falta a linha da aditividade (§5.3): exige os mecânicos de família
      (lhs não-unário f(x+y)), registrados em Future Work.
- [x] Suite de aceitação do blueprint migrada (AXM-B01…B15 em
      `tests/expression_axiom_blueprint_tests.cpp`): cada linha com o veredito
      mapeado (PROVED→Equal B01–B03, DISPROVED→NotEqual B04, UNKNOWN B05–B07,
      fronteira de descida B08, RESOURCE_LIMIT→ResourceLimit B09) ou DEFERRED com
      motivo quando o domínio pedir ℕ/ℤ completo/mecânica de família (B10–B15 —
      nunca silenciosamente descartadas, jamais rebaixadas para passar).

**Batch C concluído:** canal de premissas literal + Equal/NotEqual/Unknown honestos
+ regressão zero sem bundle (AXM-C01…04) + tabela de aceitação migrada (AXM-B01…15).
Pendências registradas como Future Work: mecânicos de família (aditividade/
paridade/periodicidade, lhs não-unário) e a prova ∀n∈ℕ₀ (Batch D + 6b).

## Batch D — Domínios de quantificador ℕ/ℤ na condition language

- [ ] Predicado de membership (`n ∈ Nat`, `n ∈ Int`) em `parse_condition` + avaliação
      em `domain_eval` para literais. Aceite: `f(n)=0 ∀n∈Nat` tem base/passo avaliáveis;
      `f(-1)` continua fora (recusa).
- [ ] Gate de dedução: regra só fire quando o argumento satisfaz o domínio do axioma
      (mecanismo de guarda já existe — reuse guardas NonZero/Positive pattern). Aceite:
      teste prova que fora do domínio nada deduz.
- [ ] Consistência relativa ao domínio fecha o ciclo do Batch A (ℝ→inconsistente,
      ℤ⁺→consistente para o par fatorial). Aceite: os dois veredortes pinados.

## Future work (registrado, NÃO agendado)

- [ ] 6b — indução simbólica `∀n∈ℕ₀` (motor indutivo + teoria de domínio inteiro;
      research work — nunca emitar PROVADO simulado).
- [ ] Periodicidade/aditividade/multiplicatividade como mecânicos de família (catálogo
      DESIGN §2): redução de argumento, `f(nx)=n·f(x)`, `f(−x)=1/f(x)` — cada um vira
      família/arquivo próprio no padrão de `src/rules/`.
- [ ] Propriedade diferencial (`f′=f` ⊢ `f″=f`, `∫f=f+C`) — depende do hook de derivada
      no funclib (mesma lacuna registrada em euler-lagrange revertido).
- [ ] Descoberta de propriedades (blueprint fase 8) — fora de escopo por ora.

## Rejeições permanentes (motivo registrado no PLANO §5)

SMT/e-graphs/equality saturation/Knuth–Bendix (dependência+ROM) e prova automática de
terminação (budget+CycleDetected já resolvem). Não reabrir sem mudança de alvo.