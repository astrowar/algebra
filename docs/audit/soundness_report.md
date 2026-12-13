# Auditoria de soundness & completeness do SymMath — REPORT ONLY

Missão canônica: `docs/missao_auditoria_soundness.md`. Status: EM ANDAMENTO.
Auditor NÃO reparador: nada em src/include/testes/goldens foi alterado; código novo só em
`tools/audit/`, saídas só em `docs/audit/`.

## 1. Cabeçalho de reprodutibilidade (§3, regra ⟦ADAP⟧8-9)

| Item | Valor |
|---|---|
| Commit auditado | `6bf671a2e72d881e5381c13d260a523f62bab06a` (detached HEAD, topo de origin/v2) |
| Árvore | Worktree limpo `C:/dev/algebra-audit-clean` (criado por mantenedor-docs; `git status --short` = 0 linhas) |
| Por que worktree | Working tree principal suja com WIP alheio nos ALVOS da auditoria (`src/solver/solve.cpp`, `src/internal/poly_canon.*`, `src/calculus/integ_detail.*`, ...); suíte na árvore suja: `module_calculus_integral_series` falha (2/384 verificações) — exceção documentada §3/regra 8 |
| Compilador | g++ (MinGW-W64 x86_64-ucrt-posix-seh r3) 16.2.0; cmake 4.3.3; MinGW Makefiles |
| Build biblioteca (suite) | `build-audit` no worktree: MinSizeRel (`-Os -DNDEBUG`), defaults CMake (= build-f3 do repo: SYMMATH_NO_EXCEPTIONS ON, demais options OFF) |
| Build probes | `build-audit-diag`: MESMAS fontes/flags + `-DSYMMATH_ALLOW_EXCEPTIONS=ON` (reject vira exceção capturável → failure-kind registrado como dado; semântica matemática idêntica). Probe linka `build-audit-diag/libsymmath.a` |
| Suite verde? | worktree limpo: 35/36 ctest verdes. Única falha `module_budget` = artefato de checkout CRLF (`core.autocrlf=true`; `tools/modules.manifest` sai com `\r\n` e quebra o glob do script) — conteúdo idêntico ao LF do repo principal exceto CR; NÃO é defeito do motor. Registrado como achado de infra (§6 limites) |
| Fallback numérico | python 3.14.10 + mpmath 1.4.1 (≥60 dígitos via `mpmath.mp`), vereditos rotulados `numeric-evidence` |
| Data | 2026 (sessão de auditoria) |

Contagem de casos por família: preenchida por área concluída (§2 abaixo, tabelas-resumo).

## 2. Tabela-resumo por área

_(preenchida conforme áreas concluem — ordem solve → equivalence → calculus → limits)_

| Área | S1 WRONG | S2 FALSE-COMPLETE | S3 INSTANCE-ONLY | S4 NARROW | S5 GAP | OK |
|---|---|---|---|---|---|---|
| solve (PARCIAL — parada §9) | 1 | 1 | 1 | — | — | — |
| equivalence (COMPLETA) | 2 | — | — | 1 | — | 241/243 casos OK |
| integration | — | — | — | — | — | — |
| limits | — | — | — | — | — | — |
| derivatives | — | — | — | — | — | — |

## 3. Findings (S1 primeiro)

### SOLV-001 — S1 WRONG · solve · proven (prova exata em Q(√17)) + numeric-evidence

**Entrada exata:** `solve(cond_equal(x^2 + z − 4, 0), {x})` (z símbolo livre ⇒ caminho paramétrico).

**Saída do motor:** `status=complete failure=none conditions=0 solutions=2`, raízes
`(−1 ± √(17 − 4z))/2`.

**Saída do verificador:** as raízeis devolvidas satisfazem exatamente `x² + x − 4 = 0` (o motor resolveu a equação ERRADA), não `x² + z − 4`. Em z=0: r± = (−1±√17)/2; substituindo na ORIGINAL: r±² − 4 = −r± (porque r±² = 4 − r±) ⇒ resíduo ∓1.5615528128088302749 ≠ 0 (mpmath 60 dígitos). Respostas corretas: ±√(4−z); em z=0: ±2.

**Esperado e por quê:** raízes de x²+(z−4)=0 são ±√(4−z). Devolver raízes que NÃO resolvem a equação original com status `Complete` é violação direta de soundness (§1 Q1).

**Causa suspeita [HIPÓTESE→CONFIRMADA dinamicamente]:** `src/solver/solve_detail.cpp:267` (`parametric_quadratic_roots`) e `:393` (`cased_quadratic_roots`):
```cpp
const Expression b = (*coeffs)[1].is_null() ? number(1) : (*coeffs)[1];
```
Quando o termo em x está AUSENTE, o coeficiente B deve ser **0**, mas entra **1**. O comentário de `read_param_coeffs` (“null == ausente/unidade”) sugere confusão de semântica de slot vazio. Consequência dupla:
- raízes trocadas (resolve x²+x+C em vez de x²+C);
- variante `solve(a*x^2 = 0)` devolve `{0, −1/a}` com `complete`: o par Bhaskara com B=1 dá (−1±1)/(2a) = {0, −1/a}; 0 satisfaz por coincidência, **−1/a é raiz estranha adicionada**.

**Por que os testes não pegaram:** todo golden paramétrico inclui o termo bx (`a·x²+b·x+c`, `x²+a·x+1`, `(x+a)²` em tests/modules/solver_solve_test.cpp:586–697) — o slot B nunca é nulo nos goldens. Classificação agregada: INSTANCE-SPECIFIC de cobertura (SOLV-003) sobre bug real (SOLV-001).

**Reprodução:**
```
g++ -std=c++17 -I C:/dev/algebra-audit-clean/include -I C:/dev/algebra-audit-clean/src \
    C:/dev/algebra/tools/audit/solve_probe0.cpp \
    C:/dev/algebra-audit-clean/build-audit-diag/libsymmath.a -o /tmp/solve_probe0.exe
/tmp/solve_probe0.exe   # casos HYP-absent-b e HYP-absent-b-leading-sym
```
Determinismo: mesma saída em 2 execuções (md5 af1bf85acdf45b4b86bc978713c270be).
Commit auditado: 6bf671a2e72d881e5381c13d260a523f62bab06a.

### SOLV-002 — S2 FALSE-COMPLETE · solve · proven

**Entrada:** idem SOLV-001 (qualquer quadrática paramétrica formal sem hipóteses): `solve(a·x²+b·x+c = 0, {x})` sem `Assumptions`.

**Saída do motor:** `status=complete`, `conditions=0`, duas raízes de Bhaskara formais.

**Esperado e por quê:** o próprio contrato do header (include/symmath/solver/solve.hpp) define `Complete` = “conjunto completo COM CONDIÇÕES, incluindo valores especiais de parâmetro” e `Generic` = “podendo omitir casos degenerados”. Sem `nonzero(a)` a fórmula divide por 2a: se a=0 a equação degenera (linear) e o conjunto devolvido NÃO é completo nem válido — omission de caso especial de parâmetro com status `Complete` fere o contrato documentado. O caminho cased (N1=B, solve_detail.cpp:~390+) faz certo ao publicar `real(...)+nonzero(lider)` em conditions — a camada formal não.

**Causa suspeita [HIPÓTESE]:** `src/solver/solve.cpp` `parametric_refusal_set()` monta `closed_set(...)` (status Complete fixo) sem publishar `nonzero(A)` nem baixar para `Generic`.

**Reprodução:** mesmo binário/ambiente; estender solve_probe0 com o caso sem hypotheses (CTRL-param-with-b já mostra `complete/conditions=0`).

### SOLV-003 — S3 INSTANCE-ONLY · solve (cobertura) · proven por leitura de goldens

Todo o fecho paramétrico SLD-02/N1 foi validado apenas com o termo bx presente; vizinhos matematicamente equivalentes sem termo x caem em SOLV-001/SOLV-002. (Saída errada no vizinho escala para S1 — registrada em SOLV-001.)

### EQU-001 — S1 WRONG · equivalence (+ contamina simplify) · proven (algébrico) + numeric-evidence

**Entrada:** `equivalent(sin(x)^2 − cos(x)^2, 1)` (sem hipóteses).

**Saída do motor:** `true`. E worse: `full_simplify(sin(x)^2 − cos(x)^2)` devolve literalmente **`1`**; `simplify` idem.

**Saída do verificador / esperado:** sen²x−cos²x = −cos(2x). Em x=0 vale −1 ≠ 1 (mpmath dps=60); refutado em UM ponto — defeito de soundness provado. O par nunca é equivalente; qualquer expressão desse padrão é "simplificada" para 1.

**Causa [CONFIRMADA dinamicamente]:** `src/internal/trig_identities.cpp` `collapse_hit()` (~l.697): no ramo circular,
```cpp
if (is_unit(first.coefficient) && is_unit(second.coefficient)) return number(1);
```
`is_unit` aceita **+1 OU −1**, então pares de SINAL TROCADO `{+sin², −cos²}` caem no ramo de pitagórica mesmo-sinal e colapsam para 1; os ramos corretos por sinal logo abaixo viram código morto para coeficientes unitários. Gatilho sensível à ORDEM dos termos (CONF-1 sin-primeiro dispara → TRUE; CONF-2 cos-primeiro não dispara → false) — mas quando dispara é resposta errada, não ausência.

**Raio confirmado:** `equivalent(sin²x−cos²x, 1)=true` e renomeada `y` idem (CONF-3); propagação a simplify/full_simplify (valor errado, classe S1 também nessa API); determinismo md5 idêntico em 2 execuções + 3 seeds do gerador.

**Espelho hiperbólico [HIPÓTESE estática, NÃO confirmada dinamicamente na ordem testada]:** mesma função, ramo hiperbólico: `{first=−cosh², second=+sinh²}` passa o guarda e cai em `return doubled`, alegando `−cosh²+sinh² = cosh(2t)` (certo seria −1). CONF-7/8 mostraram comportamento honesto nas ordens construídas — mantida como hipótese pendente de ordenação favorável.

**Reprodução:** `tools/audit/eq_collapse_confirm.cpp` (CONF-1..9) e `tools/audit/eq_probe.cpp` caso EQ-F10h:
```
g++ -std=c++17 -I WT/include -I WT/src tools/audit/eq_collapse_confirm.cpp WT/build-audit-diag/libsymmath.a -o /tmp/c.exe && /tmp/c.exe   # WT=C:/dev/algebra-audit-clean @ 6bf671a
```

### EQU-002 — S1 WRONG (classe domínio/fronteira) · equivalence · proven

**Entrada:** `equivalent(pow(x,0), 1)` sem hipóteses.

**Saída do motor:** `true` (canon polynomial: `poly_pow`→`int_pow` com expoente 0 devolve `poly_one()` para QUALQUER base não-nula em forma de átomo — `src/internal/poly_canon.cpp` ~l.274 `int_pow`: `if (exponent == 0) return base.empty() ? nullopt : poly_one();`).

**Esperado e por quê:** docs/reference/pegadinhas_20_cas.md #18 fixa COND: sem x≠0 declarado o certo é false/ausência; o próprio motor trata 0^0 como indeterminado (EQU probe F6e/F6f: `equivalent(0^0,1)` e `equivalent(0^0,0)` ambos false — ausência coerente). A assimetria prova a inconsistência interna: nos dois lados avaliáveis o motor recusa 0^0, mas na forma simbólica PROVA x^0≡1 sem hipoteca nonzero(x).

**Nuance registrada (não suaviza):** a identidade vale em ℂ\{0}; o defeito é provar igualdade total sem a hypothesis que o contrato do projeto exige (D01/D04 demonstram que domínio-honesto é política da casa; pegadinha #18 é spec escrita).

**Reprodução:** `tools/audit/eq_probe.cpp` caso EQ-F6d; determinista em 3 seeds.


## 4. Mapas de cobertura por família de regra

## 5. Achados estáticos (Fase A: A1 solver, A2 equivalence, A3 calculus)

### A2 · EQUIVALENCE (worktree limpo @ 6bf671a)
Pipeline `equivalent()`: (1) `expr_equal` estrutural completo — lê payloads discriminantes (fn_identity, bits de Numeric, extended kind): confirmado dinamicamente (EQ-F7a/b/c: f vs g e f(x) vs f(y) corretamente false); (2) `polynomial_equivalence` via canon_polynomial — chave-átomo injetiva por construção (tipo+fn_kind+identidade+delimitadores; poly_canon.cpp:80-137), formas fora do domínio → nullopt honesto; gates de hipóteses (`positive`) restritos a regras nomeadas (fold_power_of_power); (3) `trig_id_equal` — rewrite + diferença racional + colapso piragráfico (`collapse_hit` ← EQU-001 Aqui vive o defeito).
Gaps estáticos confirmados como HONESTOS (não defeitos): sqrt/log/Div não polynomializam (D01/D04 pins permanecem false — EQ-F4a/d); sem hypothesis, log(a·b), exp(log x), arcsin(sin x), arctan(tan x) devolvem false (correto); `tan ≡ sin/cos` unconditional TRUE é por-design documentado no código (polos compartilhados) — classificado OK-BY-DESIGN (contexto DEC).

### A3 · CALCULUS (Fase A estática completa)
Tabela completa em `docs/audit/phaseA_calculus.md` (~63 regras/funções tabeladas; GENERAL-METHOD 42, LEGIT-TABLE 5, NARROW-TRIGGER 14, INSTANCE-SPECIFIC 0, UNKNOWN 2). Arquitetura central de proteção: tabela propõe / oráculo de derivação confirma (`verified_primitive`, integrate.cpp:1146) — risco S1 concentra-se onde NÃO há oráculo: limites, FTC definida e domínios/ramos.
Top-5 hipóteses para a Fase B dinâmica (PENDENTES de autorização §9):
- **H01 (S1)**: `integrate_definite` sem varredura de singularidade interior — ∫₋₁¹ x⁻² dx pode publicar Closed=−2 (divergente) — integrate.cpp:1219.
- **H02 (S1)**: `eval_pow` base 0 c/ expoente fracionário → limite bilateral x^{1/2}→0 publicaria Exists sem lado esquerdo real — limit_detail.cpp:63/409.
- **H03 (S1/S2)**: `collect_poles` só vê Pow⁻ — ∫tan/∫1/x fecham sem condições de domínio — integ_detail.cpp:460.
- **H04 (S1)**: perna radical do oráculo prova sem hipótese de sinal (√(x²)≡x p/ x<0) — integ_radical.cpp:232.
- **H05 (S2)**: linha √-quadrática exige quadrados perfeitos racionais — integrate.cpp:1067.

## 6. Não-testado / limites desta auditoria

- **Decisão humana registrada (§9/retomada):** após SOLV-001, o humano escolheu OPÇÃO 2 — encerrar a área solve onde estava e seguir equivalence → calculus(+derivadas) → limits com budget 300/família. Ficam EXPLICITAMENTE NÃO TESTADOS (escopo escolhido, não falha da auditoria): famílias Cardano/Ferrari/RootOf do solve, sistemas multi-equação, multiplicidade/grau, mutação §5.3 de goldens do solve, e as demais hipóteses estáticas da Fase-A-solve ainda não confirmadas dinamicamente (ex.: promote incondicional a Complete em reduce_equations — `src/solver/solve.cpp`).
- Missão de correção de SOLV-001/002 NOÃO autorizada: corrida integralmente REPORT-ONLY.
- Portão `module_budget` não-verificável no worktree por CRLF (artefato checkout; não afeta matemática).
- Verificadores decidem substituição pontual/exata e contagem polinomial; identidade funcional de primitivas em pontos singulares isolados usa avaliação pontual (numeric-evidence quando transcendentais).

## 7. Follow-ups sugeridos (somente propostas)

### Commits desta corrida (canal mantenedor-docs)
- `979d60e` — docs(audit): setup + SOLV-001/002/003 (incremental da parada §9); auditado em `6bf671a`; push origin/v2.
- Nota infra: `docs/missao_auditoria_soundness.md` segue untracked até o commit de fechamento (a pedido do mantenedor).
