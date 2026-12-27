# Domínio solver — Guia de Testes

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: flag SHC-110 é **doc-only** (ausente de `tests/`); D28 já fechou em 26/dez.

Este guia cobre a família **`solver`** do ctest SymMath: os nove arquivos em `tests/` registrados
com `SYM_MATH_REGISTER(<nome>, "solver", …)` e compilados no binário `symmath_math_solver`.
As regras de nomenclatura/metodologia que eles seguem estão em [`tests/CONVENTIONS.md`](../../tests/CONVENTIONS.md)
(R1 IDs `snake_case`, R2 nomes de suíte são âncoras, M1 esperado calculado por outro meio,
M2 tolerâncias canônicas no harness, M3 recusa é afirmação tipada, A5 status antes de valor).

## O que a família protege

- **`solve` simbólico exato.** Radicais e frações fecham por *igualdade estrutural* (zero
  tolerância); avaliação decimal usa `kTol = tol_decimal` (1e-10). Cardano para cúbicas,
  Ferrari/resolvente para quárticas e `root_of(...)` (nó `RootOf` tipado com polinômio + índice
  inteiro) quando o grau não tem radicais fechados — Abel-Ruffini vira ausência nomeada.
- **EDO exatas por classe** (`src/solver/ode_exact.cpp`): integração direta, separáveis (com
  soluções singulares recuperadas por prova), linear por fator integrante, coeficientes constantes
  homogêneos/não-homogêneos, IVP, variação de ordem ≥3 e funções especiais definidas pela própria
  EDO (Bessel/Airy). Cada caso é **gerado por construção** (escolhe-se `y(x)` e deriva-se a EDO),
  logo o esperado é exato por derivação independente.
- **Sistemas lineares simbólicos** (DEC-27): Cramer/RREF com det ≠ 0 publicado como condição.
- **Camada numérica com cota rastreada**: bisseção com cota `BoundKind::Rigorous` demonstrável,
  Newton honestamente `Unknown`, Simpson/Adams/RKF com `Estimated`, RK4/Dormand–Prince multistep
  com estudo de ordem por refinamento. Princípio do módulo: *número sem cota de erro não existe*.
- **Otimização local** (busca por padrão, escopo declarado, valor sem alegação de otimalidade).
- **Funil `solve → substitute` e recusa honesta**: toda ausência carrega canal explícito —
  `SolveStatus` (`Complete`/`BranchLimited`/`Unknown`), `FailureKind`, `SolutionSet::proven_empty()`,
  `SolveProvenance{status,failure,conditions}` e `ProjectionStatus`. Vazio mudo é falha de teste.

## Tabela das suítes

| Nome registrado (`SYM_MATH_REGISTER`) | Arquivo | Alvo ctest | Escopo |
|---|---|---|---|
| `numeric_layer_c33` | `tests/numeric_layer_c33_test.cpp` | `math_solver` | camada numérica (tsv ciclo-33): integrais/somas/raízes pinadas como-medido |
| `numeric_layer_c34` | `tests/numeric_layer_c34_test.cpp` | `math_solver` | superfícies residuais (tsv ciclo-34): brackets de polo, guard-de-massa, witness eigen |
| `numeric_solver` | `tests/numeric_solver_test.cpp` | `math_solver` | raízes/somas/quadratura/otimização/ODE com rastreio de erro (4 famílias de integradores) |
| `solver_funnel_c29` | `tests/solver_funnel_c29_test.cpp` | `math_solver` | funil `solve → substitute`: perdimento da projeção, single-pass, bordas `DUPFROM` |
| `solver_ode_exact` | `tests/solver_ode_exact_test.cpp` | `math_solver` | resolutor simbólico de EDOs (EDO-006 fases .1–.6 + EDO-009 fatia-1) |
| `solver_ode_pitagorico` | `tests/solver_ode_exact_test.cpp` | `math_solver` | segundo registro no mesmo TU: oráculo pitagórico/equivalência (SHC-109v2) |
| `solver_cases_c17` | `tests/solver_ode_exact_test.cpp` | `math_solver` | terceiro registro: linhas dependentes do card SHC-110 (PENDENTE até arbitragem) |
| `solver_quartic_factor` | `tests/solver_quartic_factor_test.cpp` | `math_solver` | quárticas redutíveis sobre ℚ (GAP-AJ/SHC-065) + acessor privado de fatores (DEC-63) |
| `solver_solve` | `tests/solver_solve_test.cpp` | `math_solver` | núcleo simbólico do solver: ~120 grupos (Cardano/RootOf, trig, radiciais, sistemas, exp/log/pow) |
| `solver_systems_multi` | `tests/solver_systems_multi_test.cpp` | `math_solver` | PINs esperados-falhar-até-arbitragem SHC-169/SHC-168 (mesa-do-dono) |
| `special_functions` | `tests/special_functions_test.cpp` | `math_solver` | EDO-008: funções especiais definidas pela própria EDO (Bessel/Airy/modificada) |

Todos saem pelo mesmo alvo: `ctest -R math_solver` (`add_test(NAME math_solver COMMAND symmath_math_solver solver)`).
Filtrar uma suíte específica é possível porque o runner filtra por nome registrado.

---

## `tests/numeric_layer_c33_test.cpp` — suíte `numeric_layer_c33`

Conversão-a-regressão da camada numérica medida pelo ciclo 33. Regra do arquivo (§7): todas as
linhas foram **re-medidas localmente contra lib PRISTINA** (`git archive HEAD`), então os pinos
afirmam o MEDIDO, nunca o formato suposto do TSV. Exclusões críticas declaradas no cabeçalho: os
casos SHC-176/177/178 ficaram fora porque o fix estava EM ANDAMENTO (pinná-los congelaria
comportamento defeituoso). Dedup repo-wide é documentado linha-a-linha no cabeçalho.

### `c33_refusas_de_integais_por_teto`
Por que: integrais sem primitiva certificável precisam devolve ausência tipada, não palpite
(`FailureKind::ResourceLimit` + `NumericWarning` nomeados).

| Entrada | Esperado | Por quê |
|---|---|---|
| ∫₀⁴⁰ eˣ | `EvaluationLimit` + `ResourceLimit`, `!trustworthy()` | orçamento REAL esgota antes da montagem |
| mesmos avisos | `SlowConvergence` ∧ `GoalAboveWorkingPrecision` | recusa vem COM aviso nomeado (M3) |
| ∫₀¹ 1/√x | `EvaluationLimit` + `ResourceLimit` | raiz profunda fora da certificação (gap declarado no header) |

### `c33_refusas_de_dominio_e_intervalo`
| Entrada | Esperado | Por quê |
|---|---|---|
| ∫₁¹ x | `NotConverged` + `NotSupported`, `evaluations == 0` | intervalo de largura nula recusado SEM gastar amostras |
| ∫₁⁰ x | `NotConverged` + `NotSupported` | limites invertidos na porta direta (OBS-d medido) |
| breakpoints `[1/2]` | recusado, `evaluations == 0` | breakpoints ainda não consumidos: gap declarado do header |

### `c33_assimetria_de_diagnostico`
Mesma entrada (∫₁⁰ x) pelas DUAS portas: `definite_integral` devolve `InvalidArgument`
tipado enquanto a rota direta devolve `NotSupported` — assimetria OBS-d pinada para que ninguém
"normalize" os dois canais. Inclui `EXPECT_REJECT(bracketed_root(x²−2, x, π))` (estimativa
irrACIONAL é recusada com nome).

### `c33_ausencias_de_somas_e_varreduras`
| Entrada | Esperado | Por quê |
|---|---|---|
| Σ(1/2)^k, k=70..∞ | `NotConverged` + `NotSupported`, sem `convergence_verified` | expoente além do cap `exact_power` 64 ⇒ reach-cliff (OBS-c) |
| Σ e^(−k), k=1..∞ | ausente | termo transcendental fora de `eval_exact` (aceleração cobre ℚ) |
| n_roots(3^60·x²+x+1) | roots=0, `ResourceLimit` | box de Cauchy com `bit_length > 40` = inviável declarado |
| `find_root_bracketed(tan x, [0,3])` | ponto vazio + `NotSupported` | controle SONORO: tan não é amostrável em ℚ |

### `c33_contidos_de_quadratura`
Esperado por outro meio: ∫₀³¹ sin x = 1 − cos(31) ≈ 0.0852576421954687 confere dentro de janela de
12 casas; ∫₀¹ x² ≈ 1/3 dá paridade com o `integrate` simbólico (cross-suite documentada). Ambos
publicam `Converged` com `BoundKind::Estimated` — quadratura nunca alega prova.

### `c33_caixa_preta_e_magnitude`
`n_integrate_black_box(x²)` fecha no MESMO contido estimado (canal idêntico ao simbólico);
∫₀¹ 1e12·x = 5e11 fica contido com 8 dígitos, com nota registrada de que o modelo de erro estático
não escala com magnitude (gap informacional).

### `c33_soma_finita_exata_grande`
Σ1/k² para k=1..100 deve sair `HugeRational` **Rigorous err=0 BYTE-A-BYTE** igual ao `Fraction` do
host (numerador/denominador escritos à mão no teste). Π(k−1), k=1..10 vale zero EXATO verificável —
fator-zero capturado sem recurso a ausência.

### `c33_trajetoria_exata_e_leitura_defensiva`
`n_value(1/3+1/6, 16)` fecha Rigorous com valor exato 1/2; `trusted_value(Approximation{})` devolve
`nullopt` — neutralização do "zero mágico" do default (DEC-07=B).

### `c33_paridade_e_ordem_cross_form`
0.1+0.2 ≈ 0.3 sob tol 1e-12 e 1e-15 é verdadeiro, sob 1e-17 é falso (|diff| = 5.6e-17 medido);
`compare_values(1/3, ~0.3)` = `NotComparable` (filosofia: sem ordem sobre aproximado); round-trip
`is_approximate/approximate` preserva payload idêntico.

### `c33_raizes_completas_medidas`
x²+4 ⇒ par ±2i completo (`complete == true`, re=0 confiável, im≠0 confiável); x³−x ⇒ 3 raízes
{-1,0,1} pós-deflation com Σmultiplicidades == grau.

### `c33_degradacao_honesta_e_precisao_visivel`
Newton em x² devolve testemunha `BoundKind::Unknown` com `trusted_value` ABSENT (degradação
honesta, jamais zero silencioso); `working_digits = 20` (> cap 16) mantém Converged MAS publica
`GoalAboveWorkingPrecision` visível — degradação reproduzível deterministicamente (OBS-a).

---

## `tests/numeric_layer_c34_test.cpp` — suíte `numeric_layer_c34`

Superfícies residuais do ciclo 34. Dois desvios TSV→MEDIDO foram corrigidos para o medido (rotular
"diverged/invalid" quando o canal mediu exatamente isso), registrados como REFUSED-HONEST-MAPPING.
Exclusões: SHC-179/SHC-180 aguardam arbitragem do dono; SHC-178-i (subnormal) tem a mesma raiz dos
casos 178 excluídos.

### `c34_brackets_de_polo_recusa`
Guard-post-fix: brackets que cruzam um POLO (equação sem raiz) devem recusar com canal tipado.
Entrada 1/(x−1/3) em [0,1] e cinco pontas 1/3 − 10^(-escala) (escala 6,9,12,13,14): todas exigem
`failure == InvalidArgument` e testemunha SEM confiança (`Bound != Rigorous`). Motivo: flip-de-sinal
de polo não é evidência de raiz; k ≥ 16 ficou fora por depender do card SHC-179.

### `c34_controles_drift_zero_verdes`
Negativo-drift: entradas legítimas continuam PROVANDO.
- 1e12·(x−2/5) em [0,1]: continua `Rigorous` e 2/5 cai dentro de testemunha±err (medido 8.88e-17).
- ∫₋₁₀¹⁰ e^(−1e6·x²): Converged/Estimated e o valor bate com √π·10⁻³ ≤ 1e-12 (mpmath dps=60).

### `c34_multipolos_honestos`
I_H 1/(x²−1/16) em [−1,1] → `Diverged` correto matematicamente (dois polos interiores; o WL
diverge também — `Integrate::idiv`). Atenção semântica: o **valor principal de Cauchy existe e NÃO
é nulo** (`PrincipalValue -> True` dá `−Log[625/81] ≈ −2.0433`), logo o rótulo `Diverged` aqui não
deve ser lido como "simétrico ⇒ cancela";
I_I (x−1/3)⁻² em [0,1] → `EvaluationLimit` + `SlowConvergence` (sem `Covered-0` falso).

### `c34_parametrica_livre_honesta`
I_J ∫ a·x com `a` símbolo livre → ausência tipada (símbolo fora de `eval_exact`; rótulo divergente
é a assimetria OBS-d registrada, não fabricação de valor); n_roots(a·x−1) → `NotSupported`
(multivariado fora da porta).

### `c34_irma_nroots_porta_validacao`
n_roots(1/(x−1/3)) recusa na PORTA (`canon_polynomial`) — a validação é hoje a defesa contra
flip-de-polo na grade. Sanidade x²−1: duas raízes ±1 com `error.is_zero()` (porta-fechada não
quebra legítimos).

### `c34_witness_eigen_por_substituicao`
Especificação verificada POR SUBSTITUIÇÃO (M1): para A = [[2,1],[1,2]] os autovalores publicados são
exatamente {1,3} na ordem estrutural e as bases geométricas (1,−1) e (1,1) conferem com
(A−λI)v = 0 em inteiros — verificação manual escrita no teste, não lida do motor.

---

## `tests/numeric_solver_test.cpp` — suíte `numeric_solver`

Módulo mais antigo da família: organiza-se por `scenario("nome", fn)` (pré-R1), não por
`group(...)`. Cabeçalho declara a política: *número sem cota de erro não existe*; tolerâncias
explícitas da spec — inteiro/racional **exato**, decimal/trig 1e-10, derivada/integral/raízes
numéricas 1e-7, complexo 1e-6 — e comparações sempre por **janelas racionais exatas**
(`approx_value`, `rational_near`), nunca double solto.

### Núcleo: aproximações, raízes e busca local
| Scenario | Entrada → esperado | Por quê |
|---|---|---|
| `aproximacoes_rastreadas` | `n_value(x²,16)` não confiável; `1+1/3 = 4/3` Rigorous; `cos(1)`/`sqrt(2)` = ausência; `n_value(1,0)` rejeitado | trajetória exata dobra, transcendental não fabrica precisão (D10/D29); V002: 0.1+0.2 visível só sob tol estreita |
| `raizes_numericas` | bisseção x²−2 em [1,2] converge com cota ≤ 1e-15 e ≈1.414213562373 | borda de sinal trocado dá cota DEMONSTRÁVEL |
| `varredura_de_sinais` | x³−2x−1 ⇒ 3 raízes completas: −1 exata + φ e sua conjugada em 1e-10 | distintas == grau ⇒ completude provada |
| `raizes_incompletas_honestas` | x³+x+1 ⇒ raiz real ≈ −0.6823278 e `complete == false`; (x−1)² ⇒ completo pós-deflation com multiplicidade 2 | complexas invisíveis não podem ser ignoradas em silêncio |
| `busca_local_e_ausencias` | Newton de partida 2 acha φ com cota `Unknown`; bordas mesmo sinal ⇒ ausência; cos(x)−x ⇒ recusa; bordas invertidas ⇒ `EXPECT_REJECT` | Newton não tem cota posterior justificada |
| `pares_complexos_exatos` / `_generalizados` | x²+1 ⇒ ±i EXATAS; x²+4 ⇒ ±2i; (x−1)²+4 ⇒ 1±2i; x²+2 (√8 ∉ ℚ) permanece AUSENTE | fórmula fechada do par conjugado quando √(−disc) ∈ ℚ; fora de ℚ não há aproximação silenciosa |
| `pins_grau_tres_e_projecao` | (x²+1)(x−1) expõe só a raiz 1, completude não alegada; `bounded_roots_outcome` permanece real-only | fronteira pinada de alcance |

### Somas (NUM-02) e quadraturas
| Scenario | Casos representativos | Por quê |
|---|---|---|
| `somas_finitas_exatas` | Σ2^k, k=1..10 = 2046 exato; 2+4+…+10 = 30; soma vazia = 0; 5! = 120 | esgotamento da lista É a prova |
| `somas_ausentes_honestas` | Σ1/k³ infinito ⇒ ausência; parcela `sin(k)` aborta; índice não-símbolo ⇒ `EXPECT_REJECT` | limites infinitos pedem aceleração (gap declarado) |
| `num02_alternating_signs` | Σ(−1)^(k+1)/k converge, método declarado `AlternatingSigns`, cota `Estimated`, centro ≈ ln2 | extrapolação ε não entra como gate em alternante lenta |
| `num02_dois_metodos_concordam` | Σ(−1/2)^k nas rotas AlternatingSigns e Wynn: centros concordam dentro das cotas somadas e batem com −1/3 à mão | M1: dois métodos independentes |
| `num02_wynn_e_ratio` | Σ(1/2)^k ≈ 1; Σ k/3^k ≈ 3/4 (constantes à mão) | razões monotonamente decrescentes cotam a cauda |
| `num02_divergencia_mensurada` | Σ k e Σ(−1)^k·k ⇒ `Diverged` + `FailureKind` | Leibniz falha sem monotonicidade |
| `num02_lacunas_e_escopos_ausentes` | Euler–Maclaurin pedido explicitamente permanece ausência; `n_product` infinito fora de escopo | gaps declarados |
| `integrais_adaptativas` | ∫₀¹1/x ⇒ `Diverged`; ∫₋₁¹1/x² ⇒ `NonIntegrableSingularity` + aviso; contorno complexo ⇒ ausência; multi-range ⇒ gap | singularidade vira DADO |
| `bug18_janela_larga_convergente` | ∫₀¹⁰⁰⁰ e^(−x) ≈ 1 convergindo; controles: polos verdadeiros seguem `Diverged`/singularidade | BUG-18: critério local antigo era insatisfatível por ruído em janelas largas |
| `integrais_improprias_certificadas` / `_controles` | ∫₂³ln(x²−4) ≈ 0.502012117691 e ∫₀¹ln x = −1 certificados; 1/√(1−x²) nas duas bordas ⇒ `EvaluationLimit` honesto | escada de cortes geométricos; subclasse não certificada não finge convergência |

### Sistemas, conversores e leitura defensiva
| Scenario | Casos | Por quê |
|---|---|---|
| `sistemas_diagonais_e_produtos` | sistema diagonal {x=2,y=3} com testemunhas exatas; produto cartesiano {x²−4}×{y²−4} = 4 pontos completos | redução coordenada, sem palpite acoplado |
| `sistemas_ausencias_honestas` | {x²+1,y²+1} sem solução real; sen system ⇒ `NotSupported`; x=1 ∧ x=2 conflitam ⇒ recusa | vazio não é mágico |
| `gr_f10_*` | `BoundedValue` default converte em AUSÊNCIA; identidade do conversor `error = (upper−lower)/2` vale EXATA em ℚ; dígitos ≤ 0 e estimativa irracional ⇒ `EXPECT_REJECT` | F10: canal triplo distinguindo vazio × não-suportado × válido |
| `num05_conversor_preserva_boundkind` | `approximation_of` preserva `Rigorous`/`Estimated`/`Unknown`; conversor canônico DEC-07 (alias legado eliminado); adversariais (convergido sem proveniência, pontas irracionais) devolvem ausência | DEC-07=B: promoção de prova é proibida |
| `num05_canal_triplo_de_falha` | x²+1 vazio-suportado vs sen x não-suportado; borda ∉ ℚ ⇒ `NotSupported`; limites invertidos ⇒ `InvalidArgument` | três motivos distintos, todos tipados |
| `num05_leitura_defensiva_anti_zero_magico` | `trusted_value(default)` = `nullopt`; aproximação confiável expõe 4/3 | zero mágico neutralizado na leitura |

### Integradores ODE (quatro famílias + regressões)
Padrão comum: alvos analíticos fechados (`e`, `e^-1`, `e^-2`, cos/sen) obtidos externamente
(mpmath dps≥60 truncado em 15–16 casas), nós com `BoundKind::Unknown`, determinismo campo-a-campo.

| Bloco | Cobertura representativa | Por quê |
|---|---|---|
| `ode_rk4`, `ode_limites_tipados` | y'=y, y(0)=1 passo 1/50 ⇒ y(1)=e em 1e-7, 51 nós racionais; condição faltante ⇒ `InvalidArgument`; y'=−1/x² ⇒ `StepTooSmall` com parcial preservada | estados explícitos, nunca crash nem resultado parcial silencioso |
| `edo003_convergencia_rk4` | erro ≤ teto de Taylor independente 3/(40·d⁴) e razões err(h)/err(h/2) > 10 para d = 10,20,40,80 | ordem global 4 provada por refinamento (ordem ≤ 3 daria ≤ 8) |
| `edo002a_interpolacao_retrograda`, `_nos_degenerados` | marcha 0→−1: reached = −1 exato, y(−1) = e^-1; nó único e nós não-monotônicos ⇒ `EXPECT_REJECT` | regressão: interpolate punha domínio vazio |
| `edo001_adaptativo_*` | DOPR5(4): y'=−2y ⇒ e^-2; invariante x²+y²=1 em TODOS os nós (fato geométrico); rigidez severa λ=−3000 sob teto ⇒ parada tipada; abs_tol=0 ⇒ `InvalidArgument` | conservacionismo geométrico + honestidade de rigidez |
| `edo004_dense_hermite` | y(1/4)=e^{1/4} fora da grade em 1e-4; retrogrado também; fora do domínio segue recusado | resto Hermite cúbico < 1e-6; a corda velha daria ~8.5e-3 (controle eliminatório) |
| `ado007_*` (16 cenários) | PECE AB4/AM4: 101 nós uniformes, y(1)=e^-1; isolamento y'=2x ⇒ y(1)=2 em 1e-12; razões de refinamento entre 10 e 32 (≈16 ⇒ ordem 4); polo em meio-corrida ⇒ `StepTooSmall` com nós estritamente anteriores; **julgador S4** recalcula derivada por stencil centrado de 5 pontos e confere y'+y=0 ≤ 1e-7 — série fabricada com offset +1/1000 PRECISA reprovar | cobertura só conta quando demonstrada falhando sob perturbação |
| `rmult_*` (9 cenários, DEC-35) | tabela de Fehlberg transcrita e provada por identidades racionais (soma de linha = abscissa, Σb=1, momentos; armadilha 12/13 ≠ 12/16); ordem empírica com razões entre 20 e 52 (≈32); enum append-only (`RungeKuttaFehlberg45` = 7) | DEC-35 exige valores legados bit-idênticos e o novo depois de todos |
| `shc029_*` (5 cenários, BUG-SHC-029/GAP-O) | span 7/20 com passo 1/10: último nó é exatamente a borda e y(7/20)=e^{7/20} (Taylor em Fraction); variante retrograda, sistema forçado (2eˣ−x−1), ponto denso 13/40 dentro do sub-intervalo parcial; controles DP5/RKF45/Adams com drift ZERO | defeito medido publicava estado evoluído até t+h sob o rótulo da borda (dif 0.0727) |
| `num03_*` | golden V1 acoplado x'=y,y'=−x ⇒ cos(1)/−sen(1); V2 ordem 2 por composição p=y,q=y'; BDF/Implicit/Extrapolation ⇒ `NotSupported`; condicionais adversariais (condição faltante, âncora √2, variável não-Symbol, duas condições na mesma componente) ⇒ `InvalidArgument` | method-honesty: jamás RK4 rotulado de outro método |
| `ratpower_*` (SHC-046) | `exact_power`/`exact_rational_power`: 3³=27, (−2/5)³=−8/125, 1234567^13 dígito-a-dígito (golden Python); √2 estrutural nunca aproximado; guard de word-size recusa base > 4096 bits com borda medida | guard de recursos com precedente canônico `integer_root` |

### Honestidade S1 (`register_honestidade_s1`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `shc177_polo_interior` | 1/(x−1/3) em [0,1] ⇒ `GoalNotReached` + `InvalidArgument`, testemunha sem prova; drift-zero: x²−2 em [1,2] segue `Converged`/`Rigorous` | RED pré-fix: publicava Converged/Rigorous com f(testemunha)=3·2^51 ≠ 0 |
| `shc176_guard_massa` | gaussiano super-agudo ⇒ ausência tipada; integral literalmente zero e ∫₀¹x² seguem Converged | convergência-por-vacuidade (toda amostra 0) não pode virar 0±1 com verdade 0.0177 fora da cota |
| `f1_ff_posicao_bracket` / `_varredura` | x²−1 em [−2,0]: testemunha é a POSIÇÃO −1 (resíduo zero por substituição), nunca 0 como local; wrapper DEC-07 propaga a posição correta | defecto qa-s1fix: usava o VALOR da função (*fmid==0) como local |
| `shc213_scale_aware_acceptance` | min x²·1e-16 de partida 1 desce até 0; controle 1e-10 inalterado | piso absoluto congelava a descida abaixo dele |
| `shc214_maximization_sign` | maximizar 3x sob `EvaluationLimit` publica o sinal do problema ORIGINAL (+3) | sinal pertence à rota de negação, não ao status |
| `shc239_cauchy_contract` / `shc239_drift_zero` | x²−3x−4 publica as duas raízes racionais −1 e 4; x²−10^6 deixa de publicar converged-com-zero-roots; x²−1 permanece byte-estável | `cauchy_bound` comparava razões SIGNED e encolhia a box (contra o próprio teorema \|x\| ≤ 1+max\|aᵢ/aₙ\|) |

---

## `tests/solver_funnel_c29_test.cpp` — suíte `solver_funnel_c29`

Funil `solve → substitute` do ciclo 29. Todas as linhas re-medidas contra lib prístina. Dedup
explícito com `solver_systems_multi_test.cpp` (núcleos SHC-169/SHC-168 já vivem lá).

### `cases_c29_canhao_completo`
Sistema x−y−1=0 ∧ x+y−2=0. `find_instance` devolve as DUAS ligações (x→3/2, y→1/2) — o cânone
correto existe; `solve_values` projeta SÓ a primeira coluna (row size=1) e `reduce_equations`
conjunça ambas as afirmações (`and(==(x,3/2),==(y,1/2))`). Objetivo: mostrar que a perda é DA
PROJEÇÃO, e manter o baseline-duro visível (drift em qualquer lado fica visível).

### `cases_c29_ordem_independente`
Permutação de `Replacement`s com froms disjuntos não muda o resultado; froms aninhados
({2x→z, x→y}) também convergem para `add(z,y)` — match por nó varre todas as regras antes de descer.

### `cases_c29_dupfrom_borda`
Classe FORA do alcance do solver (produtores do solver emitem froms disjuntos por linha):
{x→y, x→3} sobre x+5 dá `add(y,5)` e a ordem invertida dá `add(3,5)` — first-match-wins por
construção de `replace_deep`, pinado como comportamento medido de hoje.

### `cases_c29_ponte_terminante`
Substituição cíclica x↔y TERMINA (swap uma vez, `to` nunca é re-varrido); par {x→x, x→x+1} é
determinístico; regra x→x+1 sozinha aplica UMA passada (contraste com um fixpoint que inflaria);
vetor vazio é identidade silenciosa.

### `cases_c29_canal_nulo_ponte`
SHC-159 (atualização de evidência): null dentro de `to` pela ponte vetorial dispara `EXPECT_REJECT`
(em `SYMMATH_NO_EXCEPTIONS` o caminho é ABORT rc=127 — limitação registrada sem fingir cobertura),
enquanto null no TOPO continua sendo `Expression()` SILENCIOSO nos dois perfis — indistinguível de
resposta legítima (paridade com `replace_part` é o gap).

### `cases_c29_symcoef_produtor`
ax−b=0 sob domínio Real: `SolveStatus::Complete` + x→`mul(mul(-1,mul(-1,b)),pow(a,-1))` + condição
`Nonzero(a)`. Parâmetros livres no `to` são BY DESIGN do produtor (feedstock da merge-chain SHC-168).

### `cases_c29_testemunha`
x²−x=0: testemunha x→0 fecha com resíduo expand EXATAMENTE 0 (confirmado contra sympy no ciclo).

---

## `tests/solver_ode_exact_test.cpp` — suítes `solver_ode_exact`, `solver_ode_pitagorico`, `solver_cases_c17`

Um TU com três registros (`SYM_MATH_REGISTER` no fim do arquivo, três funções registradoras — cada corpo
≤ 30 linhas por causa do portão `function_length`). Metodologia declarada: cada caso é GERADO POR
CONSTRUÇÃO (escolhe-se y(x) e deriva-se a EDO), portanto o esperado é exato por derivação; as
asserções centrais usam o contrato do produto (resíduo verificado, ausência tipada) mais checks
independentes via `substitute`/`differentiate` ou stdlib do host.

O helper central `spot_check(res, rhs, order, values)` espota as constantes C#k por valores
racionais e confere `y^(order) − f ≡ 0` por derivação exata — verificador independente do caminho
interno.

### Fase .1 — integração direta (`edo006_1_*`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_1_dete` | y'''=x ⇒ família com 3 constantes frescas, `residual_verified`, `status == Generic`, dump contém `C#` | gatilho por construção (escolhe-se y e deriva-se a EDO). PARTICULAR COERENTE COM RHS=x: `x⁴/24` (verificado: `D[x⁴/24 + x/2 + 4, {x,3}] = x`; WL `DSolve[y'''[x]==x]` ⇒ y = x⁴/24 + C₁ + C₂x + C₃x²). O gerador antes citado aqui, `x³/3 + x/2 + 4`, satisfaz y'''=**2**, não x — conflito interno resolvido alinhando o particular ao RHS declarado; se o TU pinar rhs=2, quem cede é o rótulo da EDO. Status conservador (SOLV-002) |
| `edo006_1_dominio_e_elementar` | y'=1/x ⇒ log(x)+C com condição `nonzero(x)` viajando; y'=6 ⇒ exatamente `6x + C#1` (espota C=−7 fecha) | pegadinha de domínio: a condição precisa viajar com o resultado |
| `edo006_1_fronteiras` | ordem 0 e rhs ausente ⇒ `InvalidArgument`; `Unspecified` detecta y'=2x; `Separable` já resolve na fase .2 (elogio regressivo); nome de classe estável `"direct-integrate"` | fronteira honesta + diagnostic names estáveis |
| `edo006_1_sem_primitiva` | y''=e^{x²} ⇒ família nula + failure tipado | ausência honesta: sem palpite plausível |

### Fase .2 — separáveis (`edo006_2_*`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_2_logistica` | y'=y(1−y) ⇒ família IMPLÍCITA declarada, `Generic`, e as soluções constantes perdidas y=0 e y=1 RECUPERADAS por prova + condição `Nonzero` | pegadinha clássica: separar por y(1−y) divide por g e perde as constantes |
| `edo006_2_raiz_nao_unica` | y'=√y ⇒ implícita 2·y^{1/2}=x+C#1 provada; LHS derivado vale y^{−1/2}; singular y=0 publicada por prova (BUG-22: zero-set de radicais) + conferência externa 0−√0=0 | histórico BUG-19/20 (ausência indevida) corrigido em a832641; BUG-22 fecha a metade singular |
| `edo006_2_implicita_circulo` | y'=−x/y (gy = 1/y) ⇒ relação implícita com G(y)=y²/2, dG/dy = y exato, condição `nonzero(g)` | explícitas exigiriam ramo/domínio |
| `edo006_2_ausencia` | primitiva em x não elementar ⇒ ausência tipada | sem candidato plausível |

### Fase .3 — linear por fator integrante (`edo006_3_*`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_3_linear_factor_integrante` | y'+2y=2x+1 (construída de y=C·e^{−2x}+x): resíduo provado, 1 constante; com C#1=0 coincide com y=x em x=2,5 | espotação numérica independente, esperado DERIVADO À MÃO |
| `edo006_3_pegadinha_y_over_x` | y'=y/x ⇒ família C·x (não e^C·x): C=1,x=3 ⇒ 3 e C=0 ⇒ 0 | pegadinha: a constante multiplica FORA do exponencial e C=0 é permitido |
| `edo006_3_fronteiras` | q ausente ⇒ `InvalidArgument`; ∫e^{x²}e^{x} fora do elemento ⇒ ausência tipada | fronteiras nomeadas |

### Fase .4 — coeficientes constantes homogêneos (`edo006_4_*`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_4_raiz_dupla_gatilho` | y''−4y'+4y=0 ⇒ 2 constantes e o fator x presente na base | gatilho do dono: y = C₁e^{2x}+C₂xe^{2x}; esquecer o x perderia solução |
| `edo006_4_par_complexo` | y''−2y'+5y=0 ⇒ base REAL com `cos`/`sin` e envelope `exp`, sem i solto | y = e^x(C₁cos2x + C₂sen2x) por construção |
| `edo006_4_variacoes` | raízes distintas 1,2,3 ⇒ 3 termos; raiz tripla ⇒ cadeia x^j·e^x; y''−2y=0 ⇒ raízes √2 provadas | variações de espectro |
| `edo006_4_fronteiras` | coeficiente não-racional, ordem≠grau ⇒ `InvalidArgument`; não-homogênea ordem 1 agora RESOLVE (regressivo); grau 5 sem estrutura ⇒ ausência tipada | fronteiras + elogios regressivos deliberados |

### Fase .5 — problema de valor inicial (`edo006_5_*`)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_5_ivp_unica` | y'=y, y(0)=1 ⇒ solução ÚNICA exata; cross-check contra o integrador NUMÉRICO concorda em x=1/2 e 1/4 (`tol_numeric`); raiz dupla y=(2+x)e^{2x} ⇒ y(1)=3e² conferido contra o MESMO 3·e² escrito à mão ((2+1)e² = 3e²; um alvo "e²" solto não fecha) | dois motores, mesma resposta (pedido do dono) |
| `edo006_5_ivp_inconsistente` | y(0)=1 ∧ y(0)=2 ⇒ `inconsistent` PROVADO, solution nula e `failure == None` | inconsistência é fato matemático, não recusa estruturada (canais distintos) |
| `edo006_5_ivp_fronteiras` | y''=0 com UMA condição ⇒ busca parcial honrada preservando a geral; condição em log(2) ⇒ recusa tipada; IVP sem condições ⇒ `InvalidArgument` | sub-determinado ≠ inconsistente |

### Fase .6 — não-homogêneas (`edo006_6_*`, exceto o bloco pitagórico abaixo)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_6_ressonancia_seno` | y''+y=sin x ⇒ família provada com 2 constantes; membro com C=0 satisfaz a EDO em x=3/5 contra stdlib | palpite A·sen x FALHA; a solução carrega x·cos x |
| `edo006_6_ressonancia_dupla` | y''−2y'+y=eˣ ⇒ particular carrega x²; ordem 1 com forcing reduz ao fator integrante | assinatura da ressonância dupla |
| `edo006_6_fronteiras` | ordem 3 não-homogênea recusa por OUTRA rota (fold de produtos de exponenciais pendente, typo-nomeada), e não mais por backlog de ordem; forçante e^{x²} ⇒ ausência | REPIN DEC-34-R2 sob DEC-39+DEC-42, medido pós-`cd285a5`; id/história do grupo preservados |

### EDO-009 fatia-1 — variação de ordem ≥3 (5 grupos)
Os cinco grupos `edo009_1_variacao_ordem3`, `edo009_2_ordem4_distintas`,
`edo009_3_raiz_tripla_ressonante`, `edo009_4_par_complexo_forcado`, `edo009_5_controles_negativos`
compartilham o MESMO desfecho: `typed_absence(res)` = família nula ∧ failure nominado ∧
sem resíduo verificado — afirmação dos TRÊS canais de procedência (M3), nunca só o vazio.

| Grupo | Caso | Referência externa congelada (SymPy dps≥60, PRE-record) |
|---|---|---|
| `edo009_1_variacao_ordem3` | y'''−6y''+11y'−6y = x | y_p = −x/6 − 11/36 |
| `edo009_2_ordem4_distintas` | r⁴−5r²+4, forcante x | y_p = x/4 |
| `edo009_3_raiz_tripla_ressonante` | (D−1)³y = x | y_p = −x−3 |
| `edo009_4_par_complexo_forcado` | (r−1)(r²+4), forcante eˣ ressonante | y_p = (x/5)eˣ |
| `edo009_5_controles_negativos` | (i) forcante e^{x²} continua recusando; (ii) DISCRIMINADOR: q≡0 ordem-3 PUBLICA a homogênea provada com 3 constantes | prova observável de que o gate de ordem morreu (pré-fatia: `NotSupported`) |

Motivo do padrão: o gate de ordem foi removido, mas o fold de produtos de exponenciais do oráculo
ainda não fecha (W fica como produto não fundido). As referências ficam preservadas como material da
futura fatia; a resposta honesta hoje é AUSÊNCIA TIPADA.

### Bloco pitagórico — suíte `solver_ode_pitagorico` (6 grupos)
Lote-v2 após o veredito QA RETURNED em b3aa099 (SHC-109v2): wiring do oráculo de equivalência no
provador de resíduo, com duas correções-de-causa: (a) boundary de recurso de `full_simplify` devolve
NULL ⇒ guard-null restaura a semântica pré-fix; (b) reescrita de `full_simplify` só entra como
forçante sob PROVA `equivalent(cleaned ≡ original)`.

| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `edo006_6_pitagorico_duas_orientacoes` | y''+y = cos²x+sen²x PUBLICA (pré-wiring: `ResourceLimit`, C17-01); espelho sen²+cos² também; as duas orientações publicam famílias IDÊNTICAS; membro C=0 confere contra stdlib em x=3/5 | spelling não decide mais o desfecho (referência SymPy dsolve: C₁cos x + C₂sen x + 1) |
| `edo006_6_pitagorico_rhs_reduzido` | y''+y = 1 PUBLICA (C17-03) com 2 constantes; confere contra a constante 1 escrita à mão em x=2/5 | o RHS já-reduzido exigia cos²+sen²−1≡0 que `full_simplify` não fechava |
| `edo006_6_pitagorico_cos_menos_sen` | y''+y = cos²x−sen²x VOLTA a publicar com prova | PIN da regressão FINDING-2: a v1 reescrevia para cos(2x) sem prova; a gate-de-equivalência fecha |
| `edo006_6_pitagorico_boundary_de_recurso` | forçante H1 real de 41 nós que esgota o normalizador ⇒ ausência tipada | PIN F1 (FINDING-1): RED-provado rc=127 (abort via `make_mul`→trap em NO_EXCEPTIONS) em b3aa099; o input anterior era pin-vácuo |
| `edo006_6_pitagorico_controles_negativos` | cos²x+sen²2x NÃO é identidade ⇒ ausência; e^{x²} ⇒ ausência; 2·(cos²+sen²) (wrapper Mul, C17-04) e 2cos²+3sen² ⇒ ausência tipada | alcance declarado: a equivalência piragórica pura é o limite do suporte |
| `edo006_6_pitagorico_vizinho_sin_quadrado` | y''+y = sen²x publica com prova; referência externa congelada yp ≡ −sen²x/3 + 2/3 | vizinho DENTRO do alcance piragórico |

### Linhas dependentes do card SHC-110 — suíte `solver_cases_c17` (2 grupos)
Marcador canônico ESPERADO-FALHAR-ATE-LAND: `pending_shc110_check` imprime PENDENTE e nunca falha
enquanto `kShc110PurezaLandada == false`. O card aguarda arbitragem de severidade do dono: a
publicação é formalmente auto-consistente sob a semântica opaca do residual-da-casa CONTRA o
contra-exemplo externo (Sympy dsolve: y''=y ⇒ C₁e^{−x}+C₂e^{x}).

| Grupo | Pendente | Controles duros (válidos sob ambos os vencedores) |
|---|---|---|
| `cases_c17_shc110_direct_integrate` | C17-07 y''=y e C17-09 y'=y: leitura-A espera AUSÊNCIA-TIPADA; leitura-B mantém a publicação atual rv=1 | `typed_channel_m3` (publicação-COM-prova OU ausência-tipada) e determinismo C1 (duas chamadas, mesma saída) |
| `cases_c17_shc110_separable` | C17-08 y'=y² escrito como Separable: Sympy dá y=−1/(C₁+x); a medida publica `==(log(y),xy+C₁)`+singular{0} | canal M3 tipado + determinismo C1 |

---

## `tests/solver_quartic_factor_test.cpp` — suíte `solver_quartic_factor`

GAP-AJ/SHC-065: quárticas REDUTÍVEIS sobre ℚ sem raízes racionais passam a fechar por fatoração-Q
explícita (Gauss) + duas Bhaskara nos fatores. Esperados INDEPENDENTES (M1): fatorações e raízes
calculadas à mão, expansão conferida em `Fraction`, residuais com mpmath dps=50 documentados em
espelho externo. Recusas mantidas são AFIRMAÇÕES de canal. O arquivo inclui
`solver/cardano_detail.hpp` com justificativa A3 (exercita `rational_quartic_q_factors` na unidade
privada; a pública de `solve` cobre só indiretamente). Política do solve usada: `Radicals`
(recusa tipada sem RootOf).

### `gaj01_redutivel_x4_x2_1_complex`
x⁴+x²+1 = (x²+x+1)(x²−x+1) à mão ⇒ `Complete`/`None` sob Complex; as 4 raízes batem com Bhaskara
à mão ((±1±i√3)/2) em `tol_complex` e o resíduo |p(z)| ≤ tol na equação ORIGINAL (substituição-de-volta).

### `gaj02_redutivel_x4_x2_1_real`
Sob Real, nenhum par real: disc < 0 exato em ambos os fatores ⇒ `proven_empty()` TIPADO com
`Complete`+`None` — ausência vira fato, não silêncio (M3).

### `gaj03_fator_quadratico_repetido`
(x²+x+1)² = x⁴+2x³+3x²+2x+1: raízes duplicadas deduplicam (conjunto-solução, 2 entradas) com
residuais ≤ `tol_complex`.

### `gaj04_lider_nao_monico_4x4_mais_1`
4x⁴+1 = (2x²+2x+1)(2x²−2x+1) [(2x²+1)²−(2x)² à mão] ⇒ raízes (±1±i)/2 em `tol_complex`.

### `gaj05_fatores_racionais_nao_inteiros`
x⁴+(11/4)x²+(1/2)x+2 = (x²+x/2+1)(x²−x/2+2) (Gauss via escala L): 4 raízes −1/4±i√15/4 e
1/4±i√31/4 com resíduo ≤ `tol_complex`.

### `gaj06_lider_negativo_proporcional`
−2x⁴−2x²−2 = −2·(x⁴+x²+1): mesmas raízes complexas ⇒ sob Real permanece `proven_empty` (sem flip
de sinal).

### `gaj07_irredutiveis_permanecem_recusando`
Quatro irredutíveis — x⁴−x−1, x⁴+x+1, Φ₅ = x⁴+x³+x²+x+1 e a perturbação x⁴+x²+2 — SEGUEM
recusando com `NotSupported` tipado e solutions vazias (GAP-AI não aberto): sem witness de
fatoração exhausta, a recusa é afirmada.

### `gaj08_grau5_grau6_simbolo_seguem_recusando`
x⁵−x−1 (Abel-Ruffini), x⁶−x−1 e coeficiente SIMBÓLICO `a·x⁴+x²+1` seguem `NotSupported` —
nenhuma fabricação paramétrica.

### `gao01_acessor_fatores_racionais_monicos` (GAP-AO/SHC-080 fatia-ii / DEC-63)
Chamada direta a `rational_quartic_q_factors`: x⁴+x²+1 → {(x²+x+1),(x²−x+1)}; x⁴+4 →
{(x²+2x+2),(x²−2x+2)} (Sophie Germain); 4x⁴+1 escala por L=4 e devolve {(x²+x+½),(x²−x+½)}.
Todas as expansões conferem à mão; a ordem dos fatores é detalhe interno (o PAR é o contrato).

### `gao02_acessor_irredutiveis_e_fora_do_escopo`
x⁴+4x²+2 (irredutível, Eisenstein p=2) ⇒ `nullopt`; grau 5 ⇒ `nullopt`; líder zero ⇒ `nullopt`.
Ausência honesta por construção do contrato.

---

## `tests/solver_solve_test.cpp` — suíte `solver_solve`

Arquivo nuclear (~4.7k linhas, ~120 grupos). Cabeçalho: radicais/fracões EXATOS (igualdade
estrutural, zero tolerância) e avaliação numérica 1e-10 (`kTol = tol_decimal`) ou limitada pela
cota devolvida pelo núcleo. Goldens citam a fonte por caso (antigo `expression_solve_tests`,
`docs/TODO.md §COB`, missão frente-C). Há avaliador PRIVADO M-host (`eval_double_forward`) com
guarda anti-NaN (`[TEST-WITNESS-VACUO-S2]`: `nan > tol` sempre falso deixava witnesses passarem
vacuamente).

Os lotes abaixo seguem a organização por MISSÃO/CARD do próprio arquivo; cada tabela lista os
grupos `group(...)` reais.

### Blocos herdados (sem `group(...)`, chamados direto pela suíte registradora)

| Bloco | Equação → esperado | Por quê |
|---|---|---|
| `golden_inherited_polynomials` | x³−6x²+11x−6 = {1,2,3}; x³+x²−4x−4 = {−2,−1,2}; x⁴−5x²+4 = {±1,±2} EXATOS; status `Complete` | goldens do old `expression_solve` preservados |
| `golden_quadratic_contract` | x²+1 sob Complex ⇒ par ±i como nós `Complex`; sob Real ⇒ `proven_empty` | contrato de domínio por tipo de nó |
| `radical_canonical_form` (ALG-03) | x²−2 ⇒ ±√2 canônicos; 4x²−8 ⇒ mesmo ±√2 (a forma antiga ½·√8 NÃO ressurge); x²−9 ⇒ ±3 inteiros puros; x²−3 permanece √3 simples; valor preservado em 1e-10 | normalização radical dobra fator quadrado perfeito para o coeficiente, sem numeral espúrio |
| `golden_parametric_bhaskara` (SLD-02) | ax²+bx+c ⇒ `Complete` com as duas formas fechadas em igualdade ESTRUTURAL ((−b−√D)/(2a) primeiro); instâncias (1,1,−1) ≡ (−1±√5)/2 e (2,−3,1) = {1/2,1} | prova de valor por instantiation |
| `cardano_three_real` / `one_real` / `cube_root` | x³−3x+1 ⇒ 3 raízes trigonométricas (ramo fecha `Complete` sob Real); x³+x+1 ⇒ única raiz real ≈ −0.6823278038280193 (e sob Complex+Radicals o par pendente derruba Complete para `Unknown`, gap D28); x³−2 ⇒ ∛2 EXATO como `pow(2,1/3)` | Cardano com escolha de ramo explícita; radical nunca fabricado |
| `quartic_nested_radicals`, `quartic_biquadratic_golden`, `quartic_ferrari_resolvent` | x⁴−4x²+2 ⇒ 4 raízes ±√(2±√2) com pó de expoente fracionário; x⁴−4 ⇒ ±√2 (y=−2 filtrado sob Real); x⁴+x²−4 ⇒ só as 2 raízes reais; x⁴−2x²+8x−3 (resolvente z₀=4) ⇒ 2 reais + 2 complexos (1±i√2), filtradas sob Real | quarticas por resolvente/fatoração em y |
| `rootof_quintic_default_policy`, `rootof_absence_and_refusals` | x⁵−x−1 ⇒ 5 nós `RootOf` compartilhando o MESMO polinômio, índices 0..4 sem repetição (base 0 — convenção INTERNA; o WL `Root[f&,k]` é base 1), dump `rootof(...)`; x⁵−1 absorve a raiz racional; grau ≥5 sob `Radicals` ⇒ ausência honesta (Abel-Ruffini); Real+RootOf exige classificação de Sturm ⇒ gap declarado | canal RootOf coerente end-to-end |
| `cross_validation_trig_vs_scan`, `cross_validation_quartic_and_bracket` | cada raiz trigonométrica casa com `n_roots` em 1e-10; bisseção rigorosa de x²−2 fica dentro da cota + 1e-10 | dois caminhos independentes concordando |

### DEC-04 — diagnóstico branch-limited
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `dec04_branch_limited` | sin(x)=1/2, cos(x)=0, tan(x)=1 sob Real ⇒ `BranchLimited` genuíno com conjunto VAZIO; conferência dupla: a solução principal existe e é irracional (≈ arcsin½ = 0.5236) | ramo inverso + periodicidade: publicar palpite sem hypothesis seria infundado; ausência ≠ prova de vazias |
| `dec04_anti_overclaim` | x²−1 e x−3 seguem `Complete`; x²−2 Completa com radicais; sin²x−1=0 permanece `NotSupported` | detecção conservadora: só o padrão g(x)=c marca branch-limited |

### Sub-lote B — família `sin(x) = c` sob Real (porteiro DEC-S1=A)
Contrato: `Complete` ⇔ completude PROVADA em ℚ exato; |c|>1 é prova de vazio legítimo; c simbólico
⇒ família POPULADA mas `BranchLimited`. Verificação: pin de FORMA (π transcendente sobre k — DES-11,
`n_value` recusa π) + M-host com `std::sin` em tol 1e-10.

| Grupo | Entrada → esperado |
|---|---|
| `famb_sin_half_complete` | sin(x)=1/2 ⇒ `Complete` com DOIS geradores (principal `arcsin(c)+2πk` primeiro por determinismo C1) + condição `integer(k)` |
| `famb_sin_two_empty` | sin(x)=2 ⇒ `Complete` + vazio legítimo (|2|>1 decidido em ℚ); anti-overclaim: não marca BranchLimited |
| `famb_sin_symbolic_populated` | sin(x)=c símbolo ⇒ nunca `Complete`; família `{arcsin(c)+2πk, π−arcsin(c)+2πk}` sob BranchLimited + `integer(k)` |
| `famb_negatives_neighbors` | sem domínio Real o comportamento atual é preservado; sistema misto recusa estruturado |
| `famb_evolucao_sub_lote_c` | flips deliberados: cos(x)=1/2, tan(x)=1 e sin(2x)=1/2 migraram de "não coberto" para asserts resolvidos (evolução intencional, não relaxamento) |

### Sub-lote C — `cos`/`tan` mono-termo, argumento afim de tan e menos-unário
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `famc_cos_half_complete` | cos(x)=1/2 ⇒ `Complete` com par ±arccos (`arccos(c)+2πk` primeiro) + `integer(k)`; M-host confere em k∈{−2,0,1} | espelho simétrico da família sin |
| `shc051_borda_unit` | sin(x)=±1 e cos(x)=±1 ⇒ GERADOR ÚNICO (o companheiro cai na MESMA classe resíduo mod 2π) | derivação à mão: em \|c\|=1 o par enumera o mesmo conjunto (redundância, não soundness) |
| `shc051_vizinhos` | \|c\|=1/2 interno mantém o PAR; tan segue gerador único arctan+πk; afim herda o dedup; c símbolo permanece em par (\|c\|=1 indecidível) | o dedup da borda não pode vazar para dentro |
| `famc_cos_zero_empty` | cos(x)=0 ⇒ par ±π/2+2πk cobrindo TODA a rede π/2+nπ por MATRÍCULA; cos(x)=2 ⇒ vazio provado | igualdade de conjuntos provada por matriz, não por forma única |
| `famc_tan_one_complete` | tan(x)=1 ⇒ gerador único `arctan(1)+πk` | pegadinha: período de tan é π, JAMAIS 2π; polos nunca tocados |
| `famc_tan_affine_core` | tan(2x)=1 ⇒ `Complete`, gerador único, rede π/8+πk/2 coberta com âncoras calculadas À PARTE | GAP-AB/SHC-054: Machinery compartilhada do sub-lote C |
| `famc_tan_affine_edges` | tan(−3x)=1 ⇒ gerador único (escala −1/3 ∈ ℚ); FLIPE do pin negativo: menos-unário não dobrado passou a resolver | G1-unario dobra o sinal via `expand_all` |
| `famc_tan_affine_zero` | tan(2x)=0 ⇒ gerador único, rede nπ/2 | zeros concretos também são família |
| `famc_tan_affine_offset` | tan(2x+π/6)=1 ⇒ rede π/24+πk/2 (offset concreto entra em `read_affine`) | ângulo composto b≠0 literal |
| `famc_tan_affine_guards` | tan(2x)=2 fecha POPULADO | discriminador: a refutação \|c\|>1 vale só nas dobras ACOTADAS; tan é sobrejetiva em ℝ |
| `famc_tan_affine_absence` | c símbolo ⇒ BranchLimited POPULADO; a símbolo ⇒ `NotSupported`; b símbolo ⇒ `NotSupported`; tan((x−1)²)=1 ⇒ `NotSupported` | hipótese não inferida; DEC-09=A/SLD-07 intactos |
| `g1_unario_sin_negado`, `g1_unario_cos_composto`, `g1_unario_tan_dobra` | sin(−(2x))=1/2 (rede −π/12−πn ∪ −5π/12−πn); cos(−(x+1))=1/2 (rede −1±π/3+2πn por paridade); tan(−(3x))=1 e tan(−(3x+π))=1 | retry UMA vez com `expand_all` quando a leitura estrutural recusa; casos aceitos antes seguem byte-idênticos |
| `g1_unario_ausencias` | sin(−(a·x))=1/2 e sin((x−1)²)=1/2 ⇒ `NotSupported`; sin(−(2x))=2 ⇒ vazio provado; tan(−3y)=1 sem y nas incógnitas ⇒ ausência | o retry não vira porta para símbolos/não-linear |
| `famc_affine_sin_scaled` | sin(2x−π/3)=0 ⇒ `Complete` com 2 ramos + `integer(k)`, denominador por aritmética ℚ exata (`canon_rat_div`); rede π/6+πk/2 coberta por âncoras π/6 e 2π/3 + varredura n∈[−3,3] | escala 1/a divide o período |
| `famc_affine_families` | sin(2x−π/3)=c símbolo ⇒ BranchLimited POPULADO; cos(2x−π/3)=1 ⇒ GERADOR ÚNICO (repin SHC-051/R2, arbitrado localmente com precedente DEC-53) | borda \|c\|=1 afim-cos tem redundância classificada no card |
| `famc_affine_absence` | a ou b símbolos ⇒ `NotSupported` | DEC-09=A: exige hipótese explícita |
| `famc_sin_zero_unfolded` | sin(x)=0 ⇒ geradores ESTRUTURAIS arcsin(0)+2πk e π−arcsin(0)+2πk NÃO-colapsados | colapsar mistura camadas: solver publica geradores, identidades fecham valores |

### Sub-lote D — zeros com argumento simbólico-linear
Rede espaçada por π: sin ⇒ u = (πk−b)/a; cos ⇒ u = ((π/2)+πk−b)/a. Condições OBRIGATÓRIAS:
`integer(param)` ∧ `nonzero(a)` (política nonzero-explícito landeada em 4cc3b5c).

| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `famd_zeros_sin_symbolic` | sin(k·L)=0 ⇒ gerador único k = π·n/L + `integer(n)` ∧ `nonzero(L)`; resíduo M-host na equação ORIGINAL | caso-gatilho da quantização do poço infinito, sai por machinery genérico (parâmetro é 'n', não 'k') |
| `famd_zeros_cos_symbolic` | cos(a·x+b)=0 com a,b símbolos ⇒ x = ((π/2)+π·k−b)/a; b entra só no numerador | shift por aritmética exata, denominador-zero coberto |
| `famd_negatives_gates` | sem domain Real ⇒ comportamento anterior; sin(a·x²)=0 ⇒ não publica; tan(kL)=0 ⇒ ausência | escopo D é sin/cos lineares |
| `famd_pegadinha_racional_dependencia` | sin(x) − sin(mx)=0 com m livre ⇒ MESMA ausência sonora | NÃO-resolvida POR DESIGN: k∈ℚ decidida mudaria isoladas vs família; lookup de forma famosa proibido (anti-SOLV-003) |

### BUG-13 (=SLVF-001) — parâmetro fresco nas dobras B/C
Defeito: o binder capturava `symbol("k")` na PRÓPRIA incógnita, produzindo ponto-fixo π/(1−2π)≈−0.5946
com resíduo \|sin\| = 0.56021 classificado como raiz sob `Complete`. Correção: parâmetro fresco
('k' primeiro, 'n' fallback); ambos capturados ⇒ ausência honesta.

| Grupo | Entrada → esperado |
|---|---|
| `fame_bug13_sin_k_zero` | sin(k)=0 ⇒ 2 geradores cuja união é πℤ; condição `integer(n)` ('k' reservado vira fallback 'n'); ANTI-auto-referência: nenhum gerador menciona k |
| `fame_bug13_tan_k_zero` | tan(k)=0 ⇒ gerador único π·n + `integer(n)` (período π preservado) |
| `fame_bug13_cos_k_zero` | cos(k)=0 ⇒ rede ±π/2+2πn = π/2+πℤ, geradores livres da incógnita |
| `fame_bug13_affine_2k` | sin(2k)=1/2 ⇒ dois geradores afins; valores independentes π/12 e 5π/12 em m=0 (mpmath dps=60) |
| `fame_bug13_unknown_n` | sin(n)=0 ⇒ 'k' permanece como parâmetro fresco (ordem k→n declarada) |
| `fame_bug13_collision_absence` | sin(k)=n e sin(k+n)=0 ⇒ ausência honesta (DEC-04=B), jamais `Complete` auto-referencial |

### SHC-050 — contagem de ocorrências do átomo (S1 wrongful, auditoria ciclo 8)
Defeito: `linear_coefficient` lia `mul(x,x)` como "1·x" (contador BOOL sem contar) e o afim folder
publicava `Complete` com NÃO-soluções para sin/cos(a·x²+b)=c. Refutação EXATA registrada:
x₁ = √(π/6) satisfaz sin(x₁²) = sin(π/6) = 1/2 exato e está FORA da rede publicada — pertencer
implicaria π ∈ ℚ, contradizendo Lindemann (1882).

| Grupo | Conteúdo |
|---|---|
| `shc050_quad_atom_recusal` | átomo duplicado no afim/zeros ⇒ recusa NAMED (sem `Complete` + falsos geradores) |
| `shc050_exata_refutacao` | x₁=√(π/6) resolve sin(x²)=1/2 (numeric-evidence, host `<cmath>`); distância mínima até a rede antiga ≈ 0.200 ≫ tol (limiar declarado 0.19) |
| `shc050_vizinhos_adversariais` | rename y, sinal duplo −x·x, coeficiente símbolo a·x·x ⇒ recusa; wrapper trivial permanece `Complete` (controle positivo da guarda) |
| `shc050_afim_legitimo_preservado` | sin(2x)=1/2 continua `Complete` (átomo único contado uma vez); resíduo da equação ORIGINAL ≤ `tol_decimal` |

### N1 — casus por sinal do discriminante sob hypotheses explícitas
Cada casus prova (i) a CLASSIFICAÇÃO (status + conteúdo das conditions) e (ii) verificação numérica
INDEPENDENTE por `instantiate()` em atribuições racionais concretas.

| Grupo | Entrada → esperado |
|---|---|
| `n1_casus_positive` | ax²+bx+c com `Greater(D,0)` ⇒ par Bhaskara canônico `Complete` + conditions `Nonzero(a)`, `Real(a,b,c)`, `Greater(D,0)`; (1,1,−1) ≡ (−1±√5)/2 em 1e-10 |
| `n1_casus_zero` | `Equal(D,0)` ⇒ raiz dupla ÚNICA −b/(2a); x²+2x+1 ⇒ −1 e 4x²−4x+1 ⇒ 1/2 exatos |
| `n1_casus_negative` (×2) | `Less(D,0)` ⇒ par conjugado Complex `Complete`; (1,0,1) ⇒ Re=0, Im=±1; (1,1,2) ⇒ Re=−0.5, \|Im\|=√7/2 (host `std::sqrt`); sob Real ⇒ `proven_empty` |
| `n1_adversarial_status_quo` | sem hypotheses ⇒ par formal + `Unknown` com conditions VAZIAS (status quo de f1bea52); o caminho racional concreto não regrediu |
| `n1_adversarial_hypotheses` | `Nonzero(a)` não-suposto, `Real(c)` ausente, claim fora do discriminante, `sin(D)>0` ⇒ nenhuma classificação publicada |

### Regressões de soundness da auditoria (SOLV-001/002/D1)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `regressao_solv001_ausencia_b` | x²+z−4 devolve DUAS raízes com b AUSENTE; z=3 ⇒ ±1 exatas e z=0 ⇒ ±2, com resíduo zero na ORIGINAL em 1e-10 | o termo ausente devia usar coeficiente zero, não a unidade 1 (antes resolvia x²+x−4) |
| `regressao_solv001_familia` | líder 2 com b ausente ⇒ ±1; `a·x²=0` NÃO publica −1/a (única raiz 0 dupla); vizinho positivo (termo linear presente) funciona como antes | família completa pinada |
| `regressao_solv002_complete_conditions` | par formal paramétrico só sai `Complete` publicando `Nonzero(líder)`; sem símbolos na liderança ⇒ conditions vagas lícitas | contrato do header: `Complete` exige casos degenerados cobertos |
| `regressao_solv_d1_identidade` | x²+2x+1=(x+1)² ⇒ NUNCA `proven_empty`; sem failure; tautologia `Equal(lhs,rhs)` publicada em conditions; cubo perfeito grau≥3 igual | identidade tem TODO x como solução; o canal "todo x" ainda não existe (fica no GM/Bloco 5) |
| `regressao_solv_d1_colapso` | x(x−1)² ⇒ `Complete` {0,1}; x²−3x ⇒ {0,3}; (x−1)²=0 ⇒ {1} | fechamento LEGÍTIMO sobrevive à correção |
| `regressao_solv_d1_vazios_legitimos` | (x−1)²+1=0 sob Real e sistema contraditório mantêm `proven_empty` LEGÍTIMO=true; identidade + x=2 ⇒ {2} | contraste: nem tudo é identidade |
| `regressao_solv_d1_followups` | sistema com linha identemente nula e lista de equações VAZIA (`solve({},{x})`) jamais publicam `proven_empty` | zero restrições = todo valor satisfaz |

### SLD-03 — RootOf coerente end-to-end
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `sld03_normalizacao_monica` | 2x⁵−2x−2 e x⁵−x−1 enumeram 5 famílias estruturalmente IDÊNTICOS (membros e índices iguais) | normalização MÔNICA canônica = dedup de representações |
| `sld03_parts_residuos` | parts expõem polinômio+índice (grau 5, índices 0..4 distintos); comparação com nó fora da forma RootOf ⇒ `Undecided` | superfície de parts + ausência honesta fora da forma |
| `sld03_certificados_irredutibilidade` | resíduos à mão p(1)=−1, p(−1)=−1, p(2)=29, p(−2)=−31 conferem com Horner; x³−x−1, x⁴−4x²+2 e Φ₅ certificados IRREDUTÍVEIS (argumento de grau / fatoração quadrática exhausta em ℤ) | decisão, nunca heurística |
| `sld03_redutivel_deflaciona` | (x−1)(x−2)(x−3) publica {1,2,3}, nunca RootOf; quíntico com raiz racional 2 deflaciona e a família formal cobre as 5 | REDUTÍVEL nunca recebe rótulo de irreducibilidade |
| `sld03_casus_coerentes` | x³−x−1 e x⁴−4x²+2 fecham com 3 e 4 RootOf; payload do RootOf do quártico é MÔNICO (líder == 1 exato) | casus irredutíveis usam o caminho RootOf |

**Nota de índice (divergência de convenção, não erro).** SymMath numera as famílias `RootOf` a partir
de **0** (`0 .. grau−1`). No WL não existe `RootOf`: o objeto análogo é `Root[f&, k]`, cuja numeração
é **base 1** (`k = 1..grau`; `Root[…, 0]` falha com `Root::rnum`) e cujo `k`-ésimo membro segue a
ordenação canônica do kernel (reais em ordem crescente primeiro, depois os pares complexos com `-Im`
antés de `+Im` — ver ref `RootOf.md`). O contrato pinado neste guia é apenas a **distintidade** dos
índices e a normalização MÔNICA; nenhuma ordem/numerulação WL está alegada aqui, e testes que
compararem com saída WL devem converter a base.

### SHC-146 / 146-ff — teorema das raízes racionais completo (p\|a₀ ∧ q\|aₙ)
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `shc146_teorema_raizes_completo` | 2x³−x²+2x−1 tem raiz ½ detectada (pré-fix certificava Irreducible FALSO); NEGATIVO-de-completeza: 2x³+2x+1 permanece `Irreducible` (candidatos ±1,±½ dão −3, −¼, 5, 9/4); ½(x³+x−1) permanece irredutível; substituição exata em ½ dá zero estrutural | probe enumerava só DIVISORES INTEIROS do constante escalado (classe S1-latente) |
| `shc146ff_dedup` | 4·(2x−1)³: raiz tripla ½ detectada apesar das duplicatas 2/4 e 4/8 (4−12+12−4=0 à mão); segunda chamada idêntica; vizinho 12x²−5x−2 mantém raiz racional | ACHADO F-1 qa-s146: dedup por fração REDUZIDA preserva candidato único |
| `shc146ff_capped_guard` | 123456x³−1 com limit=10 segue CAPPED-sem-raiz; guard de performance com margem folga (pré-fix 22.7 s-debug vs ~3.0 s pós) | teto honesto e limiares não relaxados pelo dedup |

### F1 — família POLY: catálogo, racionais simples e grau-1
| Grupo | Entrada → esperado | Por quê |
|---|---|---|
| `f1_catalogo_poly` | 2x−6 ⇒ {3} `Complete` sem condições; x²−5 ⇒ ±√5 canônico; x⁵−x−1 sob `Radicals` ⇒ `NotSupported` e sob `RootObjects` ⇒ count == grau | catálogo prep §3 (linhas puras) + regressão pós-SOLV-D1 |
| `f1_vizinhos_quadrado_defaso` | x²−2ax+(a²−1) ⇒ a±1; b=0 ⇒ raiz dupla a única; b símbolo ⇒ {−1,3} em (a,s)=(1,−4) | a camada lê TERMOS polinomiais: forma FATOREADA não-expandida segue `NotSupported` |
| `f1_racional_simples` | x+1/x=2 ⇒ `Complete` sem failure com {1} COLAPSADO (numerador x²−2x+1 de raiz dupla) e domínio `nonzero(x)` publicado; verificação no host 1e-10 | Golden DOURADO: comportamento real pinado À MÃO, não o idealizado de duas entradas |
| `f1_racional_polo` | 1/(x−1) = x/(x²−1): raiz 1 do numerador é PROVAMENTE polo ⇒ vazio legítimo + domínios `nonzero(x−1)`, `nonzero(x²−1)` | anti-SOLV-003: nada silenciado |
| `f1_racional_identidade_dominios` | (a·x)/(a·x)=1 ⇒ identidade racional jamais prova vazio; degenerado a·x=0 sai como CONDITION | canal SOLV-D1 |
| `f1_racional_denominador_zero` | 1/0 = x ⇒ recusa EXPLÍCITA `InvalidArgument` | domínio indefinido por construção |
| `f1_linear_parametrica` (×2) | a·x+b=0 ⇒ raiz única −b/a sob `Nonzero(a)`; gatilho cilindro p=(3/2)m·xd ⇒ Replacement único + exatamente uma condição `Nonzero(m)`; (m,p)=(2,3) ⇒ x=1 em 1e-10 | gap #7 fechado (isolamento v=p/m) |

### DEC-15 / BUG-17 — projeções com procedência (função sem `group(...)`)
| Bloco | Entrada → esperado | Por quê |
|---|---|---|
| `dec15_provenance_values_e_testemunha` | x²−1 ⇒ `ProjectionStatus::Values` + failure None + 2 valores IDÊNTICOS à projeção lossy; testemunha presente ⇒ Values nas duas projeções | aditividade não muda extração |
| `dec15_provenance_proven_empty` | {x=0 ∧ x=1} ⇒ ProvenEmpty distinguível de busca parcial; `find_instance_report` ecoa via nullopt + ProvenEmpty | API antiga devolvia {} / nullopt indistinguíveis |
| `dec15_provenance_not_supported_e_partial` | log(x)=0 ⇒ `NotSupported` espelhada; sin(x)=0 branch-limited sem publicação ⇒ `Partial` (vazio sem prova nem falha) | exatamente o leitor-enviesado descrito no BUG-17 |

### BUG-22 / RAD-01 / SLD-08.a-b — canal `cond_equal` de radicais
Zero-set: `pow(u,r)=0` com r racional > 0 equivale a u=0 SEM hipótese de base (\|u^r\|=\|u\|^r≠0
para u≠0 em qualquer ramo). RHS literal: `pow(u,1/q)=c` com c ∈ ℚ ≥ 0 publica as raízes de u−c^q.

| Bloco | Casos representativos | Por quê |
|---|---|---|
| `bug22_radical_zero_set_positivos` | sqrt(y)=0 ⇒ {y=0}; sqrt(x²−4)=0 ⇒ {−2,2} (substituição exata); sqrt(x+3)=0 ⇒ {−3} | zero-set por construção, esperado à mão |
| `bug22_radical_zero_set_controles_negativos` | pow(y,−1/2)=0 ⇒ `NotSupported`; sqrt(sin y)=0 ⇒ ausência; sqrt(a·x+1)=0 (parâmetro livre) ⇒ ausência | onde a recusa deve PERMANECER; RAD-01 assumiu o caso RHS≠0 (sqrt(y)=3 ⇒ {y=9}) |
| `bug22_formas_equivalentes_raiz` | `sqrt(x) == pow(x,1/2)` estruturalmente, formatação coincide e o zero-set é idêntico | sem segunda verdade canônica |
| `rad01_positive_canonical_cases` | sqrt(y)=3 ⇒ {y=9} `Complete` com conditions VAZIAS (hipótese já provada); sqrt(2x+1)=5 ⇒ {12}; pow(y,1/3)=8 ⇒ {512} | evidência SymPy 1.14 solveset + mpmath dps60 citada como numeric-evidence |
| `rad01_quadratic_radicand_exact_substitution` | sqrt(x²−5x+4)=2 ⇒ {0,5} com radicando = 4 = 2² nas duas pontas (zero tolerância) | conferência por substituição EXATA em ℚ |
| `rad01_concurrent_branch_same_target` | sqrt(y²)=3 ⇒ {−3,3} cobrindo OS DOIS ramos | sem publicação cega de um ramo só |
| `repin_p_over_q_default_domain` | pow(y,3/2)=8 passa a publicar y=4 sob domínio default Complex com status `Unknown` | o ramo principal abriga pontos complexos fora de ℚ (−2±2√3·i), logo `Complete` só fecha em Real |
| `rad01_negative_controls_named_refusals` | sqrt(y)=−3, sqrt(y)=a sem sinal, sqrt(y)=\|a\|, sqrt(sin y)=2, dois radicais concorrentes, sqrt(a·y)=3 ⇒ todos ausentes nomeados | recusa com motivo no trace `solve/radical_rhs_refusal` |
| `rad01_neighbors_and_identity` | sqrt(−y)=3 ⇒ {−9} (alvo c^q ≥ 0 força o radicando); sqrt(9)=3 ⇒ tautologia SOLV-D1; sqrt(9)=2 ⇒ vazio PROVADO | ausência vira fato, não silêncio |
| `sld08a_numerator_gt_one_literal_rhs` | pow(y,3/2)=8 sob Real ⇒ {4} `Complete` sem conditions. ATENÇÃO registrada: a missão citou y=512, conferido POR OUTRO MEIO isso é FALSO (512^{3/2}≈11585.24) | o valor publicado é o verificado, não o texto da missão |
| `sld08a_quadratic_radicand_case` | pow(x²−5x+4,3/2)=8 ⇒ {0,5} (u=∛64=4 exato em ℚ; 4³=64=8² por aritmética inteira) | conferência inteira exata |
| `sld08a_negative_controls` | pow(y,2/3)=4 ⇒ SÓ {8} (ramo principal; −8 daria −2+3.46i no ramo complexo); pow(y,3/2)=2 ⇒ ausência nomeada (t=∛4 irracional em ℚ) | nenhum `Complete` além do que a prova sustenta |
| `sld08b_symbolic_rhs_declared_hypothesis` | sqrt(y)=a com `positive(a)` ⇒ y=a² `Complete` com a hipótese VIAGANTE em conditions | ramo principal unívoco; unicidade vale até em ℂ |
| `sld08b_generic_index_and_witness` | índice genérico q=3 sob `positive(a)` exige (a³)^{1/3}=a + witness numérico da forma publicada | valida a generalização |
| `sld08b_negative_controls` | sem hypothesis, símbolo errado, apenas `nonzero`/`real`, numerador≠1, radicando ≠ incógnita (sqrt(y²)=\|y\|) ⇒ nenhuma publicação | sqrt(y²)=\|y\| não poderia publicar y=a² sem ser FALSO |

### SLD-08c — teto declarado do canal radical (7 faces, BATCH-test-pins member 2)
| Grupo | Conteúdo |
|---|---|
| `sld08c_ceiling_faces` | Sete faces de teto (`q33`, `q64_poly_radicand`, `q64_symbolic_rhs`, `q64_domain_real`, `q64_mode_generic`, `p3_over_q64`, `quadratic_radicand_q64`) publicam `failure == NotSupported`, solutions vazias e `proven_empty == false` — ausência nomeada, sem solução fabricada |
| `sld08c_controls_and_widening` | Controles q=3 e borda q=32 publicam exatamente UMA solução (o teto não sobre-recusa); alargar `limits.iterations` para 64 RE-PUBLICA a face recusada — proof-of-cause de que a recusa é o teto declarado, nunca um beco sem saída |
| `sld08c_stage_face` | A face de stage `solve/radical_rhs_refusal` é verificável SOMENTE em builds diagnósticos (`-DSYMMATH_TRACE=ON`), pois `TRACE_STEP` é no-op nos builds shipped — limitação registrada sem fingir cobertura |

### SLD-07 — vizinhos forma-FATOREADA da camada paramétrica
Mecanismo: `read_param_coeffs`/`read_x_term` passam a DISTRIBUIR produtos/potências de somas (cap de
grau permanece 2). Expectativas independentes: SymPy 1.14 solve() + mpmath dps60 (resíduo ≈1e-61).

| Grupo | Casos |
|---|---|
| `sld07_fatoreada_central` | (x−a)²+b=0 fatorado fecha (era `NotSupported`); (a,b)=(1,−4) ⇒ {−1,3} à mão; também na forma nó `Pow(base,int)` (gatilho adversarial #2) |
| `sld07_vizinhos_rename_ordem_wrapper`, `sld07_vizinhos_ordem_wrapper` | renome (y, p, q), operandos reordenados e wrappers triviais não alteram o desfecho |
| `sld07_vizinhos_sinal_escala_grau` | (x−5)²−9 ⇒ {2,8}; (3(x−2))²−9 ⇒ {1,3} (escala interna divide o radical) |
| `sld07_vizinhos_grau_um_repetido` | 3(x−a)+b ⇒ x = a−b/3 (`parametric_linear_root` widenado); binômio repetido 2(x−a)²+2b ⇒ mesmas raízes |
| `sld07_coeficientes_simbolicos` | (a·x−a)²+b ⇒ {(a±√(−b))/a}; com Real+real(a) publica par formal `Unknown` (sem claim de discriminante não há `Complete` além do provado) |
| `sld07_degenerado_raiz_dupla` | sem hipótese o discriminante NÃO é provavelmente zero ⇒ par formal; colapso de raiz dupla exige prova N1/casus |
| `sld07_negativos_recusas_nomeadas` | fator literal zero, cúbico fatoreado (teto de grau 2), expoente negativo ⇒ AUSÊNCIA nomeada; ausência ≠ vazio provado nos três |
| `sld07_negativos_colisao_misto` | folha mencionando a incógnita fora de var/var^k ⇒ recusa (a distribuição NÃO vira pattern-matching); sistema misto ⇒ `NotSupported` intacto |
| `sld07_composicao_trig_ausencia` | tan(poly)=c com argumento NÃO-linear fica FORA das dobras F2; pinado para que futuras dobras alterem estes testes conscientemente (design B2, decisão de dono) |
| `sld07_propriedade_substituicao` | cada raiz publicada volta à equação ORIGINAL com resíduo 0 por aritmética racional À MÃO (instância a=2,b=−4 ⇒ {0,4}) |
| `sld07_ordem_emissao_invariante` | ordem determinística [menor, maior] na emissão (−B−√D)/(2A) primeiro, comparando vetores SEM sort (adversarial #10) |

### SOLV-F3 fatia-1 (DEC-28) — roteador EXP/LOG sobre argumento afim
Esperados por SymPy 1.14 + mpmath dps=60; oráculo de derivação substituindo a raiz na equação
ORIGINAL e exigindo resíduo ≤ `tol_decimal`. Corpus adversarial DEC-28/F10: positive não declarado
⇒ AUSÊNCIA NOMEADA.

| Grupo | Entrada → esperado |
|---|---|
| `f3_exp_literal_positivo` | exp(x)=5 ⇒ raiz única `Complete` sob Real (monotonia estrita), x ≡ ln5 em 1e-10 |
| `f3_exp_afim_literal` | exp(2x−4)=5 ⇒ x ≡ (ln5+4)/2; `nonzero(a)` PROVADO por aritmética |
| `f3_exp_symbolic_and_provas` | exp(x)=c símbolo com witness c=3 ⇒ ln3; exp(x)=0 ⇒ PROVA de vazio (exp nunca anula); exp(x)=−2 ⇒ recusa nomeada |
| `f3_exp_adversarial_ausencia` | positive não-declarado ⇒ ausência NOMEADA; família 2πk/a bloqueia completude (Real-first honesto); exp(x²)=5 ⇒ ausência legada intacta |
| `f3_injetividade_exp_real` | exp(x)=exp(2) ⇒ x=2; exp(x+1)=exp(2x−3) ⇒ x=4; exp(x+2)=exp(x) ⇒ PROVA de vazio; exp(x+1)=exp(x+1) ⇒ identidade SOLV-D1 (nunca mente vacidade) |
| `f3_injetividade_exp_complex_ausencia` | injetividade sob Complex ⇒ recusa nomeada (família jamais fabricada) |
| `f3_log_dominio_declado` | log(x−1)=3 ∧ `positive(x−1)` ⇒ raiz única com a hipótese VIAGANTE, x ≡ 1+e³ |
| `f3_log_zero_golden` | log(2x+1)=0 ⇒ x=0 por composição inversa à mão |
| `f3_log_adversarial_ausencia` | domínio do log exige declaração (DEC-28 fatia-1) |
| `f3_injetividade_log`, `_afins` | log(x)=log(a) sem declarações ⇒ recusa nomeada; log(x+1)=log(2x−3) ∧ positivos ⇒ x=4; log(x+2)=log(x) ⇒ PROVA de vacuidade sob domínio |
| `f3_exp_lider_simbolico` | exp(a·x)=5 publica `Nonzero(a)` cobrindo o degenerado; witness a=2 ⇒ ln5/2 |

### SOLV-F3 fatia-2 (DEC-28) — `pow(a,n)=c` com casuística de base
| Grupo | Entrada → esperado |
|---|---|
| `f3b_pow_literal_base_goldens` | 2^x=8 ⇒ x≡3 `Complete` (base ∈ ℚ>0 ∧ ≠1 decidida por aritmética); 3^x=81 ⇒ x≡4 |
| `f3b_pow_expoente_afim` | 2^(2x−1)=8 ⇒ x≡2; 3^(3x)=8 ⇒ x≡1; não-nulidade provada por aritmética |
| `f3b_pow_base_simbolica_declorada` | base símbolo + hipóteses ⇒ log(c)/log(a) sob Real com `positive` viajando (gate completo do card DEC-28) |
| `f3b_pow_casuistica_base_unidade` | 1^x=1 ⇒ decisão NOMEADA por aritmética (identidade: todo x); 1^x=c≠1 ⇒ vazio; sem hypothesis ⇒ AUSÊNCIA NOMEADA (contrato no-inference) |
| `f3b_pow_base_zero_negativa_recusas` | base 0 e base negativa ⇒ AUSÊNCIA nomeada; ramos jamais fabricados |
| `f3b_pow_rhs_adversarial` | RHS adversarial ⇒ vazio provado ou ausência NOMEADA; hypothesis não declarada nunca publica valor |
| `f3b_pow_hypotheses_adversariais` | hipótese que NÃO cobre o gate jamais publica (DEC-09=A); declaração parcial não basta |
| `f3b_pow_fora_da_fatia_controles` | formas radiciais pré-existentes e argumentos não-afins permanecem com desfecho legado (a fatia é ADITIVA) |
| `f3b_gate_pins_g9_e_drift_integer` | G9: o gate é CONJUNÇÃO {nonzero(a−1), positive(c)} — sem `positive(a)` tem que dar AUSÊNCIA NOMEADA (sem este pin, enfraquecer o gate pela metade ficaria VERDE); drift `integer(x)` medido: nenhuma hypothesis alheia vaza para conditions |

### DEC-37 (GAP-I) — mesma-função-externa composta exp(g)=exp(h) / log(g)=log(h)
Semântica vinculante (docs/TODO.md §3 DEC-37): publicação = EXATAMENTE o que o machinery poly
enumera sobre g−h com status/conditions/provenance HERDADOS verbatim; nunca raiz-principal nem
upgrade de status (classe S1 proibida).

| Grupo | Casos |
|---|---|
| `dec37_exp_composta_raizes_herdadas` | exp(x²)=exp(3x) ⇒ {0,3} por fatoração À MÃO em ℚ; oráculo de derivação substitui CADA raiz na ORIGINAL |
| `dec37_exp_composta_grau3_e_parcial` | exp(x³)=exp(x) ⇒ {−1,0,1} herdados; grau ≥3 com raiz irracional ρ=1.324717957244746… (mpmath dps=60 `polyroots([1,0,-1,-1])`) como numeric-evidence |
| `dec37_exp_composta_desfechos_limites` | discrepância ⟹ vazio PROVADO (não ausência); exp(x²+1)=exp(x²+1) ⇒ identidade SOLV-D1; fora do gate ⇒ recusa nomeada |
| `dec37_log_composta_dominio` | log(x²)=log(2x+3) sob positivos ⇒ raízes válidas no domínio (log(1)=log(1), log(9)=log(9)); hipóteses viajam |
| `dec37_log_composta_heranca_unknown` | publicação não-Real não inventa sinal/completude; positivos declarados viajam VERBATIM em conditions |

### SLD-05 — DEC-27: sistemas lineares simbólicos quadrados
Oráculo externo independente: SymPy 1.14 `linsolve` + Cramer exato À MÃO; numéricos rotulados
numeric-evidence dps ≥ 60.

| Grupo | Sistema → esperado | Por quê |
|---|---|---|
| `sld05_positivas_2x2` | {a·x+y=3, x−y=1} ⇒ `Complete` (Q(atomos)) com `nonzero(det)` no canal conditions existente; a=9 ⇒ {2/5, −3/5}; a=5/2 ⇒ {8/7, 1/7} | sem API nova: reusa o canal de condições |
| `sld05_positivas_3x3` | 3×3 com det = a²b−2a−b+2 ≠ 0 ⇒ `Complete` sob `nonzero(det)`; a=7,b=1/3 ⇒ {−5/3, 39/2, −11/6} exatos à mão | Cramer simbólico |
| `sld05_vizinhos_renames_wrappers` | renome u,v + permuta de linhas preserva os VALORES; wrapper (e)+0 não altera a estrutura (D4) | invariância cosmética |
| `sld05_vizinhos_zero_espelho` | coeficiente zero explícito + linha de sinal oposto ⇒ x=1/3, y=−2/3; espelhar por −1 preserva os valores (forma estrutural pode diferir: rota Cramer/RREF renderiza num/den sem cancelar fatores comuns — limitação documentada) | contrato de forma é por array de entrada idêntico, não sob reescrita equivalente |
| `sld05_rhs_simbolo_det_literal` | det literal ≠ 0 ⇒ conditions VAZIAS (não há degenerado possível); parâmetros em ambos os lados (diagonal a·b) ⇒ `Nonzero(a·b)` publicado | hipótese só quando há símbolo livre no líder/det |
| `sld05_negativos_recusa` | det ≡ 0 simbólico, produto x·y (fora do slice), sistema RETANGULAR simbólico, x²+y=1 (grau>1) ⇒ recusa nomeada legada | slice linear é o escopo |
| `sld05_controle_discriminante` | a solução LIMPA zera o resíduo na equação original (a=9); CONTROLE: a solução do sistema PERTURBADO (RHS 3→4) NÃO zera | cobertura só conta se demonstrada falhando sob perturbação |
| `sld05_regressao_grade_racional` | grade racional byte-idêntica: {x+y=3, x−y=1} ⇒ x=2,y=1 EXATOS; sistema racional inconsistente mantém `proven_empty` LEGÍTIMO; família racional segue `NotSupported` | DEC-27 condição 3: dispatch não vaza para o caminho racional pré-intacto |

### DEC-47 GAP-AA-α e HARM-UN — fold harmônico de zeros
Rede esperada: A·sin(θ)+B·cos(θ)=0 com θ = a·x+b afim concreto ⇒ x = (arctan(−B/A)+π·k−b)/a.
Prova de completude: cosθ=0 ⇒ sinθ=±1 ⇒ divisão por cos legítima ⇒ tanθ=−B/A em ℚ-exato; a rede
π-periódica de tan coincide com os zeros. Âncoras independentes congeladas ANTES de editar
(PRE_record §2); resíduos SEMPRE na equação ORIGINAL, tol `kTol` = 1e-10. Discriminação de sinal:
sin(π/4)+cos(π/4)=√2 ≠ 0 refuta exato a rede trocada.

| Grupo | Conteúdo |
|---|---|
| `faa_alpha_zeros_core` | sin(x)+cos(x)=0 ⇒ `Complete` PROVADO (cos≠0 forcado) + `integer(k)`; gerador único arctan(−1)+π·k construído À MÃO; M-host confere \|sin(v)+cos(v)\| ≤ 1e-10; âncora EXATA rede −π/4+π·k (a trocada daria resíduo √2) |
| `faa_alpha_sign_combos` | 4 combinações de sinal (erro de sinal = S1): `Complete` + resíduo ≤ 1e-10 na eq ORIGINAL e âncora x(k=0) = arctan(−B/A) principal |
| `faa_alpha_scaled_offset` | sin(2x)+cos(2x)=0 ⇒ rede EXATA −π/8+π·k/2; 5sin(3x+π/6)+cos(3x+π/6)=0 com âncora numérica (arctan(−1/5)−π/6)/3; slope negativo −3 escala por −1/3 ∈ ℚ |
| `faa_alpha_refusals_named` | half-slope e β (c≠0) VETADOS pela arbitragem ⇒ `NotSupported` + vazio (canal A5/M3, nunca publicação) |
| `faa_alpha_wrappers_binder` | wrapper +0 preserva a MESMA família (drift-zero); `*1` NÃO é simplificado pelo canon ⇒ ausência honesta; binder BUG-13: unknown k ⇒ parâmetro livre 'n' + `integer(n)`, rede correta em n∈ℤ |
| `faa_alpha_neighbors_intact` | γ (sin(2x)−sin(x)=0) permanece `NotSupported`; cos(x)=0, tan(2x)=1, sin(x)=1/2 seguem com o mesmo número de geradores; domínio Complex NÃO publica (porta Real :1110 intacta); rename/permutação/acumulação acumulam para A=1 |
| `harmu_neg_scaled_core` | sin(−(2x))+cos(−(2x))=0 ⇒ `Complete` provado + `integer(k)`; rede [exact] π/8+π·k/2 à mão; U1 era `NotSupported`+vazio pré-lote (RED pinado) |
| `harmu_compound_angles` | −(x+1) ⇒ rede π/4−1+π·k; −(3x+π) ⇒ rede −π/4−π·k/3; resíduos na eq ORIGINAL |
| `harmu_mixed_coeffs` | 3sin(−(2x))−cos(−(2x))=0 ⇒ `Complete` + resíduo ≤ 1e-10; âncora x(0) = −arctan(1/3)/2 (host atan) |
| `harmu_parity_equivalence` | PROPRIEDADE: cada ponto da rede −(2x) cai na rede cos(2x)−sin(2x) (paridade, M1) |
| `harmu_refusals_intact` | portas honestas INTACTAS sob o retry: β (c≠0) segue sem publicação (vetado pela arbitragem AA-α) |
| `harmu_halfslope_dec53_pin` | DEC-53: sin(x/2)+cos(x/2)=0 ERA ausência firmly pineada; após o retry dobrar sinal e converter pow(q,−1)→ℚ exato vira `Complete` + rede EXATA −π/2+2π·m (resíduo ≤ 3.33e-16). Flip de contrato registrado pelo orquestrador — NÃO ler como fechamento natural; âncora x(0)=−π/2 discrimina o sinal |

---

## Padrões transversais observáveis nestes arquivos

1. **Recusa é afirmação (M3/A5).** Todo caso de ausência asserta o canal: `SolveStatus`,
   `FailureKind`, `proven_empty()`, `BoundKind`, `NumericStatus`, condições declaradas. Os blocos
   "pendentes" (`kPrepMesa2Landado`, `kShc110PurezaLandada`) imprimem PENDENTE e nunca falham até a
   arbitragem do dono — flip é UMA flag no commit do land.
2. **Esperado por outro meio (M1).** Racionais e fatorações à mão; decimais/trig contra stdlib do
   host (`<cmath>`); magnitudes altas contra SymPy/mpmath dps≥50–60 citadas como numeric-evidence;
   substituição-de-volta na equação ORIGINAL fecha a conferência.
3. **Determinismo C1.** Diversos grupos comparam duas chamadas (campo a campo, inclusive contagens)
   e comparações de vetor SEM `sort` quando a ordem de emissão é contrato.
4. **Controle negativo intra-cenário.** Julgadores são validados sabotando-se: série fabricada com
   offset +1/1000, linha de Fehlberg corrompida (−8→−7), peso corrompido, sistema perturbado — todos
   DEVEM reprovar, provando poder discriminante.
5. **Drift-zero.** Cada fix traz pinos de faces legítimas que não podem regredir (bisseção legítima,
   quadratura normalizada, grade racional, família vizinha trig), normalmente com a marca
   "[drift zero]" na descrição.