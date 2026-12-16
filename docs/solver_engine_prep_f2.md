# Prep F2 — TRG-03 (π não-opaco) + famílias trig n∈ℤ — RASCUNHO DE CONTRATO

> **Retired tooling (owner decision).** The `tools/` tree and `docs/audit/**` were deleted: build
> tooling is CMake-only and there is no Python in this project. References below to those paths are
> historical records whose files no longer exist (`git show <commit>:<path>` recovers them); the
> ctest gates that ran them no longer exist either.


> Briefing consumado (executado — `docs/solver_engine_report_fecho.md`); conservado porque o código cita seus §§ como proveniência de goldens.

> **Status: PREPARAÇÃO READ-ONLY** (gate D4/SOLV-D1 fechado em bc70a88 — nada implementado).
> Plano-canônico: `docs/TODO.md §SLD-SOLV-F3..F5`. Decisão vinculante: `docs/TODO.md §DEC` §PACOTE
> PÓS-QUESTIONÁRIO (D1/D5). Este doc é briefing para os workers TRG-03 e F2 quando os gates abrirem.

## 0. Ordem interna obrigatória da F2 (decisão explícita do usuário)

1. **TRG-03 PRIMEIRO**: aritmética de constantes opacas para valores especiais. Nenhuma família
   trig com valores antes disso.
2. Depois: famílias trig n∈ℤ (sub-fase mono-termo `f(ax+b)=c`; combinações R·sen(ax+φ) ficam
   para sub-fase 2b, fora do escopo GO se custar caro — decidir no próprio lote).

## 1. Estado atual verificado (levantamento read-only, HEAD bc70a88)

- `pi()` = `constant("pi")` → nó `Constant` sem valor (`include/symmath/core/constants.hpp:12`).
- poly_canon trata átomos como folhas indistinguíveis (`src/internal/poly_canon.cpp:12`) — mas
  coeficientes racionais sobre átomo livre CANONIZAM: `mul(rational(1,2), pi())` + `mul(2, …)`
  colapsam via coeficiente racional. O que NÃO existe é avaliação: `sin(pi/2) → 1`,
  `cos(pi) → -1`, `tan(pi/4) → 1`, somas do tipo `pi/2 + pi/2 → pi`.
- DEC-04=B já tem peças reutilizáveis (`src/internal/trig_identities.cpp:207-235`):
  `pi_half()`, `bounded_by(angle, lo, hi, assumptions)` pararamos principais ABERTOS.
- Recusa atual: `solve.cpp::refusal_solution` → `branch_ambiguous_equation` casa apenas
  `sin/cos/tan(unknown) − c` (args.size()==1, arg == incógnita NUA) → BranchLimited vazio.
  `sin(2x−π/3)` (afim) cai fora do matcher hoje → NotSupported. AFINS são lacuna da F2.
- Predicados públicos prontos: `integer()/nonzero()/greater()/less()/equal()/real()`
  (`include/symmath/core/assumptions.hpp:66-71`) + `has_integer/has_nonzero`.
- Numérico RECUSA π: `n_value` exige trajetória exata em Q (`src/numeric/value.cpp`, DES-11).
  Verificação das famílias = M-host (std::sin/cos doubles, tol 1e-10) ou pin só de FORMA.

## 2. TRG-03 — contrato proposto (aritmética de constantes opacas)

Escopo mínimo sound (aditivo dentro de `src/internal/trig_identities.*` ou unidade nova
`src/internal/pi_arith.{hpp,cpp}`, registrado no manifesto como parte de canonical-kernel):

1. **Tabela de valores especiais estrutural** (sem double jamais no caminho simbólico):
   sin(0)=0, sin(±π/2)=±1, sin(π)=0, cos(0)=1, cos(±π/2)=0, cos(π)=−1, tan(0)=0,
   tan(π/4)=1, tan(±π/4)=±1. Reconhecimento por matching ESTRUTURAL contra terminais
   canônicos (mesmo padrão de `inverse_composition_rule`): args = k·(π/2), k∈ℚ.
2. **Aritmética racional×π**: `rat·π + rat·π → (rat+rat)·π` (somas canônicas), já parcialmente
   coberto pelo canon polinomial — verificar e cobrir o que falta (ex.: forma expandida).
3. **Determinismo**: tabela aplicada via rewrite engine condicionada às hipóteses existentes;
   zero estado global; sem promotion de Estimated→Rigorous (F10 intacto).
4. **Honestidade**: k fora da tabela (ex.: sin(π/3) sem tabela √3/2) permanece átomo —
   ausência > palpite. Tabela inicial fecha em múltiplos de π/2 com valor racional apenas.

Critério de aceite TRG-03: goldens `sin(pi/2)≡1`, `cos(pi)≡−1`, `tan(pi/4)≡1` via
`equivalent()`; `sin(pi/3)` continua NÃO-colapsado (golden negativo); regressão EQU-001/
permutações de fix-s1-lote verde.

## 3. Famílias trig n∈ℤ — contratos por forma (DEC-S1=A COM condição dura)

**CONDIÇÃO DURA DO USUÁRIO (vinculante):** a família `x = π/6 + 2πn, n∈ℤ` sai como
`BranchLimited` (status carrega a informação) **SEMPRE que não houver prova de completude**.
Não existe status novo `Partial` na API (enum é {Complete, Generic, BranchLimited, Unknown});
o porteiro é: `Complete` ⇔ completude provada sob hypotheses; caso contrário `BranchLimited`
(com conjunto possivelmente POPULADO — diferente do diagnóstico-vazio DEC-04=B, que fica
intocado para a forma g(x)=c sem hypotheses).

> **DECISÃO DO ORQUESTRADOR (eco registrado nesta entrega):** o usuário escreveu "Partial OU
> BranchLimited" na decisão; `BranchLimited` existente SATISFAZ o requisito e **NÃO** se cria
> variante pública nova (`Partial`) nesta entrega — princípio additive-mínimo da casa: enum novo
> é superfície permanente sem ganho informacional sobre BranchLimited+conditions. Se um dia a
> taxonomia pedir granularidade fina (ex.: Partial ≠ BranchLimited semanticamente), vira DEC
> própria com justificativa.

| entrada (+hypotheses) | esperado | status | pegadinha |
|---|---|---|---|
| sin(x)=1/2, domain Real, c concreto com \|c\|≤1 provável | {arcsin(½)+2πk, π−arcsin(½)+2πk}, cond `integer(k)` | **Complete** | dois geradores, nunca só arcsin |
| sin(x)=2, domain Real | vazio + provado \|c\|>1 | Complete ⇒ `proven_empty()==true` | \|c\|>1 ≠ BranchLimited |
| sin(x)=c SIMBÓLICA sem bound | família publicada COM geradores | **BranchLimited** (decisão dura: sem prova de \|c\|≤1 ⇒ nunca Complete) | status carrega a informação |
| sin(x)=c sem hypotheses nenhuma | BranchLimited VAZIO (COMPORTAMENTO HOJE preservado — golden negativo) | BranchLimited | não-regressão DEC-04=B |
| cos(x)=0, domain Real | {π/2+πk} período π (forma única ok) | Complete | cos≠tan: polos |
| tan(x)=1, domain Real | {π/4+πk} período **π** | Complete | confusão período 2π; polos implícitos ⇒ condition `nonzero(cos)` ou nota |
| sin(2x−π/3)=0 | {π/6+πk/2} — escala divide período | depende de provas; afim novo | argumento afim (lacuna do matcher atual) |
| sin(k·L)=0, L símbolo | k=nπ/L, cond `integer(n) ∧ nonzero(L)` sob Real(L) | Complete **só com** nonzero explícito (DEC-09=A) | denominador-zero; DES-09/gatilho test-box |
| sin(x)=sin(kx), k símbolo livre | AUSÊNCIA honesta (Generic/NotSupported) com razão publicada | — | **racional-dependência pinada: nunca Complete**; k∈ℚ decidida muda a estrutura |
| sin(x)=c + intervalo aberto (Greater/Less) | ramo único quando o intervalo força | Complete nesse ramo | usa `bounded_by` já existente |

Regras transversais (§c do plano-canônico): Complete ⇒ argumento publicado em `conditions`;
determinismo (gerador principal primeiro, depois ±/períodos); substituir k→{−2,0,1,2} gera 4
instâncias distintas verificadas M-host (tol 1e-10) ou pin de FORMA rotulado (DES-11: π não
amostrável no Numeric até lá).

## 4. Arquivos-alvo e orçamento (quando gates abrirem)

- Nova unidade privada `src/solver/trig_solve.{hpp,cpp}` (+manifesto+CMake, módulo
  solver-symbolic ~41 KiB de 200 KiB — folga confortável; particionar p/ `solver-trig` só
  se module_budget estourar, decisão no PR via medição).
- **Diretriz de pilha (dados ledger §8 @ 7c424ce, frames xtensa reais)**: traversal raso/
  iterativo onde possível e recursão propositalmente baixa na família trig (referência:
  integrate_node ~0,9–1,2 KB/nível; push_operand 144 B/frame). Citar §8 no comentário do
  código. Se alguma recursão profunda for inevitável, reportar ao autopiloto-todo para registro
  bytes/nível na fila de unificação do limite defensivo AST (teto derivado do accessor
  stack_budget_max_depth() passa a cobrir as famílias trig também).
- Gate interno `solve.cpp::refusal_solution`: comportamento DEC-04=B atual vira fallback;
  aditivo gating por availability of hypotheses (padrão N1/OPCAO_B da Bhaskara).
- Releitura de `tools/modules.manifest` + CMakeLists logo antes de editar (arquivo quente).

## 5. Plano de testes (red→green por sub-lote)

- Binário: `tests/modules/solver_solve_test.cpp` (cenários nomeados, harness scenario/check).
- Sub-lote A (TRG-03): ~8 goldens seção 2 acima. RED: sin(pi/2) não ≡ 1 hoje.
- Sub-lote B (mono-termo sin): 10 goldens tabela §3 linhas 1–4.
- Sub-lote C (cos/tan/período/afim): 8 goldens linhas 5–7.
- Sub-lote D (casos-gatilho): sin(k·L)=0 (DES-09, des-pina o pin de ausência do cross_domain
  SOMENTE se a família fechar com provas; senão mantém pin + reporta), pegadinhas
  racional-dependência e denominador-zero.
- Portões por sub-lote: ctest 100%, function_length --check, module_budget --check
  build-embed, embedded NO_EXCEPTIONS compila. Ciclo revisao-redundancia→mantenedor-docs
  serial por commit (regra de ouro git sempre do mantenedor).

## 6. Dependências duras registradas

- SOLV-D1 (fix-solvd1) landeado antes de tocar filtros de candidatos da F1/F2.
- D4 (otimizacao-tamanho: SYMMATH_STACK_BUDGET + medição) terra antes de INICIAR implementação.
- fix-s1-lote (EQU-001) — confirmado concluído no log (commits trig recentes); reconfirmar hash.
- DES-11 pendente: verificação numérica de famílias com π usa M-host ou pin de FORMA.