# Complex_analysis — análise completa do suporte a números complexos (FRENTE D)

> Missão SymMath, frente D. Fonte primária de goldens: `C:/dev/algebra_old/COMPLEX_VALIDATION.md`
> (na RAIZ do repo old, não em docs/) e `C:/dev/algebra_old/INVERSE_TRIG_VALIDATION.md`
> (ramos/arcsin). Convenções do repositório atual: `docs/mission_rules.md`,
> `docs/test_conformance_plan.md` §1.8 (linha T-complex), §1.9 (linha I-ramos) e §2 item #9.
> Legenda de classificação: **[IMPLEMENTAR-AGORA]** = sound e barato, entra nesta missão;
> **[GAP-FORMAL-justificado]** = exige peça ausente maior ou decisão compartilhada, fica registrado.

## 1. O nó Complex existente

**Estado hoje.** `NodeType::Complex` existe desde sempre (`include/symmath/core/expression.hpp:43`
— "par [parte real, parte imaginaria], ambas REAIS"). Fábrica `complex_number(re, im)`
(`src/core/expression.cpp:236-241`) rejeita operandos nulos na construção (política D17 via
`push_operand`). Acessores defensivos `complex_real_part` / `complex_imaginary_part` /
`is_complex_number` devolvem ausência para não-Complex
(`src/core/expression.cpp:243-256`). Impressão em forma cartesiana legível `3+4i` / `3-4i` /
`4i`, colapsando para a parte real quando `im` é literal zero
(`src/core/format.cpp:102-124` — comentario cita D28 explicitamente). Ordenação: comparador
estrutural total trata Complex como nó sem payload próprio (`src/core/equivalence.cpp:184`);
ordenação matemática devolve `NotComparable` — correto, ℂ não tem ordem total compatível
(`src/core/equivalence.cpp:75-78`; old CMP/CX-09 confirma que `false` definido seria a resposta,
e `OrderResult::NotComparable` é estritamente melhor: distingue "não sei" de "mentir").

**O que seria sound.** Nada a corrigir: o nó está coerente com a decisão D28
(`docs/API.md:301` — forma resolvida; limite registrado: nada prova que as partes são reais,
isso pertence ao motor de provas D11/D15). Regra derivada adotada nesta missão: **confiar no
par informado por construção explícita** (mesma política de `complex_number`), nunca inferir
reciprocamente (ex.: `√(−x²)` NÃO vira `i·x` sem prova — linha T-refusa da conformidade §1.7).

**Custo.** Zero (já existe). **Classificação: sound hoje, sem ação.**

## 2. Quadráticas com disc < 0 já devolvem complex_number

**Estado hoje.** O núcleo real vive em `src/solver/solve_detail.cpp:94-107`
(`quadratic_roots`): discriminante negativo ⇒ par `complex_number(canon_rat_expr(re), ±imag)`
onde `imag` usa `constant("i")` direto quando o coeficiente vale 1 e
`make_mul({k, constant("i")})` caso contrário — convenção pinada aqui. Consumidor:
`src/solver/solve.cpp:108-113` (`low_degree_roots`) filtra raízes complexas quando
`domain == SolveDomain::Real` via `is_complex_number`; o domínio padrão das opções é
`SolveDomain::Complex` (`include/symmath/solver/solve.hpp`, `SolveOptions`).

**Coerência com solver-symbolic ↔ numeric.** O caminho numérico NÃO vê raízes complexas:
a grade de `src/numeric/roots.cpp` só detecta raízes reais (comentário em `roots.cpp:177`:
"o que a grade NÃO vê (raízes complexas, múltiplas pareadas) simplesmente fica" fora). Ou seja:
solve simbólico devolve `complex_number`, mas `bounded_roots`/varredura nunca testemunham essa
raiz numericamente — a validação cruzada de frente-C para pares complexos não tem onde pisar.
Isso é dependência declarada à frente-B (mensagem de coordenação enviada).

**O que seria sound.** Um verificador `|p(root)| ≈ 0` exigiria avaliar polinômio em ponto
complexo — bloqueado pelo ponto 5 (Numeric sem parte imaginária). Gancho disponível AGORA:
`complex_abs`/`complex_conjugate` desta missão permitem cheques exatos (`z·z̄ = |z|²` ∈ ℝ).

**Custo.** Alto (motor numérico complexo novo). **Classificação: [GAP-FORMAL-justificado]**
(gap D-complex-2; dono natural: numeric/B + solver/C, não algebra-D).

## 3. Transcendentes de argumento complexo (Euler, De Moivre, ramos)

**Estado hoje.** O motor de identidades (`src/internal/trig_identities.cpp`) opera em superfície
de nós Fn (`has_identity_surface`, linhas 500-506) e regras algébricas genéricas sobre expoentes
(`exp_power_rule` 488-496: `(e^u)^q → e^(q·u)` vale PARA qualquer `u`, inclusive formalmente
complexo). Mas a conversão de Euler `e^{ix} = cos x + i·sen x` NÃO existe: `trig_to_exp` /
`exp_to_trig` (`src/algebra/trigonometric.cpp`, camada pública) tratam apenas argumentos reais,
e nenhuma regra produz/consume o átomo `i` junto deFn. A linha T-complex da conformidade
(§1.8) registra exatamente isto: "relações complexas via i — exige Complex completo no núcleo;
hoje recusado". Na fonte old, as seções 8–10 (trig/hiperbólicas/exp-log de argumento complexo)
eram "DEFERRED (level B): honest refusal", e Parte V (branch cuts de log/√/potências
fracionárias/arg) estava adiada por dependência dos transcendentais complexos. Ramos de
arcsin (§1.9 I-ramos, fila item #7, `INVERSE_TRIG_VALIDATION.md`) são o análogo REAL do mesmo
problema de escolha de ramo — a política de branch cuts complexos e a de ramos das inversas
devem ser decididas JUNTAS (uma única política de ramo principal), logo não se adianta resolver
metade complexa isoladamente. Relação com D28: ramos exigem provar condições sobre partes
(re/im), o mesmo motor de provas que D28 declara ausente.

**O que seria sound.** Só com: (a) regra de identidade aware-de-`i` no motor (ou um segundo
normalizador em ℚ(i), ver ponto 6); (b) política de ramo principal documentada e aplicada em
log/potências fracionárias/arcsin simultaneamente; (c) prova de realidade das partes (D11/D15).

**Custo.** Alto (motor + decisão de política). **Classificação: [GAP-FORMAL-justificado]**
(gap D-complex-3; casa com fila §2 #7 e #9-parcial; formas elementares `e^{iθ}` NÃO foram
implementadas nesta missão justamente porque a factorização trig atual não suporta sem gambiarra).

## 4. Módulo / conjugado / argumento como operações novas

**Estado hoje.** Inexistentes. `FnKind::Abs` existe (`expression.hpp:64`) mas é refinado só sob
hipóteses de sinal em `simplify` (S03/S04 da conformidade); não há `Conjugate` nem `Arg` no
catálogo (`fn_kind_of`/`catalog_fn_names` em core-nodes, `nodes.cpp:118` lista os nomes).

**Decisão de superfície desta missão.** Não se toca no enum `FnKind` nem no catálogo: ele vive
em `include/symmath/core/expression.hpp` (header compartilhado que outras frentes podem editar
nesta mesma janela), e adicionar enumerador implica `fn_kind_of`, `catalog_fn_names`, formatador
e chave de átomo do poly_canon — mudança de assinatura/semântica além do mandate "só aditivo".
Em vez disso, duas **funções livres aditivas** em `include/symmath/algebra/complex.hpp`
(permitido explicitamente pela regra: "adicione declarações novas"):

- `complex_conjugate(z)`: redute quando `z` é literal real (⇒ `z`), Complex explícito
  (`(a,bi) ↦ (a,−bi)`), soma/produto/potência inteira com operandos redutíveis (distribuição
  — old CM04/CM05) ou a constante `i` (`i̅ = −i`). Fora desse alcance devolve AUSÊNCIA
  (`Expression()`), nunca palpite — sem representação de `conj` inerte na AST, devolver `z`
  seria mentira.
- `complex_abs(z)`: `|z| = √(re² + im²)` por definição (não precisa de prova extra além da
  confiança D28 de que as partes são reais). Componentes literais ⇒ valor EXATO quando
  `re²+im²` é quadrado perfeito (`|3+4i| = 5`, old CX-14/§7); caso contrário forma simbólica
  `sqrt(re² + im²)` (`|1+i| = √2`). Literal real ⇒ `|r|` racional exato.

**Argumento `arg(z)`**: fica de fora — exige a constante π conectada às identidades (mesmo
bloqueio do arccos(0)=π/2, gap T-gap da §1.9) + convensão de ramo (`(−1,1) ↦ 3π/4` vs
`−π/4` depende de corte; old CM08–CM10 "adiado: sem função arg"). Classificação:
**[GAP-FORMAL-justificado]** (gap D-complex-4).

**Impacto em fn_kind/catálogo.** Nenhum (decisão acima). **Custo.** ~1 arquivo do módulo
(algebra-trig-structural: 17.1 KiB usados de 200 KiB hoje — folga enorme).
**Classificação conjugado/módulo: [IMPLEMENTAR-AGORA]**.

## 5. Polar vs cartesiano: impressão e numeric path

**Estado hoje.** Impressão é puramente cartesiana (`format.cpp:102-124`); não há saída polar
(sem `arg`/π — ver ponto 4). O tipo aproximado `Numeric` (`include/symmath/core/numeric_value.hpp:23-53`)
carrega UM `double value_` — **não existe slot de parte imaginária**; `NodeType::Numeric`
(`expression.hpp:47`) também não. Raízes/aproximações complexas portanto não têm ilha numérica
possível hoje; isso é consistente com D29 (o aproximado é opt-in e exatomorfico no resto).

**O que seria sound.** Duas peças distintas: (a) impressão polar — decorre de `arg` (ponto 4),
decorrente, não prioritária; (b) `Numeric` complexo (campo imag aditivo OU nó `Complex` com
filhos `Numeric`) — mexeria em header público compartilhado + semanticamente toca D29 (política
do usuário registrada: "ilha opt-in"). Em alvo embarcado, memória de payload duplicado é custo
real (ponto 8).

**Custo.** Médio (API compartilhada + decisão D29). **Classificação: [GAP-FORMAL-justificado]**
(gap D-complex-5; decisão D-D29-c escala para o usuário).

## 6. Equivalência entre formas complexas (a+bi ≡ forma expandida)

**Estado hoje.** `equivalent()` prova por canonicalização polinomial REAL
(`src/core/equivalence.cpp:31-40`: diferença → `canon_polynomial` → zero). O normalizador NÃO
polynomializa Complex: `src/internal/poly_canon.cpp:7` lista Complex entre as formas fora do
domínio ("devolve std::nullopt — ausência honesta"). Pior: a constante `i` é tratada como
ÁTOMO OPACO — chave `"C#i@origem"` (`poly_canon.cpp:99-104`, `atom_key` 121-126) — logo o
normalizador NÃO conhece `i² = −1`: `equivalent((x+i)(x−i), x²+1)` devolve false e
`equivalent(i², −1)` também. Estruturalmente, `expr_equal` continua sendo prova (identidade),
e `structural_order` ordena Complex por filhos (`equivalence.cpp:184`).

**O que seria sound.** Dois caminhos independentes:
(a) **Nesta missão (canal próprio, sound e barato):** `complex_expand` deixa de ser stub e passa
a FECHAR aritmética literal: percurso pós-ordem de Add/Mul/Pow com operandos todos
redutíveis a `LitC = (re, im) ∈ ℚ×ℚ` (incluindo `constant("i") = (0,1)`), ciclo de potências de
`i` emergindo naturalmente da aritmética modular, divisão via racionalização
`(a+bi)/(c+di) = ((ac+bd)+(bc−ad)i)/(c²+d²)`, potência inteira por quadrados binários,
normalização `im = 0 ⇒ re` (REP01 — coerente com a regra `kComplexRealOnly` que o catálogo de
transform JÁ tem: `src/engine/rules.cpp:155-161` — o motor esperava o que `complex_expand` não
fazia; esta mudança remove uma INCONSISTÊNCIA entre subsistemas). Goldens cobertos: CA01–CA10,
CD03, CP01–CP07 (expoente inteiro), CS01, CS02, REP01–REP08, INT03, CM02/CM04/CM05 (vía
conjugado). Distribuição com símbolos (`(x+i)(x−i) = x²+1`, CS05/CS06) NÃO entra — exige (b).
(b) **Promover poly_canon a coeficientes em ℚ(i)** (chave de átomo com relação `i²=−1` ou
coeficientes `(p,q) ∈ ℚ×ℚ`): pesado, toca core-integrity/canonical-kernel (dono compartilhado, outras
frentes ativas) e mudaria `equivalent()` publicamente (contrato D01/D03). Fica como gap.

**Custo.** (a) baixo — só `src/algebra/complex.cpp` + declarações aditivas. (b) alto.
**Classificação: (a) [IMPLEMENTAR-AGORA]; (b) [GAP-FORMAL-justificado]** (gap D-complex-6).

## 7. Ordem / limites / domínio Real vs Complex nas hypotheses

**Estado hoje.** Ordem: `NotComparable` para qualquer envolvimento de Complex
(`equivalence.cpp:75-78`) — matematicamente correto e já coberto por teste de contrato.
`PredicateKind` (`include/symmath/core/assumptions.hpp:21`) tem Real/Integer/Positive/Nonzero/
Greater/Less/Equal — **não existe predicado Complex**; `real(x)` é o único predicado de domínio,
e ele é o que habilita regras condicionais (log(ab), log(exp x)=x sob real(x) etc., §1.9).
Limites: `DirectionKind::{Complex, Angle}` existem no enum
(`include/symmath/calculus/limit.hpp:27`) mas são só nome/diagnóstico
(`src/calculus/limit.cpp:79` devolve apenas o rótulo); limites approachando ponto complexo não
têm implementação. O caso clássico `sen(1/x)` em x→0 já é honesto no domínio real
(Bounded, sem valor fabricado — §1.11 L-honestos); sob domínio complexo o problema ANTERIOR
existe (oscilação), e a extensão de `lim` a directions complexas exigiria ε-δ em ℂ + ramos.

**Restrição de coerência observada:** `complex_expand(expr, assumptions)` recebe hipóteses de
variável REAL; como o fechamento desta missão só toca operandos literais (que não contêm as
variáveis hipotecadas), as hipóteses viajam sem efeito colateral — comportamento que o teste
existente do módulo já pinava ("hipoteses viajam sem efeito colateral") e que permanece verde.

**O que seria sound.** Predicado `complex_domain(x)` / tratamento de limites em direction
complexa: ambos dependem de peça maior (hypothesis engine + motor de provas D11/D15). Nada
barato isoladamente. **Classificação: [GAP-FORMAL-justificado]** (gaps D-complex-7/8; ordem
NotComparable permanece — acertado, não é gap).

## 8. Alvo embarcado: payload Complex no Node — custo em bytes

**Estado hoje.** `Node` NÃO tem campo nenhum reservado a Complex: o tipo usa `args[0]`/`args[1]`
(pares de filhos), exatamente como `Pow` usa 2 operandos. Custo medido e documentado:
`sizeof(Node) = 192 bytes` em x86-64 com estimativa formal em
`include/symmath/core/complexity.hpp:33-38` (`estimate_footprint` em `src/core/complexity.cpp`).
Um número complexo custa 1 nó Complex (192 B) + 2 filhos escalares (Rational cada: ~2 palavras
de vetor + sinal — dezenas de bytes). Nenhum byte novo foi adicionado a `Node` nesta missão:
conjugado/módulo/expand operam sobre a representação existente. Teto contratual por módulo:
200 KiB compilados (`tools/module_budget.sh`); algebra-trig-structural media 17.488 B antes
desta mudança — a adição cabe com folga de ~10x. Recurso: profundidade/orçamento do percurso ficam com
contadores locais determinísticos (mesma política de `CanonBudget` do poly_canon).

**Classificação: sound, sem ação** (restrições de recursos atendidas por construção).

---

## Resumo executivo

O sistema já tem um nó Complex **estruturalmente completo e coerente** (construção, partes,
impressão `3+4i`, colapso `im=0`, NotComparable, regra de transform `kComplexRealOnly`), usado
pelo solver em quadráticas com disc<0. Os três buracos estruturais são: **(1)** `complex_expand`
era stub — agora fecha aritmética complexa LITERAL (somente operandos explícitos em ℚ(i) com
partes racionais), incluindo o ciclo de potências de `i` e normalização `3+0i → 3`, removendo a
inconsistência com o catálogo de transforms; **(2)** não há funções de conjugado/módulo — agora
existem como `complex_conjugate`/`complex_abs` aditivas em `complex.hpp`, exatas quando as
partes são racionais; **(3)** `equivalent()`/poly_canon não conhecem `i² = −1` (átomo opaco) —
GAP pesado com dono compartilhado, não implementado. Todo o restante (transcendentais de
argumento complexo, Euler `e^{iθ}`, `arg`, ramos de log/arcsin, Numeric com imag, limites em
direction complexa, parser de literal complexo) é GAP-FORMAL com justificativa: depende de D28
(prova de realidade), de política de ramos (casa com fila #7/inversas) ou de decisões D29/D15 do
usuário. Custo embarcado: zero bytes novos no Node; módulo dentro do teto 200 KiB com folga.

## Gaps consolidados (IDs D-complexos)

| ID | Gap | Evidência | classificado | Dono provável |
| --- | --- | --- | --- | --- |
| D-complex-1 | Sem prova de que as partes de `complex_number` são reais (confiança por construção) | expression.hpp:134-137; API.md D28 | GAP-FORMAL | motor de provas D11/D15 |
| D-complex-2 | Caminho NUMÉRICO de raízes complexas (solve devolve complex_number; grade numérica cega) | roots.cpp:177; solve_detail.cpp:94-107 | GAP-FORMAL | numeric-B + solver-C |
| D-complex-3 | Transcendentais/euler/De Moivre/ramos de argumento complexo | trig_identities.cpp:500-506; conformance §1.8 T-complex; old §§8-10 | GAP-FORMAL | decisão conjunta com fila #7 (I-ramos) |
| D-complex-4 | `arg(z)` (e impressão polar) | old §7 CM08-10 "adiado"; bloqueado por π+ramos | GAP-FORMAL | junto de D-complex-3 |
| D-complex-5 | Ilha aproximada complexa (`Numeric` sem imag) | numeric_value.hpp:23-53 | GAP-FORMAL | decisão D29 (usuário) |
| D-complex-6 | `equivalent()` não prova identidades em ℚ(i) (`i²=−1` desconhecido; `(x+i)(x−i)≢x²+1`) | poly_canon.cpp:7,99-104 | GAP-FORMAL (mitigado pelo canal complex_expand p/ literais) | core-integrity/canonical-kernel (compartilhado) |
| D-complex-7 | Limite em direction Complex/Angle só nominal | limit.hpp:27; limit.cpp:79 | GAP-FORMAL | calculus (não-D) |
| D-complex-8 | Sem predicado de domínio Complex em Assumptions | assumptions.hpp:21 | GAP-FORMAL | core-context |
| D-complex-9 | Parser sem literal complexo (`3+2i` não parseia) | old Parte IX (decisão nível A) | GAP-FORMAL | borda/parser (decisão usuário) |

## Decisões que escapam para o usuário

> **STATUS (higiene documental):** estas perguntas JÁ FORAM DECIDIDAS pelo usuário —
> 1. D-ℚ(i) → **DEC-02=A** (átomo `i` opaco; ℚ(i)-com-símbolo POR-DESIGN até requisito no
>    dispositivo; reabrir via DEC-02=B — `docs/decisiones.md`).
> 2. D29-c (slot imag em Numeric) → **DEC-07=B agora, C depois** (conversor honesto na fase B;
>    option opt-in só após avaliação com guardas ESP32).
> 3. Superfície conjugado/módulo → funções livres Mantidas (blast-radius mínimo); fusão em FnKind
>    não feita, sem demanda registrada.
> Política de ramos única → **DEC-04=B** (hipóteses de intervalo + BranchLimited; TRG-02 entregue
> em `16a3444`). O texto abaixo permanece como contexto histórico da época da análise.

1. **D-ℚ(i):** promover `equivalent()`/poly_canon a coeficientes em ℚ(i) (resolve D-complex-6 de
   ponta)? Toca core compartilhado e o contrato D01/D03 de `equivalent()`.
2. **D29-c:** permitir `Numeric` complexo (slot imag aditivo)? Custo de payload no alvo
   embarcado vs cobertura de validação numérica de raízes complexas (D-complex-2/5).
3. **Superfície conjugado/módulo:** manter funções livres (`complex.hpp`) ou fundir no catálogo
   `FnKind` depois (exige tocar expression.hpp + catalog + format + poly_canon atom_key
   coordenadamente)? Esta missão optou pelas funções livres (blast-radius mínimo).
4. **Política de ramos única** (log/arcsin/potências fracionárias reais E complexas juntas,
   casa com fila #7): decidir antes de implementar D-complex-3/4.