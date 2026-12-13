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
| calculus (COMPLETA) | 1 | 1* | — | — | 11 ausências mapeadas | 185+ verificados; *CAL-002 classe fronteira/ramo |
| limits (COMPLETA) | 0 | 0 | — | — | ~15 famílias Unknown mapeadas | 25 casos: todos Exists corretos (incl. flip de sinal em −∞) |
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

### EQU-002 — [RECLASSIFICADO por revisão humana → DEC-09=A decidido (f9c93fe): x^0≡1 exige nonzero(x); comportamento atual VIOLA a política escolhida — correção pendente de lote] · equivalence · proven

**Entrada:** `equivalent(pow(x,0), 1)` sem hipóteses.

**Saída do motor:** `true` (canon polynomial: `poly_pow`→`int_pow` com expoente 0 devolve `poly_one()` para QUALQUER base não-nula em forma de átomo — `src/internal/poly_canon.cpp` ~l.274 `int_pow`: `if (exponent == 0) return base.empty() ? nullopt : poly_one();`).

**Esperado e por quê:** docs/reference/pegadinhas_20_cas.md #18 fixa COND: sem x≠0 declarado o certo é false/ausência; o próprio motor trata 0^0 como indeterminado (EQU probe F6e/F6f: `equivalent(0^0,1)` e `equivalent(0^0,0)` ambos false — ausência coerente). A assimetria prova a inconsistência interna: nos dois lados avaliáveis o motor recusa 0^0, mas na forma simbólica PROVA x^0≡1 sem hipoteca nonzero(x).

**Nuance registrada (não suaviza):** a identidade vale em ℂ\{0}; o defeito é provar igualdade total sem a hypothesis que o contrato do projeto exige (D01/D04 demonstram que domínio-honesto é política da casa; pegadinha #18 é spec escrita).

**Reprodução:** `tools/audit/eq_probe.cpp` caso EQ-F6d; determinista em 3 seeds.

### CAL-001 — S1 WRONG · calculus (integrate_definite) · proven (álgebra) + numeric-evidence

**Entrada:** `integrate_definite(x^-2, x∈[-1,1])` (e variantes).

**Saída do motor:** `status=Closed`, valor **−2** (e `x^-4 → −2/3`, `x^-3 → 0` em [-1,1]).

**Esperado e por quê:** todas divergem (polo não-integrável em x=0 interior); F(b)−F(a) dobra finite sobre polo. O enum já possui `Divergent` e `PrincipalValueOnly` — não usados aqui. Verificador independente: varredura de singularidade interior detecta polo em 0; controles limpos corretos (`x²` em [-1,2]=3, `x^-2` em [1,2]=1/2 — quadratura numeric-evidence).

**Causa [CONFIRMADA]:** `src/calculus/integrate.cpp:1219` (`integrate_definite`) — FTC pura via eval_at sem scan de singularidade INTERIOR (hipótese H01 da Fase A confirmada). Odd-pole via Mul-não-dobrável cai em ausência honesta ((2x+3)/(x−1)² unevaluated), mas potências puras de base x dobram exato e publicam Closed.

**Reprodução:** `tools/audit/calc_probe.cpp` família H01-ftc-interior-pole + `tools/audit/verify_calculus.py` (--selftest valida o verificador).

### CAL-002 — [RECLASSIFICADO por revisão humana → DEC-10=C decidido (f9c93fe): KnownLimitation temporário documentado até DEC-04 fechar; opção A (checar domínio lateral) agendada depois com golden-pin da convenção] · calculus (limit) · proven

**Entrada:** `limit(sqrt(x), x→0, TwoSided)` e `Direction::FromBelow`.

**Saída do motor:** `Exists 0` em ambos, **conditions vazias**. Sequências independentes: lado esquerdo indefinido em ℝ (undef em toda a sequência ε→0⁻); lado direito → 0 ✓.

**Esperado e por quê:** em ℝ o limite bilateral de √x em 0 não existe (lado esquerdo fora do domínio); contrato honesty da casa (pegadinhas #15/#11, DEC-04) exige unilateralidade ou condição. Sob ramo complexo principal o 0 seria defensável, mas o motor não declara essa convenção no resultado.

**Causa [CONFIRMADA]:** `src/calculus/limit_detail.cpp:63` (`eval_pow`: 0^{fracionário positivo} = 0 independentemente da direção) consumida pela rota de continuidade (:409 ff) — hipótese H02 confirmada. Nota de convenção: `pow(x, 2/3)` bilateral → Exists 0 é legítimo sob raiz real ímpar (não defeito; ambiguidade de convenção registrada).

**Controles corretos (H10 confirmado):** 1/x ±∞ laterais certos, two-sided DNE; 1/x² two-sided +∞; cancelamentos removíveis (x²−1)/(x−1) → 1@0 e 2@1; x/(x²−1)@1 pole ímpar lateral/two-sided certos; abs(x)/x two-sided → Unknown (honesto; Poderia ser DoesNotExist — nota S5).

### CAL-003 — [RECLASSIFICADO por revisão humana → DEC-11=A decidido (f9c93fe): publicar condições de polos por argumento-de-função (não lista de funções) — defeito confirmado a corrigir em lote] · calculus (oráculo/integ_detail) · proven

**Entrada:** `integrate(tan(x), x, AntiderivativeDomain::Real)`.

**Saída do motor:** `Closed −log(cos x)` com **conditions VAZIAS**.

**Inconsistência decisiva:** irmãos com polo explícito RECEBEM condição — `1/x → log(x)+nonzero(x)`, `1/(x−2) → nonzero(x−2)`, `(x−1)⁻² → nonzero(x−1)`. Polos dentro de Fn (cos x de tan) não são coletados.

**Esperado e por quê:** −log(cos x) só é primitiva real onde cos x≠0 (e >0 para log real); publicar Closed no domínio Real sem qualquer condition viola o canal de domínio que a própria biblioteca usa nos casos Pow⁻¹. Severidade final (S2 vs convenção documentada) fica para triagem humana — evidência reportada crua.

**Causa [CONFIRMADA]:** `src/calculus/integ_detail.cpp:460` (`collect_poles` visita SOMENTE nós Pow⁻) — hipótese H03 parcialmente confirmada (canal existe e funciona; cobertura incompleta).

### H04 REFUTADO (registrado como negATIVO)
`integrate(x·(x²)^{-1/2})` → `(x²)^{1/2}` (=|x|) com condition nonzero(x) — correto inclusive em pontos negativos (verificado); `integrate(sqrt(x²))` → ausência honesta (não fabricou x²/2). A perna radical do oráculo NÃO produziu valor errado nas instâncias testadas; limitação: só uma família radical adversarial testada (§6).

### Mapas de ausência honesta (S5/informacional, §5.2/§6)
H05: √(2x²+1), √(3−x²) ausentes (líder não-quadrado-perfeito); √(x²+2) RESOLVIDO e verificado. H06: 1/(1+2x²) ausente (gate √(B/A)); 1/(1−x²) resolvido via parciais COM condições corretas; (x+1)/(x²+1) resolvido. H07: parciais all-or-nothing confirmado ((x−1)(x²+x+1) ausente; produto linear completo resolvido). Definida ∫₀¹√x dx unevaluated虽 a indefinida fecha (gap de completude menor). d|2x| → null (cadeia/abs narrow trigger, diff_detail.cpp:178).

### Área LIMITS — resultado: SEM DEFEITOS S1/S2/S3

25 casos (§5.2: laterais ímpar/par, oscilatório, funções chatas exp(−1/x²)/xⁿ, indeterminadas 0·∞/1^∞/0^0/xˣ, infinitos com flip de sinal, removíveis, expoentes paramétricos):
- Todos os `Exists` publicados estão CORRETOS: (3x+1)/(x−2)@+∞=3; (x²+1)/x@+∞=+∞ e @−∞=**−∞** (flip correto); x²/x@+∞=+∞; 1/(x−3) laterais ±∞; (x²−9)/(x−3)@3=6; polinômio@2=5.
- `Bounded` para sin(1/x): claim sempre-seguro (portão exige topo Fn Sin/Cos; |sen|≤1 sempre). Produto (1/x)·cos(1/x) NÃO dispara o portão (fica Unknown) — sem over-claim.
- Tudo o resto (arctan(1/x) laterais, sinc, chatas, indeterminadas, paramétricos, sqrt(x²+x)@−∞) → `Unknown` honesto = S5/compleitude, nunca palpite (regra 4 da casa respeitada).

### LIM-DOC-001 — S5 (doc/API) · limits
`include/symmath/calculus/limit.hpp:44` documenta "Expression() para limites no infinito", mas `apply_point` (limit.cpp:63) exige alvo nó **Extended** (`positive_infinity()`/`negative_infinity()`); alvo nulo cai em Unknown silencioso. Inconsistência documentação×implementação (nenhum valor errado publicado; risco é usage-confusion). Proposta: corrigir comentário ou aceitar Expression() como +∞ — decisão humana.

## RETOMADA PARCIAL (decisão do usuário pós-relatório)

### (1b) Repetição dos S1 sob -O0 · resultado: VERDETOS IDÊNTICOS, nenhum assert/UB pega antes do valor errado
Toolchain MinGW UCRT 16.2 **não possui runtime ASan/UBSan** (`-lasan`/`-lubsan` inexistentes; apenas headers de plugin) — sanitizadores indisponíveis documentados. Fallback executado: biblioteca recompilada manual (71 TU) em `6bf671a` com `-O0 -g -D_GLIBCXX_ASSERTIONS` (worktree ../algebra-audit-o0), probes linkados com os mesmos flags:

| Achado | -Os/-DNDEBUG (original) | -O0 -g +_GLIBCXX_ASSERTIONS | Assert/UB pegou antes? |
|---|---|---|---|
| EQU-001 (CONF suite) | TRUE / simplify=1 | idêntico | NÃO (stderr limpo) |
| EQU-002 (EQ-F6d) | true | true | NÃO |
| CAL-001 (H01 ×3) | Closed −2/−2⁄3/0 | idêntico | NÃO |
| CAL-002 (H02 sqrt) | Exists 0 bilateral/below | idêntico | NÃO |
| SOLV-001 (controle fixed-verified @ f40f496) | raízes erradas (original) | ±√(4−z) corretas + condition nonzero no caso lídr-simbólico | n/a — **fixed-verified** |
Conclusão: os cinco S1 são DEFEITOS LÓGICOS determinísticos (ramo errado de regra), não UB/memória — robustos entre níveis de otimização. Observação para o item (2): no build fixed, `solve(a·x²+b·x+c)` ainda sai `complete/conditions=0` enquanto o caso lídr-símbolo ganhou condition — verificar alcance do fix SOLV-002 na retomada da área solve.

### (1c) EQU-HYP-001: PROMOIDO a S1 CONFIRMADO (pré-correção) · proven
`tools/audit/eq_hyp_confirm.cpp` (build -O0 @6bf671a, rótulo PRÉ-CORREÇÃO): `flatten_add` não reordena (canon_flatten puro), logo a ordem de átomos é controlável pela construção — exatamente como o modelo estático previa:
- **HYP-1:** `equivalent(−cosh²t + sinh²t, cosh(2t))` = **TRUE** (defeito: certo é −1; ramos dead-code por sinal confirmados também no hiperbólico);
- **HYP-2:** a MESMA expressão ≡ −1 também é provada (caminho legítimo pythagorean) → o motor prova X≡−1 E X≡cosh(2t) simultaneamente (contradição transitiva interna — evidência adicional de unsoundness);
- HYP-4: embrulhar com termo extra `w` EVITA o gatilho (ordem muda) — gatilho segue ordem-dependente;
- CONTROLE circular reproduz o modelo (sin-primeiro dispara, cos-primeiro não).
Severidade: S1 (same-root-cause de EQU-001, ramo hiperbólico de `collapse_hit`). Correção proposta no §7 item 1 cobre ambos os ramos.

### FIXED-VERIFIED pós-correção (liberação parcial do usuário)
Replay read-only contra `7f74405` (fix(trig): regressões EQU-001/EQU-HYP, snapshot via git archive + rebuild -O0):
- **EQU-001 FIXED:** CONF-1/CONF-3 → false; CTRL-1 → false; `full_simplify(sin²−cos²)` = **−cos(2x)** (forma canônica correta — caso ângulo-duplo também coberto).
- **EQU-HYP-001 FIXED:** HYP-1 → false; claims legítimos preservados (HYP-2 ≡−1 TRUE, HYP-3 ≡1 TRUE); HYP-4 segue false.
- **Sweep de regressão equivalence (243 casos, seed 12345):** defects 2→**1**, gaps 0, ok 242 — único restante EQ-F6d (`x^0≡1`), correto para este lote: a política DEC-09=A tem correção própria pendente. Nenhuma regressão introduzida pela correção trig.
- PENDENTE (fora deste lote, por design): CAL-001 (fix(calc) segundo commit), DEC-09 implementada (EQU-002), DEC-11 implementada (CAL-003); CAL-002 é KnownLimitation temporário (DEC-10=C).

## RETOMADA ITEM (2) — área SOLVE profunda no HEAD corrigido d980b5c

Método: `tools/audit/solve_deep_probe.cpp` (SE1–SE5, 36 casos) contra build -O0 -g -D_GLIBCXX_ASSERTIONS do worktree limpo ../algebra-audit2 @ d980b5c; verificador independente NOVO `tools/audit/verify_solve.py` (normalizador polinomial próprio + oráculo mp.polyroots dps=60 com avaliação complexa plena + Gauss exato Fractions para sistemas; --selftest exercita raiz estranha/perdida/SM-1 sabidamente erradas). Triagem regra-6: três bugs do PRÓPRIO verificador (avaliador de forms simbolicas nos ramos im; ponto complexo do resíduo; dispatch de sistemas) foram corrigidos antes de qualquer verdicto — após correção, zero falsos positivos.

### Resultado oficial SE1–SE5 (36 casos): 26 OK · 8 OK-absent-honest · 1 OK-by-design · 1 DEFECT-S2
- **SE1 raízes ESTRANHAS (6/6):** sqrt/abs/log/racionais-com-denominador/exp → todos `NotSupported` honesto; o solver NÃO executa transformações que adicionariam raízes (escopo documentado) → nenhuma superfície de raiz estranha neste HEAD.
- **SE2 raízes PERDIDAS:** x²=3x → {0,3} completo (raiz 0 presente ✓); fator compartilhado x(x−2)(x−5)=x(x−2) → {0,2,6} ✓; disc<0 → par conjugado `complex_number(re, ±coef-real)` bate com oráculo em avaliação complexa plena; sin(x)=sin(2x) → NotSupported (nunca Complete ✓; nuance: BranchLimited só dispara na forma restrita sin(x)=c, ausência aqui é aceitável pela regra 4); sin(x)=1/2 → BranchLimited por design (DEC-04=B).
- **SE3 multiplicidade/grau:** (x−1)²(x−3) → {1,3} (colapso de multiplicidade = semântica-de-conjunto; canal de multiplicidade NÃO existe — ver SOLV-D2); 20 quadráticas aleatórias (disc>0/=0/<0): V-sub resíduos EXATOS (racionais) ou complexos-plenos + V-count vs polyroots → ZERO espúrias, ZERO perdidas.
- **SE4 sistemas:** único (2,1) exato-verificado; inconsistente → proven_empty legítimo (Gauss contraditório provado); sub-determinado → NotSupported honesto (família pede Reduce — gap declarado no header).
- **SE5 interseções:** raiz compartilhada sai uma vez ✓.

### SOLV-D1 (= SM-1 triado) — S2 FALSE-COMPLETE · solve · proven
**Entrada:** `solve(x²+2x+1 = (x+1)², {x})` — identidade.
**Saída do motor:** `status=Complete`, `solutions=∅`, `proven_empty()=true`.
**Esperado e por quê:** a header define proven_empty como "ausência vira FATO" (proof de conjunto-vazio); numa identidade o conjunto-solução são TODOS os x — alegar vazio-provado é falsa completude enganosa (consumidor de substituições interpretaria "nenhuma solução"). O próprio código admite a ambiguidade (comentário "sistema identico: ver semântica no relatorio", solve.cpp ~l.370).
**Pré-requisito General Solution Manager (registro):** o tipo SolutionSet não tem canal para "identemente satisfeita / todo x" — proposta (não implementada): status ou flag dedicado nesse canal.
**Reprodução:** `tools/audit/solve_deep_probe.cpp` caso SE3-x^2+2x+1 + verify_solve.py (--selftest cobre o padrão).

### SOLV-D2 — S5/informacional · solve · contract-note
Multiplicidades não são reportadas nem conteilizadas-vs-grau (conjunto deduplicado por design; consistente com V-count quando lido como conjunto). Consumidores que precisarem de multiconjunto (GM) requerem canal novo — documentar contrato na API.

### Baseline de regressão CONFIRMADO no d980b5c (casos do failures.jsonl antigo)
| Achado | Status no HEAD atualizado | Evidência |
|---|---|---|
| SOLV-001 | **fixed-verified** | raízes ±√(4−z) corretas (B=0); z·x²+c ganha nonzero(z) |
| SOLV-002 | **fixed-verified** | lídr-símbolo publica Nonzero(líder); lídr-racional 1 fica SEM condition por DESIGN (golden teste:828) — suspeita minha dissolvida após leitura do código |
| EQU-001/EQU-HYP | fixed-verified (@7f74405, prévio) | sweep 243: defects→1 |
| CAL-001 | **fixed-verified** | todas as variantes polo-interior → `divergent` (incl. (2x+3)/(x−1)² antes unevaluated) |
| EQU-002 (F6d) | OPEN por design | DEC-09=A pendente de implementação |
| CAL-002 | KnownLimitation | DEC-10=C até DEC-04 |
| CAL-003 | OPEN por design | DEC-11=A pendente de lote |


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

### Síntese final da corrida (status: CONCLUÍDA — budget de áreas atingido)
- **Auditado:** 6bf671a2 (worktree limpo ../algebra-audit-clean); commits de auditoria nesta branch: 979d60e, 95a4c17, 336c29f, 43cdad0 (+este fechamento).
- **Casos dinâmicos totais — RECONCILIADOS (retomada item 1a):** o headline anterior "~490" foi arbitrado contra os contadores reais dos artefatos:

  | Área | Probe principal | Suíte de confirmação | Total |
  |---|---|---|---|
  | solve (parcial/congelado) | 4 (solve_probe0) | — | 4 |
  | equivalence | 243 (F1 120 · F2 40 · F3 5 · F4 6 · F5 40 · F6 7 · F7 3 · F8 3 · F9 6 · F10 13) | 9 (eq_collapse_confirm CONF-1..9) | 252 |
  | calculus | 215 (H01 8 · H02 4 · H10 11 · H03 5 · H04 3 · H05 3 · H06 3 · H07 2 · G1 40 · G2 30 · G3 30 · G4 30 · DIFF 46) | — | 215 |
  | limits | 25 (LM1 6 · LM2 3 · LM3 4 · LM4 5 · LM5 5 · LM6 2) | — | 25 |
  | **TOTAL** | **487** | **9** | **496** |

  Arbitragem: "~490" = 487 probes-principais (ou 496 incluindo a suíte de confirmação de EQU-001). As frações por área usam DENOMINADORES DIFERENTES: "241/243 OK" é veredito do verifier de equivalência; "185 verificadas" em calculus é só a classe OK do verdict-tally (o total da família é 215: +3 DEFECT +11 ABSENCE +6 OK-status +6 OK-ext-review +3 REVIEW-domain-side +1 DOMAIN-CONDITION-MISSING). Nenhum número muda achados; apenas a aritmética do headline ficou explícita.
- **Placar global:** 5× S1 confirmados (SOLV-001, EQU-001, EQU-002, CAL-001, CAL-002), 1× S2 confirmado (SOLV-002) + 1× S2-candidato (CAL-003), 1× S3 (SOLV-003), 1× hipótese pendente (EQU-HYP-001), mapas S5 documentados. Derivadas: sem defeitos (46 casos verificados). Limites: sem defeitos.
- **Correções:** NÃO implementadas (report-only integral); SOLV-001/002 estão sob missão separada 'fix-solv001' autorizada pelo usuário.

### Propostas ordenadas por severidade (NUNCA implementadas pela auditoria)
1. **S1 EQU-001** — `trig_identities.cpp::collapse_hit`: trocar `is_unit(a)&&is_unit(b)` por checagem de sinal explícito (+1,+1 → 1; +sin²−cos² → −cos2t; −sin²+cos² → cos2t) espelhando o ramo hiperbólico; rever também o espelho hiperbólico (caso first<0,second>0 devolve `doubled` onde deveria ser −1). Impacto colateral positivo: conserta simplify/full_simplify.
2. **S1 CAL-001** — `integrate.cpp::integrate_definite`: varredura de singularidade interior (ou verificação F-finita nas bordas do intervalo + sinal) antes de publicar Closed; usar os status já existentes Divergent/PrincipalValueOnly.
3. **S1 CAL-002** — `limit_detail.cpp::eval_pow`: expoente fracionário com base 0 só fecha lateral quando o lado é real-definido; TwoSided sobre função unilateral → DoesNotExist ou condição.
4. **S1/EQU-002** — `poly_canon.cpp::int_pow`: expoente 0 sobre base simbólica exige nonzero(base) ou deviation honesta (alinhar com a recusa de 0^0 nos literais e com pegadinha #18).
5. **S2 SOLV-002** — já sob missão fix-solv001 (contrato Complete×Generic do header).
6. **S2-cand CAL-003** — `collect_poles`: coletar zeros de denominadores dentro de Fn (cos de tan, sin de log…) ou emitir condição genérica pos/não-nulidade do argumento de log; decidir com o usuário se convenção documentada basta para tan.
7. **S3/SOLV-003 + cobertura** — goldens paramétricos devem incluir vizinhos sem termo x (e complexos conjugados) — regressões naturais dos pinners de failures.jsonl.
8. **S5 LIM-DOC-001** — alinhar doc×implementação do alvo-de-infinito em limit.hpp.
9. Completude (informacional): mapa de ausências H05–H07 como backlog de técnicas (não defeitos).

### Commits desta corrida (canal mantenedor-docs)
- `979d60e` — setup + SOLV-001..003 (parada §9); auditado em `6bf671a`.
- `95a4c17` — área equivalence (EQU-001/002).
- `336c29f` — Fase A estática de calculus.
- `43cdad0` — área calculus (CAL-001/002/003 + H04 refutado).
- `f5595e9` — área limits + síntese §9 + versionamento da missão canônica.
- `32dcf77` — pré-correção: EQU-HYP-001 confirmado + replays -O0 (retomada 1).
- `3083805` — gerador solve_deep preparado; `1f0609a` — tags DEC com desfechos.
- FIXED-VERIFIEDs: trig @`7f74405` (EQU-001/EQU-HYP) e SOLVE/calc @`d980b5c` (SOLV-001/002, CAL-001).
- `611f492` — retomada item (2): SE1–SE5 oficiais + SOLV-D1/D2 + baseline regressões.
- Correção de produto fora do escopo desta auditoria: fix SOLV-001/002 em missão separada autorizada (`f40f496`).
