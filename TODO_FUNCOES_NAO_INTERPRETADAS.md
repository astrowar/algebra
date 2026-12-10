# TODO — Funções não interpretadas (axiomas, recorrências, deduções)

Companion executável de `PLANO_FUNCOES_IMPLICITAS.md` (análise/batches) e
`DESIGN_FUNCOES_NAO_INTERPRETADAS.md` (contratos e fronteiras matemáticas). Estilo da
casa: cada item com critério de aceitação verificável; fechado só com evidência.

## Batch A — Registro de axiomas declarativo

- [ ] `struct Axiom { UExpr lhs; UExpr rhs; Condition domain; std::string id; }` +
      `AxiomSet` em novo header canônico (`include/algebra/rules/axioms.hpp`), AST pura
      (sem strings como armazenamento). Aceite: compila standalone no api_gate;
      construção/recusa testados.
- [ ] Recusa de axioma SEM domínio declarado (consistência é relativa ao domínio —
      DESIGN §5.1). Aceite: teste dedicado cobre a recusa com motivo.
- [ ] Ligação ao `FunctionDefinition` existente: `define_axiom(name, var_lhs, var_rhs,
      domain)` devolvendo o bundle; nomes do funclib continuam vetados (shadowing).
      Aceite: UD-06 estendido cobre `sin`/`log`.
- [ ] Relatório de conflito entre axiomas ( pares contraditórios detectáveis via
      `check_equality` sob contexto comum ) — apresentação com ids ("A1 vs A2"), sem
      veredito novo (mapeia sobre Equal/NotEqual/Unknown). Aceite: par
      `f(x)=x·f(x−1)`+`f(0)=1` sobre ℝ reported inconsistente; sobre ℤ⁺ não (Batch D
      habilita o gate — antes, ambos Unknown por falta de domínio inteiro).

## Batch B — Avaliação literal por recorrência (recorte 6a)

- [ ] Avaliador dirigido por nó: `f(k)` para k Int ≥ 0 desdobra via axioma funcional
      até hitting o nó de contorno (`f(0)`), sob o orçamento de firing existente.
      Aceite: `f(5)`→ valor exato; `f(100)` resolve sem estourar (budget coberto por
      teste de ResourceLimit forçado).
- [ ] Fora do domínio do nó/axioma → recusa honesta: `f(-1)`, `f(0.5)`, `f(x)` simbólico
      permanecem como estão (nada de "simplificação" fabricada). Aceite: tabela do
      blueprint lado UNKNOWN reproduzida em testes.
- [ ] Expansão dirigida limitada: `expand(f(x), 2)` → `x·(x−1)·f(x−2)` (parametro de
      profundidade explícito, default 1 passo; símbolo nunca some). Aceite: teste pinna
      a forma expandida E a permanência de f.
- [ ] `f(x+1)/f(x) → x+1` quando f≠0 decorre do axioma (guarda NonZero derivada, não
      assumida). Aceite: check_equality com o guard reportado, estilo cancel_checked.

## Batch C — Axiomas no motor de igualdade

- [ ] `EqualityContext.functions` (ou campo irmão) carrega o `AxiomSet` por função; o
      tier estrutural/racional usa axiomas como premissas com registro no trace
      (`TraceStepKind` ganha categoria? — decidir lendo proof_recorder.hpp antes).
      Aceite: `check_equality(f(10), 0, ctx)==Equal` com certificado referenciando A1/A2.
- [ ] DISPROVED path: `check_equality(f(2), 1, ctx)==NotEqual` via refutação direta pelo
      nó+axioma (witness trivial). Aceite: teste dedicado.
- [ ]UNKNOWN garantido onde o blueprint exige: `f(x)=γ(x+1)` → Unknown (DESIGN §5.2);
      aditividade ⊬ linearidade sem continuidade (§5.3). Aceite: testes pinna Unknown
      com motivo, nunca Equal silencioso.
- [ ] Suite de aceitação do blueprint migrada para `tests/expression_axiom_tests.cpp`
      (IDs AXM-xx): as ~19 linhas da tabela §8 do blueprint externo, cada uma com o
      veredito mapeado (PROVED→Equal etc.) ou marcada como Batch D/futuro quando o
      domínio pedir ℕ/ℤ completo.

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