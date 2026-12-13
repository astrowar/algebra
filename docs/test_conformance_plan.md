# Plano de Conformidade Matemática v2 — SymMath (C++17)

> Documento único de conformidade: mapeia CADA módulo matemático do `tools/modules.manifest`
> (23 módulos) para casos concretos **entrada → resultado esperado EXATO → método de verificação
> independente**, marcando `[REAL-testado]` (assert dourado já existente em `tests/modules/`) vs
> `[GAP-futuro]` (ausência declarada na implementação, com plano).
> Substitui integralmente o plano anterior não-produzido (agente 'conformidade-mat' travado;
> ver docs/watchdog_log.md). Fontes lidas: docs/proposta_suite_matematica.md,
> docs/integracao_roadmap.md, docs/mission_rules.md, tools/modules.manifest, git log,
> tests/modules/*.cpp (4.558 linhas), docs/module_interaction_findings.md,
> src/** (comentários `// GAP`), docs/reference/integral_tables/ (G&R paginas 0032–0296).

## 0. Convenções

### 0.1 Níveis da spec (proposta adaptada, 10 níveis)

| Código | Nível propuesto | Módulos SymMath donos |
| --- | --- | --- |
| **A** | Aritmética básica | core-numbers, core-equivalence |
| **P** | Potências/raízes/módulo | core-expression, core-numbers, algebra-poly-core |
| **AL** | Álgebra/equações | algebra-expand-factor, algebra-simplify-rational, solver-symbolic, linalg (solve) |
| **T** | Trigonometria | algebra-trig-structural, canonical-kernel (identidades), algebra-simplify-rational |
| **L** | Limites | calculus-derivative-limit |
| **D** | Derivadas | calculus-derivative-limit |
| **I** | Integrais indefinidas | calculus-integral-series, engine-runtime (regras) |
| **ID** | Integrais definidas | calculus-integral-series (FTC), numeric-solver (nintegrate/Simpson) |
| **IA** | Integrais avançadas | numeric-solver (contorno/impróprias), canonical-kernel/algebra (parciais — GAP) |
| **V** | Validação numérica | core-numbers (Numeric), numeric-solver (BoundKind/rastreio) |

### 0.2 Métodos de verificação independente (legenda das tabelas)

| Código | Método | Critério |
| --- | --- | --- |
| **M-EXAT** | Aritmética exata à mão: igualdade estrutural `expr_equal`, `Rational`/`Integer` arbitrário (sem overflow — NS-07) | zero tolerância |
| **M-DERIV** | Oráculo de derivação: `differentiate(primitiva)` → `expand`+`fold_exact` → `equivalent`/`canon_rat_functions_equal` contra integrando (`derivation_oracle` em tests/modules/calculus_integral_series_test.cpp) | prova simbólica |
| **M-GOLD** | Referência externa versionada: matriz old `FORMULA_MANIPULATION_TEST_MATRIX.csv`, `formulas_gerais_2_02.tsv`, docs de validação old (INVERSE_TRIG/SQRT/COMPLEX), goldens `expression_solve_tests` portados | entrada→esperado extraídos, código NÃO copiado |
| **M-TBL** | Tabela G&R versionada em `docs/reference/integral_tables/pagina_00NN.md` (commit 92df23d); cada caso cita número G&R | conferência de forma + M-DERIV |
| **M-HOST** | Avaliação numérica contra `<cmath>` do host com tolerância EXPLÍCITA (trig/decimal 1e-10; derivada/integral numérica 1e-7; complexo 1e-6 — tabela da spec) | `|obtido−esperado| < ε` |
| **M-SUBST** | Substituição da raiz no polinômio + `expand` == 0 exato (helper privado `root_satisfies` em linalg_test; depende de `substitute()` público — GAP F8/F10 dos findings) | prova por testemunha |
| **M-COTA** | Cota reportada no retorno (`BoundKind::Rigorous` quando prometer rigor; `Unknown` nunca é alegação de otimalidade) | honestidade tipada |

Regra transversal (mission_rules + spec): ausência ≠ palpite. Cada caso negativo testa que o
módulo declara `FailureKind`/`IntegrationStatus::LimitStatus` corretamente — isso É um assert
de conformidade, não cobertura perdida.

### 0.3 IDs rastreáveis

- **G&R x.yyy-z**: números da tabela de integrais (Gradshteyn–Ryzhik), citados nos testes via
  helper `golden_case("id", ...)`; páginaspisicas locais em docs/reference/integral_tables/.
- **Axx/Exx/Rxx/Sxx/Dxx/Txx/NSxx/EQxx/PLxx**: IDs da matriz antiga
  (`FORMULA_MANIPULATION_TEST_MATRIX.csv`, `equality_*` tests) portados como entrada→esperado.
- **SQ01**: ∫√x = (2/3)x^(3/2) (SQRT_INTEGRALS_VALIDATION.md old).
- Níveis A/P/AL/T/L/D/I/ID/IA/V conforme §0.1.

---

## 1. Tabelas por módulo

Legendas nas linhas: ✅ = `[REAL-testado]`; ⚠️ = `[GAP-futuro]` (ausência honesta hoje;
plano no §2). Coluna "Ver." usa códigos de §0.2.

### 1.1 core-numbers — nível A/V

Testes: `tests/modules/core_numbers_test.cpp` (Integer/Racional/Numeric + ponte AST).

| Caso | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| A-arit | +,−,×,÷ Integer | igualdade exata arbitrária (incl. > int64 via `Integer::from_decimal`) | M-EXAT/M-GOLD(NS-07) | ✅ |
| A-div0 | `divide(n,0)` | `EXPECT_REJECT` (fábrica rejeita; nunca resultado — A016 adaptado) | M-EXAT | ✅ |
| A-ord | comparação Integer/Racional | ordem total consistente | M-EXAT | ✅ |
| A-normal | Racional 6/4 | normalizado 3/2 (gcd na construção) | M-EXAT | ✅ |
| V-V002 | `0.1+0.2` vs `0.3` | `approximately_equal(tol=1e-9)` true; `tol=1e-17` false — `==` jamais esconde | M-HOST/tol explícita | ✅ |
| P-sqrt2 | `evaluate_numeric(sqrt(2))` sem política double | ausência declarada (`!trustworthy`) — ilha aproximada D29 opt-in | M-COTA | ✅ (ausência é o contrato) |
| V-cos1 | `cos(1)` forma exata | `!trustworthy`: sem forma exata ⇒ ausência | M-COTA | ✅ |

⚠️ GAP (decisão, não bug): política opcional de conversão `BoundedValue→Approximation`
(finding F10; `Approximation{}` lê como zero). Só com decisão dedicada.

### 1.2 core-expression / core-nodes / core-symbols / core-context / core-format — fundamentos

Testes: `core_expression_test.cpp`, `core_symbols_test.cpp`, `core_context_test.cpp`,
`core_format_test.cpp` (todos verdes). Cobertura: builders/operadores, nós especiais (incl.
RootOf, Lambda, funcionais indefinidos), pureza construtiva, limites de Identifier, origem/
ordenação, constantes + catálogo, assumptions imutáveis/deriváveis, atributos, complexidade,
formas canônicas estáveis (`format`), `format_into` sem alocação, nomes de diagnóstico.
Natureza estrutural (não são asserts matemáticos dourados); mantidos como contrato de base.
✅ Todos os cenários listados nos arquivos; nenhum gap matemático novo — apenas dependências
dos findings F1/F11/F12 (§4) que pertencem a módulos consumidores.

### 1.3 core-integrity + core-equivalence — níveis A/D (pré-condição de tudo)

Testes: `core_integrity_test.cpp`. Caminho REAL: forma canônica polinomial compartilhada
(`src/internal/poly_canon.*` via `equivalence_canon`).

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| EQ-01..04 | x+y≡y+x; assoc; x+0; x·1 | provado via diferença canônica nula | M-EXAT | ✅ |
| PL-01 | reexecução 3× | mesma resposta (pureza C1, sem cache) | M-EXAT | ✅ |
| PL-11/NS-04 | 1/3+1/6 | ≡ 1/2 racionais exatos | M-EXAT | ✅ |
| EQ-05..08,27,28 | x·x≡x²; (x+1)²≡x²+2x+1; (x+y)(x−y)≡x²−y²; 2x+3x≡5x; x(y+z); x^0≡1 | diferença canônica zero | M-EXAT/M-GOLD | ✅ |
| EQ-09/10/23 | x²+1 vs x²+2; x² vs x; f(x+y) vs f(y+x) | DISTINTOS/não-provados (opacidade funcional) | M-EXAT | ✅ |
| D01 | x/x vs 1 | **false** honesto (domínio sem prova) — coincide SameDomain NotEqual da matriz | M-EXAT | ✅ |
| D02 | CommonDomain→Equal | sem API hoje: mesma pergunta devolve ausência — **decisão D02-a (§3)** | — | ⚠️ |
| D03 | log(xy) vs log x+log y | não incondicional (x,y<0 quebram) | M-EXAT | ✅ |
| D04 | 0·(1/x) vs 0 | não provado igual (fator fora do domínio validado antes do zero) | M-EXAT | ✅ |
| adversarial | √(x²) vs x | false sem hipótese; false sob nonzero(x); **true sob positive(x)** | M-EXAT/M-GOLD(INVERSE_TRIG) | ✅ |
| NS-05 | Numeric(0.5) vs Rational(1/2) | nunca entra em raciocínio exato | M-EXAT | ✅ |
| NS-06 | 0^0 | indeterminado, nunca 1 disfarçado | M-EXAT | ✅ |
| NS-07 | x²·10^18·10^18 vs 0 | decidido com Integer arbitrário (sem overflow) | M-EXAT | ✅ |
| A01–A04 | expansão/fatoração via equivalent | provadas pela diferença nula | M-GOLD(matriz) | ✅ |
| A05/A06 | 1/x+1/y≡(x+y)/(xy); 1/(x(x+1))≡1/x−1/(x+1) | **hoje não provado por equivalent()** — cancelamento racional vive em `canon_rat_functions_equal` (uso interno/simplificação). Promover = **decisão D02-b (§3)** | M-GOLD(matriz)+M-EXAT | ⚠️ decisão |
| budget | EquivalenceQuery{max_nodes=4} | esgotamento ⇒ false (ausência), nunca palpite; identidade bypassa orçamento | M-EXAT | ✅ |
| degradação | x^100000 vs x^99999 | decidido/abortado por orçamento sem explosionar memória | M-EXAT | ✅ |

### 1.4 algebra-expand-factor — níveis AL/A

Testes: `algebra_expand_factor_test.cpp`. Fonte: matriz old A01–A04, E6-xx, R27/R29/R31/R32.

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| A01 | expand((x+1)(x+2)) | x²+3x+2 | M-EXAT(check_dump)/M-GOLD | ✅ |
| A02/E6 | expand((x+y)³) | x³+3x²y+3xy²+y³ (binômio completo) | M-GOLD | ✅ |
| E6-06 | expoente negativo | permanece Pow honesto (não polynomializável) | M-EXAT | ✅ |
| E6-03/11 | (x+y+z)²; (x+1)^20 | 6 monômios; expande dentro do orçamento | M-EXAT | ✅ |
| R27/R29/R31 | produtos/signados | expansões value-correct; sinal atravessa parênteses; termos semelhantes mesclam | M-GOLD(R27) | ✅ |
| A03 | factor(x²−1) | (x−1)(x+1) via equivalent | M-GOLD | ✅ |
| R32 | fatoração trinômio | conteúdo empurrado p/ fatores lineares, SEM frações internas; x²−1/4=(1/4)(2x+1)(2x−1); multiplicidade (x+1)² | M-GOLD(M-GOLD R32) | ✅ |
| irredutível | disc não quadrado-perfeito | irredutível sobre Q — ausência ≠ palpite | M-EXAT | ✅ |
| A04/E6-07 | factor_terms(6x²+9x) | 3x(2x+3); gcd por potência com variável mista | M-GOLD | ✅ |
| ciclo | expand∘factor∘simplify idempotente + pureza | forma estável | M-EXAT | ✅ |
| AL-extensão | fatoração de x²−2 sobre extensões radicais | GAP declarado em src/algebra/factor.cpp:126 — fora de Q não fatorado | — | ⚠️ (§2 ordem 8) |

### 1.5 canonical-kernel (camada canônica compartilhada + identidades trig) — níveis T/D/I

Sem arquivo de teste próprio: verificado PELOS consumidores (simplify, integração — leitura
canônica determinística `canon_polynomial`/`coeff_of` em calculus_integral_series_test.cpp e
algebra_simplify_rational_test.cpp). Mapeia para o motor transcendental:
`trig_identities.cpp` (sen²+cos², redução, exp-conversion condicionais por hypothesis).

| Caso | Entrada | Esperado | Ver. | Estado |
| --- | --- | --- | --- | --- |
| canon-poly | x+x·x−x² | zero canônico (lido por `coeff_of`) | M-EXAT | ✅ (via consumidores) |
| T-id (motor) | sen²x+cos²x−1 sob hypothesis | difference-zero por identidade trig condicional | M-EXAT | ✅ (via algebra_trig_identities_test) |
| T-expconv | sinh/cosh via definições exponenciais | validação NUMÉRICA contra host (tol 1e-10) | M-HOST | ✅ |
| renome | nome do módulo é misleading (contém também identidades trig; nada de "canon" puro) | **decisão §3 D02-c: canonical-kernel** | — | ⚠️ decisão |

### 1.6 algebra-poly-core — níveis AL/P

Testes: trechos de `algebra_simplify_rational_test.cpp` (test_divisao_e_gcd, test_cancel_forms).

| Caso | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| quotient/remainder | polynomial_quotient/remainder | divisão euclidiana exata Racional | M-EXAT | ✅ |
| gcd | gcd polinomial | primitivo, coeficientes exatos | M-EXAT | ✅ |
| cancel | frações com domínio | restrição de domínio REPORTÁVEL | M-EXAT | ✅ |
| F4 (findings) | `cancel_with_domain` devolve condições que nenhum consumidor a jusante recebe | canal de condições padronizado falta | — | ⚠️ finding F4 |
| L9 pipeline | grau(num)≥grau(den) dentro de `integrate` | DIVISÃO IMPRÓPRIA não ligada ao pipeline (funções existem, uso ausente) | — | ⚠️ (§2 ordem 2) |

### 1.7 algebra-simplify-rational — níveis AL/T/A

Testes: `algebra_simplify_rational_test.cpp` (434 linhas). Fontes: matriz old S01–S05, R30, RF-07.

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| S01 | simplify(x+x+2x) | 4x | M-EXAT | ✅ |
| S03/S04 | refine(abs(x)), √(x²) sob positive(x) | x | M-EXAT/M-GOLD | ✅ |
| S05/D01 | x/x | NÃO vale 1 global; restrição x≠0 reportável | M-EXAT | ✅ |
| R30 | collect(−(x²+1)) | continua negativo (sinal atravessa) | M-GOLD | ✅ |
| RF-07 | sob hipótese x≠1, cancelamento não amplia domínio | guard respeitado | M-GOLD | ✅ |
| A06/A07 | together/apart: 1/(x(x+1)) = 1/x−1/(x+1); guard x≠1 viaja | forma correta fora de singularidades | M-GOLD(A06) | ✅ |
| coeff/degree | coeff de x em xy+xz | y+z (semântica Coefficient — outros símbolos são coeficientes) | M-EXAT | ✅ |
| candidatos | simplify escolhe entre expandida/fatorada | critério determinístico + limites de candidatos testados | M-EXAT | ✅ |
| T-simplify | simplify(sen²x+cos²x) | 1 (identidades integradas ao simplify — Missão A) | M-EXAT/M-TBL | ✅ |
| T-refusa | √(−1)→i | NÃO vira i sem Complex completo (recusa documentada) | M-EXAT | ⚠️ (§2 ordem 6) |
| V-ilha | Numeric aproximado em simplify | fora do normalizador racional (opt-in D29) | M-EXAT | ✅ |

### 1.8 algebra-trig-structural — nível T

Testes: `algebra_trig_structural_test.cpp`.

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| T01 (matriz old) | trig_expand(sen(x+y)) | sin x·cos y + cos x·sin y (real, não stub) | M-GOLD(matriz T01) | ✅ |
| S02-family | trig_power(reduce) sen²x | (1−cos2x)/2; sinh²x=(cosh2x−1)/2 | M-GOLD(S02) | ✅ |
| Euler RT | exp_to_trig(trig_to_exp(sen x)) | estrutura fechada nos dois sentidos | M-EXAT | ✅ |
| roundtrip | idem cosh | fechado estruturalmente | M-EXAT | ✅ |
| partes/subst | part/first/last/length/substitute em Fn/Pow | contratos honestos de alcance | M-EXAT | ✅ |
| avaliar inerte | avaliação numérica do nó trig | fica inertemente até fronteira Numeric | M-EXAT | ✅ |
| T-complex | relações complexas via i (e^{ix}=cos x+i·sen x etc.) | exige Complex completo no núcleo; hoje recusado | — | ⚠️ (§2 ordem 6; fonte old COMPLEX_VALIDATION.md) |

### 1.9 algebra-trig-identities (transcendentes — camada pública) — nível T

Testes: `algebra_trig_identities_test.cpp` (verificação DUPLA: simbólica + host 1e-10).

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| fábricas | sinh/cosh/tanh/arcsin/arccos/arctan + fn_kind_of | Fn correto;名字 estável | M-EXAT | ✅ |
| pontos notáveis | sin0=0, cos0=1, tan0=0, exp0=1, log1=0, log e=1, sinh0, cosh0, tanh0, atan0, arcsin0 | todos por equivalent() | M-EXAT/M-GOLD | ✅ |
| T-gap ponto | arccos(0) | NÃO vale 0 (é π/2): gap documentado no teste — valor exato π/2 pendente de constante pi conectada às identidades | — | ⚠️ (§2 ordem 7) |
| T008 | sen²x+cos²x=1; sen²x=1−cos²x; tan=sin/cos; cosh²−sinh²=1; tanh=sinh/cosh; sinh/cosh exponenciais | provadas | M-EXAT | ✅ |
| adversarial | tan≠sin; sinh≠cosh; tanh≠tan; sen²+cos²≠2 | FALSE decidida (diferença ≠ 0) | M-EXAT | ✅ |
| log cond. | log(ab)=log a+log b | só sob positive(b); sem hypothesis NÃO dispara; log(x³)=3log x sob positive x; log(exp x)=x sob real(x); exp(log x)=x sob positive(x); log(−2x) recusa | M-EXAT/M-GOLD(INVERSE_TRIG) | ✅ |
| inversas diretas | tan(arctan x)=x incondicional; sin(arcsin x)=x sob −1<x<1; cos(arccos x)=x sob bounds | condicional por hypothesis | M-EXAT | ✅ |
| I-ramos | arcsin(sin x)=x | NÃO provado — escolha de ramo (gap no teste) | — | ⚠️ (§2 ordem 6; INVERSE_TRIG_VALIDATION.md) |
| valores especiais host | sen/cos/tanh em pontos racionais seguros | erro ≤ 1e-10 contra std:: | M-HOST(1e-10) | ✅ |

### 1.10 engine-matching / engine-rewriting / engine-runtime — infraestrutura (níveis D/I consumidores)

Testes: `engine_matching_test.cpp`, `engine_rewriting_test.cpp`, `engine_runtime_test.cpp`
(885 linhas). Natureza mecânica; listagem condensada (não são asserts dourados math):

| Grupo | Cenários ✅ | Observações de conformidade math |
| --- | --- | --- |
| matching | padrões/kinds, igualdade de padrão, casamento nuclear, ligações consistentes, predicados, alternativas/opcionais, curinga guloso, **determinismo** | bindings consistentes = pré-condição das regras de derivação/integração |
| rewriting | replace_all cobertura + ponto fixo, replace_part dourado, níveis dourados, regras imediatas/diferidas, tabela por valor, rewrite executável, conjuntos de regras, transform dourado, determinismo | F2 (head de função custom inalcançável) segue aberto nos findings |
| runtime | catálogos (identidades+funções), transform (sem regras, limite de iteração, node/cycle limits, prioridade+cascata), ruleset combinação, map/nest/compose fold+fixed_point GOLDEN, select/map_thread, beta-reduction, níveis, orçamento, definitions (rewrite goldens, root dispatch, stop-on-first-match), registro de operações | é AQUI que vivem as regras ∫ f'/f, u-sub etc. consumidas por calculus-integral-series |

⚠️ F13 (compose/nest/map_terms/fixed_point ignoram passos sem reportar falha — diferente de
transform/rewrite): honestidade tipada a propagar. Não bloqueia maths; registra-se como gap de robustez.

### 1.11 calculus-derivative-limit — níveis D/L

Testes: `calculus_derivative_limit_test.cpp` (368 linhas). Fonte: goldens old (produto/quociente/cadeia).

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| D-básico | d/dx x; d/dx 5; d/dx y | 1; 0; 0 | M-EXAT/M-GOLD(old) | ✅ |
| D-produto | d/dx(xy) em x e y | y; x | M-GOLD | ✅ |
| D-cadeia | tabela item.source→expected | structural + equivalente duplo | M-GOLD | ✅ |
| D-pot geral | d/dx x^(1/2) | (1/2)x^(−1/2) | M-EXAT | ✅ |
| D-missão física | h''(t) de altura parabólica | −10 exato; ordem 0 é identidade legítima | M-EXAT | ✅ |
| D-multivariado | diff_var(X/Y) sobre mistura; ordem simbólica | equivalente a 1; ordem simbólica descarta → nulo honesto | M-EXAT | ✅ |
| D-constantes | d π, d e, d i | 0 | M-EXAT | ✅ |
| D-ausência | gamma, erf, floor, função indefinida, |x| sem hipótese | NULL (palpite proibido) | M-EXAT | ✅ |
| D-hypothesis | d|x| sob nonzero(x) → sign(x); sob positive(x) → 1 | regra hipotecária dispara | M-EXAT | ✅ |
| D-usuário | RewriteTable do usuário | respeitada; sem regra → nulo | M-EXAT | ✅ |
| D-operador | derivative_term/total_order/orders/apply_op | ordens somam (1+2=3); recuperáveis | M-EXAT | ✅ |
| L-diretos | lim(x²+1,x→3); lim(1/x,x→2); sen/cos/exp em 0 | 10; 1/2; 0; 1; 1 por continuidade | M-EXAT | ✅ |
| L-0/0 | lim((x²−4)/(x−2), x→2); (x²−1)/(x−1) | 4; 2 (cancelamento via gcd); Always registra x≠2 | M-EXAT | ✅ |
| L-laterais | 1/x em 0⁺/0⁻/dois lados; 1/x² dois lados | +∞; −∞; DoesNotExist (sem valor fabricado, FailureKind::None); +∞ ambos | M-EXAT | ✅ |
| L-infinito | (2x³+x)/(5x³−7) ±∞; (x²+1)/(x+3); (x+1)/(x²+4) | 2/5 ambos lados; +∞/−∞; 0/0 | M-EXAT | ✅ |
| L-honestos | sen(1/x); sen x/x; arcsen em x→2; arcsen(0) | Bounded (sem valor); Unknown (esmagamento pendente — valor real 1 NÃO provado); Unknown fora do domínio real; 0 | M-EXAT | ✅⚠️ (esmagamento = gap L-esmagamento) |
| L-aninhado | limit_nested; multivariado simultâneo | propaga status; **simultâneo = NotSupported (gap)** | — | ⚠️ (§2: esmagamento+multivariado) |
| D-limitação | existencia simultânea ≠ iterados; caminhos especiais | GAP em src/calculus/limit.cpp:118 | — | ⚠️ |

### 1.12 calculus-integral-series — níveis I/ID (coração da leva G&R)

Testes: `calculus_integral_series_test.cpp` (739 linhas). Helpers: `golden_case` (forma canônica
+ M-DERIV), `golden_absence`, `derivation_oracle` (expand+fold_exact+equivalent+canon_rat).
Fontes: formulas_gerais_2_02.tsv (R01–R14), SQRT_INTEGRALS_VALIDATION (SQ01), tabela G&R local.

**Políticas e APIs** ✅: ConstantPolicy NamedConstant incrusta `+C` (símbolo C visível);
IndexedConstants gera `C#1` determinístico; nomes estáveis (antiderivative-domain "real",
status "divergent" distinguível de desconhecido).

**Níveis L1–L4 (integrações técnicas, Missão B):**

| ID | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| L1 | canon_rat_functions_equal((5x−1)/(5x²−2x+7)-escala½) | PROVA interna de cancelamento de frações (negative case também testado); equivalent() público ainda nega x/x≡1 por contrato D01/D04 — decisão §3 | M-EXAT | ✅ (canon); ⚠️ (público) |
| L1 f'/f | ∫(5x−1)/(5x²−2x+7) | escala 1/2 do f'/f=log f | M-TBL+M-DERIV | ✅ |
| L2 linearidade | ∫(x²+1/x) e pares que fecham individualmente; trio trig e trio frac (3 termos) | "fragilidade de 3 termos" NÃO reproduz após cancelamento L1; trio confirmado derivando | M-TBL(2.02-1/-2)+M-DERIV | ✅ |
| L2 ausente | ∫(x+x·sen x) | ausência (x·sen x exige partes) | M-EXAT | ✅⚠️ L7 |
| L4 u-sub genérica | ∫2x·cos(x²) = sin(x²); ∫x·e^{x²}; ∫3x√(x²+1); ∫sen x·cos²x; mix L4+L2 | composição f(g(x))·g′(x) reconhecida SENSA simplificação prévia | M-TBL(2.14x)+M-DERIV | ✅ (UNIDADE 1: +par-derivada, fallback expand e fusão de torre (u^r)^n→u^{rn}; UNIDADE 2: +lei de expoentes com rational_exponent_of/collapse_tower públicos em calc_detail; medido em tools/gr_sample.tsv: **48/89 = 53%** baseline registrada — via tools/gr_probe.cpp) |
| L4 ausências | x·cos(x³); cos(x²) isolada; sen x·cos x; e^{x²} | ausência honesta (Não-Reconhecida) | M-EXAT | ✅⚠️ (Liouville/partes; formas com S²=b PROVADAS pela UNIDADE 3 — provador de radicais integ_radical.*; recorrências trig/hiperbólicas integ_trigpow.* da UNIDADE 5); amostra: **58/89 = 65%** re-medido via tools/gr_probe.cpp — grupos residuais: elliptic 0/3, trig-exp 0/6, trig-rational 2/4, inverse-trig 4/6, log-mix 5/7; reta final p/ 80% classificada em docs/residual_inventory.md |
| U3√-forms | ∫dx/√(1−x²)=arcsen x; ∫x/√(1+x) etc. (formas G&R 2.2xx) | oráculo prova a forma √ por normalização de radicais (S²=b exato); LINHAS √-quadráticas IMPLEMENTADAS na UNIDADE 6 (log/asin-form + fix expoente negativo do provador); amostra **65/89 = 73%** re-medido via tools/gr_probe.cpp | M-TBL+M-DERIV | ✅ provas (U3); ✅ linhas (U6) |
| U7b/7e | pow(Mul,k≤−1) distribuído como linha após row_rational; IBP-alone em potências inteiras positivas de log/inversas | recíproca DISTRIBUÍDA sem quebrar parciais (merge generalizado em calc_detail com escrutínio da generalização documentado na revisão); semente de partes vale para potências; cenário unidade7-reciproca-e-log-potencias | M-TBL+M-DERIV | ✅ (sub-lote 7a; amostra **67/89 = 75%**) |
| U7c/7d | hiperbólicas definicionais sinh/cosh→exp com fold+expand (cosh−sinh=e^{−x}); fusão e^a·e^b=e^{a+b} na camada de prova; provador DUAL-BASE power_basis_equal; produto-soma mecânico G&R 1.3xx com collect nos ângulos | row_identity_candidate após row_expand_fallback; normalize_container generalizado p/ todo contêiner; novos resolvidos SR-48/49/59/62 (2.447-3, 2.448-3, 2.513-21, 2.533-1); curva 47→53→65→73→75→79 | M-TBL+M-DERIV | ✅ (sub-lote 7c+7d) |
| U7e órbita | antiderivação por FECHAMENTO DE ÓRBITA sob derivação (família G&R 2.66x exp·trig/poly): D^n(f) detecta primeira dependência linear + coeficientes indeterminados via Gauss EXATO em Racionais (kernel compartilhado rat_gauss_solve do linalg — ~60 linhas locais removidas pela revisão); guardas honestos (órbita≤8, ≤300 nós, degenerado→ausência); zero lookup tabelado | SR-68/69/71/72/73 resolvidos (2.663-1, 2.663-3, 2.664-1, 2.666-1×2); amostra **76/89 = 85% ≥ META 80%** re-medido nesta árvore; advisory: promover linalg/rat_detail → src/internal quando houver janela (3 consumidores) | M-TBL+M-DERIV | ✅ (milestone da missão) |

**Tabela G&R adaptativa (cada linha cita o número):**

| G&R | Entrada → Primitiva | Ver. | Estado |
| --- | --- | --- | --- |
| 2.01-5/6 sublin | ∫sen(ax+b)dx = −cos(ax+b)/a; ∫cos(ax+b) = sin(ax+b)/a | M-TBL+M-DERIV | ✅ |
| 2.01-11(+lin) | ∫tan x = −log(cos x); ∫tan(2x) | M-TBL+M-DERIV | ✅ |
| 2.01-24(+lin) | ∫tanh x = log(cosh x); afim | M-TBL+M-DERIV | ✅ |
| 2.111–2.116 | ∫(bx+a)^m dx: m=4,3/2,−3,−2,−5, b=½ | M-TBL+M-DERIV | ✅ |
| 2.111 m=−1 / 2.141 | ∫dx/(ax+b) = log(ax+b)/b (afins com escalas) | M-TBL+M-DERIV | ✅ |
| 2.02-8 / 2.145-2 | f'/f = log f: num ∝ deriv de den (d9, d25, x³+1, qz...) | M-TBL+M-DERIV | ✅ |
| 2.124-1/2.141/2.02-17 | ∫du/(1+m²u²) = atan(mu)/(am): m=3,2,3/2, afim | M-TBL+M-DERIV | ✅ |
| 2.141 A=9, A=4 | ∫dx/(9+x²) = atan(x/3)/3; ∫dx/(4+x²) = atan(x/2)/2 (**constante geral A≠1**) | M-TBL(2.141)+M-DERIV | ✅ |
| 2.124 negatives | ∫dx/(2+x³); √2 irracional no denominador | AUSÊNCIA honesta (forma não-quadrada) | M-EXAT | ✅ (ausência é contrato) |
| 2.311(+2.02-1) | ∫e^{ax}dx = e^{ax}/a: a=−½, escalar 6, shift | M-TBL+M-DERIV | ✅ |
| 2.414-1/2.415-8 | ∫sinh(ax+b) = cosh/a; ∫cosh(kx) etc. (neg, escalar, lin) | M-TBL+M-DERIV | ✅ |
| 2.531-1/-2 | ∫sen/cos(ax+b): lin e escalar 7 | M-TBL+M-DERIV | ✅ |
| 2.02-2 par | ∫(x²+1/x²) algébrico e par trig com reciprocais | M-TBL+M-DERIV | ✅ |
| SQ01 (tsv/SQRT doc) | ∫√x dx = 2/3·x^(3/2) (2.02-10 sqrt) | M-GOLD+M-DERIV | ✅ |

**Definidas (FTC — G&R 2.02-3/4):**

| Caso | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| ID-1 | ∫₀² x³ | 4 | M-EXAT (antiderivada 4 por FTC + substituição direta) | ✅ |
| ID-2 | ∫₋₁¹ x² | 2/3 | M-EXAT | ✅ |
| ID-3 | ∫₀¹ (3x²+2x) | 2 | M-EXAT | ✅ |
| ID-4 | ∫₁³ (2x+1)³ | 290 ((2x+1)³/8 avaliado) | M-EXAT à mão | ✅ |
| ID-5 | ∫ 4(1+x)^(−2) caso afirmado | fecha exato | M-DERIV | ✅ |
| ID-honestas | ∫₁² 1/x; ∫₀¹ √x | AUSÊNCIA honesta hoje (pipeline não conecta log/potência fracionária aqui) — nota: nintegrate cobre numericamente (§1.21) | — | ⚠️ (§2 ordem 1) |

**Séries (coeficientes de Maclaurin dourados À MÃO):**

| Caso | Esperado | Ver. | Estado |
| --- | --- | --- | --- |
| sen x | x − x³/6 + x⁵/120 + O(x⁷) | M-EXAT (residual tipado BigO via `residual_order_of`) | ✅ |
| cos x | 1 − x²/2 + x⁴/24 + O(x⁶) | M-EXAT | ✅ |
| exp x | Σ xᵏ/k! (termos conferidos um a um) | M-EXAT | ✅ |
| log(1+x) | Σ (−1)^{k+1} xᵏ/k | M-EXAT | ✅ |
| F7 (findings) | BigO sem residual na árvore / truncate sem O(...) / ordem negativa | comportamento auditado pós-F3; regressões ficam nos testes de série existentes | — | ✅ (guardado) |

### 1.13 linalg + linalg-lp — níveis AL/ID-suporte

Testes: `linalg_test.cpp` (436 linhas). Tudo exato (zero float — cabeçalho do arquivo).

| Caso | Entrada | Esperado EXATO | Ver. | Estado |
| --- | --- | --- | --- | --- |
| matriz | from_rows/at/try_at/with_entry | base 1; fora do alcance LANÇA; cópia imutável (pureza) | M-EXAT | ✅ |
| ops | identity, transpose, matmul, dot | entradas conferidas à mão | M-EXAT | ✅ |
| ponte AST | matriz⇄List aninhada | reversível; expressão comum NÃO é matriz | M-EXAT | ✅ (F9 parcialmente aberto nos findings) |
| det 2×2/3×3 | sample | −2; −3; linhas dependentes det=0 PROVADO | M-EXAT à mão | ✅ |
| Bareiss frações | matriz de racionais | 1/210 exato | M-EXAT à mão | ✅ |
| Bareiss bigint | coeficiente > 2^63 | Integer arbitrário sem overflow (=huge·7) | M-EXAT | ✅ |
| sistema 3×3 | old solve_system S1: x+y+z=6, x−y=1, y−z=1 | (3,2,1); posto 3⇒única | M-GOLD(old)+M-SUBST | ✅ |
| sistema fracionário | unique | (−40,63) | M-GOLD+SUBST | ✅ |
| sistema infinito | rank 1 | base do núcleo cols−rank=1 vetor; matvec(kernel)=0 provado | M-EXAT | ✅ |
| inconsistente | 0=2 emergente | Consistency::Inconsistent; sem particular | M-EXAT | ✅ |
| inversão | 2×2 e 3×3 round-trip | matmul(A,A⁻¹)=I | M-EXAT | ✅ |
| singular/potências | inv(singular)=Singular; A³ | decisão tipada; entrada (1,1)=37 | M-EXAT | ✅ |
| rref/LU | pivot columns; LU [[4,3],[6,3]] | lu_solve bate com solve direto | M-EXAT | ✅ |
| zero_test | 0, 7, x | Zero/NonZero/Unknown | M-EXAT | ✅ |
| charpoly/autovalores 1×1,2×2 | diagonal [[7,0],[0,3]]-tipo; irracionais | {(7,e₁),(3,e₂)}; λ irracionais com multiplicity e bases do autoespaço; charpoly √2-entry = nulo honesto | M-EXAT+M-SUBST(Av−I)v=0 | ✅ |
| jordan | autovalor duplo defeituoso | alg. multiplicity 2 | M-EXAT | ✅ |
| eigen ≥3 | cúbico [[1,2,3],[0,1,4],[0,0,1]]-tipo | pairs.empty + failure — GAP declarado (Cardano) | — | ⚠️ (§2 ordem 8) |
| LP simplex | min x+y s.a. x+y≥2, x≤5 | ótimo EXATO 2; vértice verificável à mão | M-EXAT à mão | ✅ |
| LP estados | instâncias inviável/ilimitada | Infeasible/Unbounded nomeados | M-EXAT | ✅ |
| solve linear/quadráticas | 2x+6=0; x−5=0; x²−1 | −3; 5; {−1,1} com M-SUBST | M-GOLD(old expression_solve) | ✅ |
| goldens old solve | 3x−9; −4x+12; x²−5x+6; x²+2x+1; x³−6x²+11x−6; x³+x²−4x−4 | raízes {3},{3},{2,3},{−1},{1,2,3},{−2,−1,2} | M-GOLD | ✅ |
| raiz radical | x²−2 | (1/2)·√8 exato — **normalização √8→2√2 pendente** | M-EXAT | ✅⚠️ cosmetic gap |
| complexo | x²+1 | par ±i em complex_number(0,i); domínio Real ⇒ proven_empty | M-EXAT/M-GOLD(COMPLEX_VALIDATION) | ✅ |
| grau ≥5/Cardano/Ferrari | x⁵−1; x³−x−1 | NotSupported honesto (Cardano/RootOf fora) | — | ⚠️ (§2 ordem 8) |
| interseção | x²−1=0 ∧ x−1=0 | {1} exato | M-EXAT | ✅ |
| sistemas múltiplos | 3×3 S1 again | UMA ligação multipla (3,2) | M-GOLD | ✅ |
| paramétrico | a·x+b=0 | NotSupported honesto (gap vs old) | — | ⚠️ (§2: após L9/L8) |
| projeções | solve_values/find_instance/reduce_equations | vetorial; testemunha satisfaz; disjunção EvOr | M-SUBST | ✅ |
| F8/F9 | unique()==true com NotSupported; try_matrix relê List de soluções; substitute ausente | findings CRÍTICO/ALTO — corrigir junto do gap substitute público | — | ⚠️ |

### 1.14 solver-symbolic — níveis AL

Cobertura pública exercida por `api_shape_test.cpp` (o binário numeric_solver_test explicitamente
cede o solver ao dono do módulo). Núcleo REAL desde Fase 5a (goldens acima valem para cá também).

| Caso | Entrada | Esperado | Ver. | Estado |
| --- | --- | --- | --- | --- |
| superfície | cond_equal/is_conditional/cond_and/or/not; format dump estável | tipos relacionais | M-EXAT | ✅ |
| RootOf | root_of(x⁵−x−1, 3) | nó próprio; invariante; prefixo dump; rebuild inválido violando invariante | M-EXAT | ✅ |
| solve genérico | x²−1, SolveMode::Generic, domínio Real, Radicals | 2 soluções, status Complete | M-SUBST | ✅ |
| BranchLimited | nome do status "branch-limited" | ramo principal de inversa = estado nomeado | M-EXAT | ✅⚠️ (ramo real = §2 ordem 6) |
| políticas | ClosedFormPolicy RootObjects/Cubics/Quartics mapeiam nomes | enum pronto; algoritmo ausente | — | ⚠️ (§2 ordem 8) |
| núcleo isolado | numeric::bounded_roots / bracketed_root em api_shape | stub isolado vazio/não-convergido (pin de fronteira) | M-EXAT | ✅ |
| substituição | validar raiz exige substitute() público no core | HOJE: subst privada nos testes; substituir por API quando existir | — | ⚠️ finding F8/F10 |

### 1.15 numeric-solver / numeric-methods — níveis ID/IA/V

Testes: `numeric_solver_test.cpp` (349 linhas). Fronteira híbrida da spec: toda cota é DADO.

| Caso | Entrada | Esperado | Ver. | Estado |
| --- | --- | --- | --- | --- |
| V-rastreio | símbolo livre | !trustworthy; BoundKind diagnosticável | M-COTA | ✅ |
| V-exatas | 1+1/3; (1/2)³; sen(0) | 4/3, 1/8, 0 com prova Rigorous/exact | M-EXAT | ✅ |
| V-bisseção | raiz de x²−2 em [-2,2] | convergida, cota **Rigorous**, erro ≤ 1e-15; ≈1.414213562373 em 12 dígitos | M-COTA+M-HOST | ✅ |
| varredura | x²−2 completa (2 raízes, ambas Rigorous, negativo alcançada); x³−2x−1 (3 raízes = grau ⇒ completa; −1 EXATA; φ e conjugada em 1e-10) | completude só quando raízes==grau | M-COTA+M-HOST(1e-10) | ✅ |
| incompletos | cardano-root caso; (x−1)² dupla | incomplete honesty: completude NÃO alegada | M-COTA | ✅⚠️ (Cardano §2 ordem 8) |
| Newton | busca local | Converged com cota **Unknown** (nunca Rigorous por amostragem); φ em 1e-9 | M-COTA | ✅ |
| ausências | sem mudança de sinal; transcendental; sistema; nroots(sen x) | GoalNotReached/failure declarados | M-EXAT | ✅ |
| somas finitas | Σ_{k=1..10}2^k=2046; 2+4+..+10=30; soma vazia=0; 5!=120 | exatos com convergence_verified+Direct | M-EXAT à mão | ✅ |
| somas infinitas | Σ divergente/opaca | Failure+!verified; NotConverged — aceleração (Euler–Maclaurin/Wynn/AlternatingSigns) = GAP src/numeric/sum.cpp:6 | — | ⚠️ (§2 ordem 9) |
| Simpson | ∫₀¹sen x ≈ 0.459697694 (tol 1e-9, cota Estimated); ∫₀¹x²≈1/3 (1e-7) | ref: Taylor à mão sen(1)=1−1/6+1/120−… | M-HOST+M-COTA | ✅ |
| singularidades | ∫₀¹1/x polo borda; ∫₋₁¹1/x² interior | Diverged / NonIntegrableSingularity + warning InteriorSingularity como DADOS | M-EXAT | ✅ |
| caixa-preta | nintegrate_black_box(sen) [0,1] | ≈0.459697694 em 1e-9 | M-HOST | ✅ |
| contorno | nintegrate_contour(1, ..., i-path) | ausência declarada (núcleo sem avaliação complexa) | M-COTA | ⚠️ (§2 ordem 6-dependente) |
| limites dependentes | multi-range ∫∫ sen com borda X() | failure declarado — GAP src/numeric/integrate.cpp:13 | — | ⚠️ **+ decisão §3 IntegrateOverRegion** |
| otimização | pattern-search min (x+y)² de (1,1); n_minimize (x−3)²; max 3−x² | Local+Converged, cota Unknown, ≈0/0/3 em 1e-7; ponto 3±1e-6 | M-HOST(1e-7)+M-COTA | ✅ |
| restrições | min x² s.t. x<1 | ausência estruturada (nunca mínimo inviável silencioso) | M-EXAT | ⚠️ (§2: fora da trilha atual) |
| RK4 | y'=y, y(0)=1, passo 1/50 → y(1)=e | 2.718281828±1e-7; reached=1 exato; 51 nós racionais; y(½)≈1.648721271±1e-7 | M-HOST(1e-7)+M-EXAT | ✅ |
| ODE estados | condição faltante; forma fora de escopo; y'=−1/x² em [−1,1] | InvalidArgument tipado; ausência com motivo; StepTooSmall com solução parcial preservada | M-EXAT | ✅ |
| ODE gaps | sistemas acoplados; ordem≠1; Adams/BDF/extrapolação | GAP src/numeric/ode.cpp:12 | — | ⚠️ (§2 ordem 10) |
| interpolante | sem nós / componente inexistente | EXPECT_REJECT na fronteira | M-EXAT | ✅ |

### 1.16 Operações sem dona de teste dedicado (cobertura cruzada)

| Operação | Onde é exercitada | Estado |
| --- | --- | --- |
| `Operation::IntegrateOverRegion` (enum engine/status) | registrado/nomeado ("integrate_over") em status.cpp; implementações reais em nintegrate (bordas constantes) | ⚠️ **decisão §3**: API dedicada ou remover do enum |
| `integrate_definite(multi-ranges)` | api_shape (shape) + ausencia honesta em integral_series | ⚠️ limites dependentes |
| `nintegrate` IteratedRange externo→interno | teste nested (failure declarado) | ⚠️ |

---

## 2. Ordem de implementação sugerida dos gaps

Dependências do docs/integracao_roadmap.md: L6 destravada (transcendentes completos ✅);
par L8/L9 começa pela divisão; Hermite/Risch exigem documento de design aprovado antes
(decição do usuário). Numeração = fila única; paralelizáveis marcados ⇄.

| # | Item | Pré-requisito atendido? | Referências |
| --- | --- | --- | --- |
| 1 | **Fechar definidas elementares**: ligar primitivas já testadas (log, potências fracionárias) ao pipeline `integrate_definite` (hoje ∫₁²1/x e ∫₀¹√x devolvem ausência) | ✅ (I existe) | §1.12 ID-honestas |
| 2 | **L9 — divisão imprópria no pipeline de integrate**: grau(num)≥grau(den) ⇒ polynomial_quotient+remainder automático antes de L8 — ✅ IMPLEMENTADO (lote implementacao-ampla, commit 5039528) | ✅ (F3 existe) | roadmap #9 |
| 3 | **L8 — frações parciais gerais**: sobre Q (Ruffini ok), decomposição completa p/ denominadores fatorados; consome L9; publica restrição de domínio via canal do finding F4 — ✅ IMPLEMENTADO parcial (cover-up lineares + quadrática única com √(4AC−B²) racional; múltiplas quadráticas seguem gap; commit 5039528) | ✅ (L1 done; #2 acima) | roadmap #8; §1.6 F4 |
| 4 | **L7 — integração por partes** heurística LIATE determinística: P(x)e^{ax}, xⁿln x, P(x)trig — ✅ IMPLEMENTADO (LIATE determinístico; commit 5039528) | ✅ (L2/L3 estáveis) | roadmap #7; G&R 2.322–2.323, 2.72x, 2.83–2.85 |
| 5 | **L6 — substituição trigonométrica** formas √(a²−x²), √(x²+a²), √(x²−a²) (+rota alternativa senh via factories prontas) — ◑ IMPLEMENTADO-NÚCLEO: PROVAS das formas √ (UNIDADE 3: `integ_radical.*`) **+ LINHAS √-quadráticas log/asin-form (UNIDADE 6, com fix de expoente negativo no provador — S^{n−q} preservado); recorrências trig/hiperbólicas da UNIDADE 5; sub-lotes U7b/7e, U7c/7d e U7e já entregues (recíproca distribuída + IBP-alone; hiperbólicas definicionais + dual-base + produto-soma; ANTIDERIVAÇÃO POR FECHAMENTO DE ÓRBITA com Gauss exato em Racionais via kernel compartilhado rat_gauss_solve — SR-68..73 resolvidos) — amostra **76/89 = 85% ≥ META 80%** re-medido nesta árvore; retails residuais seguem a fila U7 (parte cíclico trig-exp SR-68..73 → projeção ≥80%; design: docs/notes_unit7_design.md; inventário: docs/residual_inventory.md) | ✅ (transcendentes done) | roadmap #6; tools/gr_sample.tsv |
| 6 | **L10 — Euler/algebrógicas racionais** (fase exploratória, após L6 estável) — ◑ base preparada: torres/lei de expoentes da UNIDADE 2 servem de alicerce para raízes de quadrática | #5 | roadmap #10 |
| 7 | **Ramos de inversas**: arcsin(sin x)=x por ramos (intervalo principal); arccos(0)=π/2 conectando constante pi às identidades; solves com BranchLimited real | independentes dos itens 2–6 (podem andar ⇄ com 4–6) | INVERSE_TRIG_VALIDATION.md; §1.9 |
| 8 | **Cardano/Ferrari + eigen≥3 + normalização radical**:ClosedFormPolicy Cubics/Quartics implementado; resolver cúbicos p/ eigen de grau 3; √8→2√2; quínticos ⇒ RootOf coerente — ◑ PARCIAL (Cardano/Ferrari/RootOf k=0..deg−1 implementados, commit 58eab0b; eigen≥3 e normalização radical seguem gap) | independentes (⇄) | §1.13/§1.14 gaps |
| 9 | **Relações complexas via i**: e^{ix}=cos x+i·sen x, √(−1)=i com Complex completo no núcleo; desbloqueia nintegrate_contour — ◑ PARCIAL (Q(i) fechado em expand/conjugate/abs exatos, docs/complex_analysis.md + commit 5c12346; relações transcendentes e contorno seguem gap D1–D9) | depende de Complex no core (decisão de superfície — NÃO criar header novo: usar API existente ou gap) | COMPLEX_VALIDATION.md; docs/complex_analysis.md |
| 10 | **Somas infinitas aceleradas**: Euler–Maclaurin/Wynn/AlternatingSigns com convergence_verified honesto | independentes (⇄) | §1.15 |
| 11 | **ODE acoplado + ordem>1 + Adams/BDF**; otimização com restrições | independentes (⇄) | src/numeric/ode.cpp:12 |
| 12 | **Hermite Reduction** — SOMENTE APÓS documento de design aprovado pelo usuário | #3 maduro + fatoração Q | roadmap #11 |
| 13 | **Risch** — FORA DE ESCOPO ATUAL; decisão dedicada do usuário | 1–12 maduros; equivalent algebricamente completo | roadmap #12 |
| — | Transversal: `substitute()` público no core (elimina subst privada dos testes, fecha F8), propagate-failure em compose/nest (F13), converter BoundedValue→Approximation (F10) | decisões de API pequenas | findings |

Cada item vira missão própria com ciclo revisor→mantenedor, portões verdes (§ mission_rules),
commit atômico, e novos asserts dourados adicionados ÀS tábuas deste plano marcados [REAL-testado].

---

## 3. DECISÕES PENDENTES do usuário

| ID | Decisão | Contexto | Opções | Impacto no plano |
| --- | --- | --- | --- | --- |
| **D02-a/b** | Promover o cancelamento racional (`canon_rat_functions_equal`) ao `equivalent()` PÚBLICO? | Hoje equivalent() nega x/x≡1 (D01) e A05/A06 por contrato de domínio; o cancelamento existe e prova L1–L4 internamente. Promover torna A05/A06 `[REAL-testado]` na matriz pública | (a) manter contrato estrito + domain-report; (b) promover com restrição de domínio retornada (resolve F4 junto); (c) promoting só sob DomainPolicy::CommonDomain | Se (b)/(c): linhas A05/A06 e D02 migram para ✅ e L8 ganha base pública mais forte |
| **D02-c** | Renomear módulo `poly-canon` → `canonical-kernel`? | O módulo contém poly_canon.cpp+E trig_identities.cpp; o nome atual esconde as identidades | rename em tools/modules.manifest + CMakeLists (tocar os dois juntos, âncoras mínimas) + docs | Puramente organizacional; não altera tabelas — RESUELTO: DEC-08/OPCAO_A aplicada (label do manifest = `canonical-kernel`; nomes de arquivo preservados) |
| **D03** | `IntegrateOverRegion`: criar API dedicada ou remover do enum `Operation`? | A operação existe no enum/status mas as implementações reais (nintegrate multi-range, integrate_definite) não a usam; limites dependentes são GAP | (a) API dedicada integrate_over(expr, regions,...) com status tipado; (b) remover do enum e manter só as funções atuais; (c) manter enum órfão | Define se §1.16 vira tabela de caso formal ou desaparece |
| **D04** (herdada) | Double-policy opcional para avaliadores numéricos (F10)? | sqrt(2)/cos(1) hoje = ausência por design D29 | manter ilha / converter explicitamente | Só se o alvo embarcado permitir |

---

## 4. Apêndices de rastreabilidade

### 4.1 Fontes primárias consultadas (mission_rules §fonte)
- C:/dev/algebra_old: FORMULA_MANIPULATION_TEST_MATRIX.csv (A01–A07, E6, R27–R32, S01–S05, T008/T01,
  NS-04..07, D01–D04, EQ/PL), algebra/tests/* (expression_solve_tests, equality_polynomial, solve_system),
  SQRT_/INVERSE_TRIG_/COMPLEX_VALIDATION.md, GENERAL_FORMULAS_INTEGRATION.md, formulas_gerais_2_02.tsv.
- docs/reference/integral_tables/pagina_0032–0296.md (G&R versionado, commit 92df23d).
- docs/module_interaction_findings.md (F1–F13; F4/F8/F9/F10/F12/F13 citados neste plano como gaps de interface).

### 4.2 Estado dos gates (referência para quem implementar os gaps)
Todo lote novo deve entregar: suíte ctest 100% no build-dir de missão + modo default sem warnings,
`python tools/function_length.py --check`, `tools/module_budget.sh --check` (< 200 KiB/módulo),
e este plano atualizado marcando cada caso implementado como [REAL-testado] com seu G&R/matriz ID.