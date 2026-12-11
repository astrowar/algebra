# Plano — Funções não interpretadas: axiomas, relações funcionais e deduções

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

Análise crítica de um blueprint externo (CTRS/indução/equality saturation) contra o
estado REAL da árvore (2026-12).

**Companion docs:** `DESIGN_FUNCOES_NAO_INTERPRETADAS.md` (contratos, semântica dos
vereditos mapeada sobre o motor de igualdade, fronteiras matemáticas) e
`TODO_FUNCOES_NAO_INTERPRETADAS.md` (checklist executável por batch, com critérios de
aceitação). Princípios da casa governam tudo: biblioteca estática
sem dependências, `-fno-exceptions -fno-rtti`, alvo ESP32 (ROM limitada), recusa honesta
em vez de fabricar, e "paridade é conhecimento, licença vem da regra".

## 1. O que o blueprint acerta para esta árvore

- **Definição separada de propriedades** — já é a espinha dorsal: `funclib::Entry`
  (nome/kind/paridade/hooks), `define_function` (`FunctionDefinition`: regra de expansão
  + simetria + `FunctionSemantics`), famílias de regras em `src/rules/`.
- **Funções nativas e de usuário no mesmo mecanismo** — a direção já tomada: paridade
  dos built-ins e a reflexão declarada de `define_function` compartilham `funclib::Parity`.
- **UNKNOWN como resposta de primeira classe** — o motor de igualdade já tem
  `Equal/NotEqual/Unknown` com política de domínio (`SameDomain/CommonDomain`), certificados
  e traços; `solve_system` reporta `err`; integração devolve `Unevaluated` honesto.
- **Pattern matcher pronto** — módulo `matching/` com AC-matching e suite de 200 casos;
  `make_rule` compila padrões/template com metavariables validadas (MT-10).
- **Reescrita controlada pronta** — `replace`/`replace_all`/`replace_repeated` distinguem
  `FixedPoint/CycleDetected/ResourceLimit` com orçamento único e commit atômico. É o
  anti-loop (§5 do blueprint) já resolvido por budget+ciclo, não por prova de terminação.

## 2. Mapeamento das fases do blueprint → componentes existentes

| Fase do blueprint | Estado aqui | Onde |
|---|---|---|
| 2 Pattern matching | **existe** | `matching/`, `rewrite/rule.hpp` |
| 3 Conditional rewriting | **parcial** — ciclo/orçamento prontos; falta orientação por estratégia (evaluate vs simplify) | `rewrite/replace.cpp` |
| 4 Equational reasoning | **existe forte** —引擎 de igualdade com tiers + certificates | `equality/` |
| 5 Assumption engine | **parcial** — `parse_condition`, canal `refine`, guardas NonZero/Positive; falta ∀ e domínios ℕ/ℤ | `condition/`, `refine` |
| 1 Registro de axiomas | **novo** — hoje só regras executáveis | extende `rules/definitions.hpp` |
| 6 Indução matemática | **novo** — ver §4 (recorte) | — |
| 7 Equality saturation / e-graphs | **rejeitado** | ROM/dependências |
| 8 Property discovery | **rejeitado por ora** | escopo |

## 3. Correções matemáticas ao blueprint (antes de codar expectativas)

1. **"INCONSISTENT" de `f(x)=x·f(x−1), f(0)=1` depende do domínio**: sobre todos os
   reais (recorrência universal em x=0 dá f(0)=0·f(−1)=0) é contraditório; restrita a
   inteiros positivos é perfeitamente consistente (é a recorrência do fatorial/Γ). O
   registro de axiomas PRECISA carregar o domínio do quantificador — sem isso, ou se
   falsifica inconsistência ou se falseia consistência.
2. **Identificação com Γ continua UNKNOWN mesmo com recorrência+f(0)=1**: correta no
   blueprint (falta hipótese tipo Bohr–Mollerup/log-convexidade). Nossa implementação
   deve responder Unknown, nunca "gamma(x+1)".
3. **`f(x)=xf(1)` a partir de aditividade é UNKNOWN sem continuidade** — coerente com a
   filosofia da casa: hipótese registrada (`continuous`) não é suposta em silêncio.

## 4. Recorte honesto da indução (fase 6)

- **6a — Avaliação literal por recorrência (viável agora)**: `f(5)` com axioma
  `f(x)=x·f(x−1)` + nó `f(0)=0` é term-rewriting ACOTADO: desdobra até hitting o nó,
  com o budget existente (`ResourceLimit` se estourar). Cobre a tabela inteira do
  blueprint exceto as provas simbólicas. Domínio: argumentos literais Int ≥ 0 (ou o
  domínio declarado no axioma); fora dele → Unknown/recusa.
- **6b — Indução simbólica `∀n∈ℕ₀` (FORA de escopo por ora)**: exige teoria de domínio
  inteiro + motor de prova indutiva; é pesquisa, não refactor. Registrado como futuro;
  nada de meio-caminho que finja PROVADO.

## 5. Rejeições registradas (não-fazer)

- **SMT solvers / e-graphs / equality saturation / Knuth–Bendix**: dependências externas
  ou custo de ROM incompatível com biblioteca estática embedded. O motor de igualdade
  próprio (tiers + witness + certificates) é a aposta da casa e já cobre o caso central.
- **Verificação automática de terminação/confluência de CTRS**: substituída pelo que já
  existe — orçamento de firing + `CycleDetected`. Prova de terminação é decisão de
  projeto errada para este alvo.

## 6. Batches propostos (cada um com critérios de aceitação da casa)

- **Batch A — Registro de axiomas declarativo** (núcleo novo):
  `Axiom { lhs: UExpr, rhs: UExpr, domain: Condition }` + `AxiomSet` por função, ligado
  ao `FunctionDefinition` existente. Sem strings: árvores AST + `parse_condition`.
  Aceite: construção/refusal testados; nenhuma mudança de comportamento atual.
- **Batch B — Avaliação literal por recorrência (6a)**: avaliador dirigido por nós
  (`f(k)`→ reescreve via axioma until knot/literal), usando o orçamento de reescrita;
  testes da tabela do blueprint (f(100)=0 PROVED-path, f(-1)/f(0.5) → recusa honesta).
- **Batch C — Integração com o motor de igualdade**: `EqualityContext.functions` ganha
  os axiomas da função (tier estrutural usa-os como premissas); resultados seguem o
  contrato Equal/NotEqual/Unknown — provar `f(10)=0` vira `check_equality(...)==Equal`
  consumindo o axioma.
- **Batch D — Domínios de quantificador (ℕ/ℤ)** na condition language: predikado de
  membership; gate nas deduções (fórmulas fora do domínioDECLARADO nunca deduzem).
- **Pós-plano (registrado, não agendado)**: indução simbólica (6b), descoberta de
  propriedades, paridade derivada de axiomas (f(-x)=f(x) ⊢ reflexões como Batch B/C).

## 7. Relação com o que já foi feito

- `define_function` (definição explícita) permanece o caminho de AVALIAÇÃO direta;
  axiomas são a camada ADICIONAL (relação funcional), não substituem definição.
- As famílias em `src/rules/` continuam sendo o lar do conhecimento dos built-ins;
  a recomendação final do blueprint (mesmo mecanismo para nativos e usuário) já vale
  para paridade/domínio — estender aos axiomas é Batch C, não revolução.

## Status

- [x] Batch A — registro de axiomas (AST + condition): `rules/axioms.hpp` + bundle
      `declare_axioms` + `find_axiom_conflicts` via o motor de igualdade existente;
      testes AXM-01…07 (commit 8b71caf). Re-verificação sob ASan feita e limpa.
- [x] Batch B — avaliação literal por recorrência (6a) com budget:
      `rules/axiom_eval.hpp/.cpp` — `eval_recurrence` (Int ≥ 0, budget de firings/
      profundidade, domínios como gate), `expand_recurrence` (expansão simbólica
      limitada, símbolo nunca some), `derive_shift_quotient` (regra f(t+1)/f(t)→q
      com guarda NonZero derivada); testes AXM-08…21 verdes (negativos,
      funclib-interaction e parser inclusos; GCC -Werror + MSVC + ASan limpos).
- [x] Batch C CONCLUÍDO — axiomas no EqualityContext: campo `axioms` (clone
      profundo, contexto value type), passo 1b dobra f(knot) literal antes dos
      tiers, trace AxiomPremiss com ids; tabela de aceitação migrada
      (AXM-B01…15, defer-com-motivo onde ℕ/ℤ pedir). Falta só mecânica de família.
- [ ] Batch D — membership ℕ/ℤ na condition language
- [ ] 6b — indução simbólica (future work, registrado)