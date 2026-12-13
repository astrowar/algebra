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
| equivalence | — | — | — | — | — | — |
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


## 4. Mapas de cobertura por família de regra

## 5. Achados estáticos (Fase A: A1 solver, A2 equivalence, A3 calculus)

## 6. Não-testado / limites desta auditoria

- Portão `module_budget` não-verificável no worktree por CRLF (artefato checkout; não afeta matemática).
- Verificadores decidem substituição pontual/exata e contagem polinomial; identidade funcional de primitivas em pontos singulares isolados usa avaliação pontual (numeric-evidence quando transcendentais).

## 7. Follow-ups sugeridos (somente propostas)