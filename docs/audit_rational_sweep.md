# Varredura completa de especialização em Rational (src/ + include/)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: **L-RAT fechado 2026-12-27 (`a48c588a`)** — `rational_quotient` migrado para `canon_rat_div` (nullopt em denominador zero); `checked_long_*` mantidos (overflow de `long long`, não aritmética racional) e veto de `carries_approximation` mantido como contrato de exatidão do `limit`.

Pedido do dono: varredura em TODAS as funções de src/include; localizar qualquer uma que tenha
`Rational` e identificar se é **obrigatório** ou se poderia usar tipo numérico genérico. Executada
por quatro auditores paralelos (core/algebra-engine-internal/calculus/solver-linalg-numeric), sem
nenhuma modificação de código nesta fatia. Este arquivo é o registro BRUTO; o resumo executivo e as
ações vivem em `docs/rational_specialization.md` §5.

**Legenda de veredito:**
- `[OBBRIGATÓRIO]` — portão de prova/exatidão: publicar ou decidir depende de aritmética exata em Q; converter produziria prova falsa ou decisão sem epsilon nomeado.
- `[GENÉRICO-PODIA]` — regra formal/passagem estrutural/apresentação/diagnóstico onde o valor nunca é decidido; um nó Numeric entraria sem risco (alguns são os próprios PRECEDENTES POSITIVOS já corrigidos).
- `[HÍBRIDO]` — decide em Q corretamente mas tem fronteira adjacente onde propagação genérica fecharia cobertura (rotulada ~) sem tocar prova.
- `◆` = sítio NÃO catalogado antes desta varredura.

## Contagem por módulo

| Módulo | Obbrigatório | Genérico-podia | Híbrido | Leitura |
|---|---|---|---|---|
| core + internal (shared) | dominante (~85%) | hash/format/text/trace/semente | minoritário | quase tudo é fundinho de prova — como deve ser |
| algebra/engine/internal | dominante | duplicatas de reuso (raiz/MMC/divisão/conversão) | seeds e podas mistas | o problema aqui é REUSO FALTANTE, não especialização indevida |
| calculus | ~55% | folds/fusões formais + alvos Constant | gates asimétricos (limit↔integrate) | melhores candidatos a conversão da casa |
| solver/linalg/numeric | ~80% (inclui cadeias ◆ não catalogadas: eigen, LP/simplex, Cardano/Ferrari witnesses, Mat-03/04, bisseção/multiplicidade) | transporte/render/witness ~ | rotas de apresentação ~ prontas | specialização legítima; gaps são COBERTURA/canal, não tipo |

---

## Tabela 1 — core + internal compartilhado

| arquivo:linha | função | uso | veredito | justificativa |
|---|---|---|---|---|
| include/symmath/core/equivalence.hpp:38-46 | equivalent() | contrato: true só com prova | [OBBRIGATÓRIO] | API booleana de prova; nó genérico sem canonização produziria true sem demonstração |
| include/symmath/core/equivalence.hpp:60 | compare_values() | ordena só literais Rational | [OBBRIGATÓRIO] | ordem matemática sem epsilon é "mentir", não "não sei" |
| include/symmath/core/equivalence.hpp:87-91 | structural_order/less | desempate por payload | [GENÉRICO-PODIA] | ordem canônica de apresentação; valor nunca vira verdade |
| include/symmath/core/expression.hpp:27,87 | Node::rational / NodeType::Rational | par inteiro normalizado na AST | [OBBRIGATÓRIO] | única verdade do valor exato; perder a fronteira D29 exato/aproximado |
| include/symmath/core/expression.hpp:123 | rational_value() | default 0/1 p/ não-Rational | [OBBRIGATÓRIO] | zero-mágico documentado; exige try_rational com consequência matemática |
| include/symmath/core/expression.hpp:133 | try_rational() | optional estrito | [OBBRIGATÓRIO] | porta "ausência ≠ palpite" codificada |
| include/symmath/core/expression.hpp:189-197 | number()/rational() fábricas | normalização + reject den==0 | [OBBRIGATÓRIO] | numeral exato publicado passa pela fábrica; truncar publicaria numeral falso >2^63 |
| include/symmath/core/integer.hpp+integer.cpp | TODO o tipo (from_decimal, divmod, pow, gcd, comparação, to_decimal…) | aritmética arbitrária exata | [OBBRIGATÓRIO] | fundinho de Q; bugs "falham alto em vez de publicar número truncado" |
| include/symmath/core/integer.hpp:104 | hash_integer | hashing de limbs | [GENÉRICO-PODIA] | organizacional; colisão nunca decide nem publica |
| include/symmath/core/rational_value.hpp+.cpp | construtores/predicados/comparadores/igcd | normalização única na fábrica; ordem por produto cruzado | [OBBRIGATÓRIO] | "sem truncamento e sem estimativa — operandos são inteiros arbitrários" |
| include/symmath/core/rational_value.hpp:66 | operator<< | impressão | [GENÉRICO-PODIA] | apresentador puro (#ifndef SYMMATH_NO_IO) |
| include/symmath/core/rational_value.hpp:78 | std::hash<Rational> | lookup determinístico | [GENÉRICO-PODIA] | nunca fundamenta prova |
| src/algebra/simplify.cpp:61 | unit_denominator | escolhe entre candidatas equivalentes | [GENÉRICO-PODIA] | decide custo, não validade |
| src/algebra/simplify.cpp:76,94,149,154,169 | telas DEC-09/BUG-21/regras radical/product-square | expoente literal, positive declarado | [OBBRIGATÓRIO] | sqrt(x²)→x exige positive(x); match aproximado seria regra não-sound |
| src/algebra/simplify.cpp:197 | negated_core | reconhece −1 literal | [HÍBRIDO] | extração estrutural genérica; reconhecimento de −1 exige literal |
| src/algebra/structural.cpp:100 | condition_collapsed | prova canônica de colapso Nonzero | [OBBRIGATÓRIO] | veto de domínio depende de prova |
| src/algebra/structural.cpp:169-193 | split_fraction/numerator/denominator | gcd monômico exato | [OBBRIGATÓRIO] | fração publicada precisa reconstruir exatamente; fora → NULL explícito |
| src/algebra/structural.cpp:219-248 | substitute/replace_deep | casam por expr_equal | [GENÉRICO-PODIA] | reescrita estrutural; tipos novos propagariam sem risco |
| src/algebra/structural.cpp:311 | linear_step | acumulador Q + promoção a double | [HÍBRIDO] | dobra em Q e propaga ilha explicitamente |
| src/algebra/structural.cpp:339 | fold_linear | publica valor dobrado literal | [OBBRIGATÓRIO] | "JAMAIS fabricamos um Rational falso a partir de um double" |
| src/algebra/structural.cpp:354 | fold_rat_int_pow | potência inteira exata ou ausência | [OBBRIGATÓRIO] | 0^-m nunca publica |
| src/algebra/structural.cpp:369 | fold_pow | expoente inteiro decide; senão degrada à ilha | [HÍBRIDO] | decide em Q quando íntegro; propagation honrada nos demais |
| src/algebra/structural.cpp:384 | fold_fn_exact | Sign/Abs/Floor sobre Rational | [OBBRIGATÓRIO] | floor é poda por valor; over double erraria negativos |
| src/algebra/structural.cpp:405 | fold_fn_trans | projeta Rational→double p/ transcendentes | [HÍBRIDO] | projeção para ilha com domínio verificado; resultado não-finito = ausência |
| src/core/assumptions.cpp:47 | has_integer | consulta enum de hipótese | [GENÉRICO-PODIA] | homônimo; nenhum valor lido |
| src/core/assumptions.cpp:55 | has_positive | bound racional não-negativo prova positividade | [OBBRIGATÓRIO] | inferência sound embutida na consulta |
| src/core/complexity.cpp:52,60 | footprint estimation | bytes de num/den | [GENÉRICO-PODIA] | métrica de representação, nunca publica valor |
| src/core/equivalence.cpp:20,34,46,55-63 | compare_rational/polynomial_equivalence/transcendental_equivalence/equivalent×3 | prova por diferença canônica nula / identidade exata | [OBBRIGATÓRIO] | é A API de prova; false="não provado", jamais palpite (D3) |
| src/core/equivalence.cpp:73 | compare_values | só NodeType::Rational | [OBBRIGATÓRIO] | decisão de ordem sem epsilon |
| src/core/equivalence.cpp:141,168,197 | compare_payload/structural_order/less | desempate determinístico | [GENÉRICO-PODIA] | canonicalização, não decisão matemática |
| src/core/expression.cpp:166,183 | rational_value/try_rational | acessório estrito | [OBBRIGATÓRIO] | porta defensiva canônica |
| src/core/expression.cpp:314-333 | fábricas number/rational | reject + normalização | [OBBRIGATÓRIO] | canal único sem teto |
| src/core/expression.cpp:443 | expr_equal | compara payloads exatos | [OBBRIGATÓRIO] | igualdade estrutural trata como prova dentro de equivalent |
| src/core/format.cpp:62,88 | dump_complex_node/dump | impressão fiel | [GENÉRICO-PODIA] | formatador não decide |
| src/core/head.cpp:29 | structural_type | enumerador como tag | [GENÉRICO-PODIA] | transporte de identidade |
| src/core/node_invariants.cpp:29,81 | hold_mode/root_of index | literal inteiro exato de controle | [OBBRIGATÓRIO] | instrumentação tipada; índice negativo não nomeia raiz |
| src/core/nodes.cpp:22,32,230 | hold()/hold_kind_of/root_of | tags de controle fail-closed | [GENÉRICO-PODIA] | decodificação de enum, não quantidade |
| src/core/symbol.cpp:14 | is_rational | gate de tipo da torre | [OBBRIGATÓRIO] | chamar Numeric de "racional" violaria D29 |
| src/internal/notable_angles.* | tabelas kQuarterMarks/pi_special_at/mark_hit/inverse_* | residue ∈ Q, lattice exato, fail-closed | [OBBRIGATÓRIO] | publicação de valores especiais exige match exato |
| src/internal/notable_angles.cpp:65 | mag_key | chave expressional | [HÍBRIDO] | mismatch degrada para ausência, nunca publicação falsa |
| src/internal/poly_canon.cpp | DONA da aritmética canônica (rat_*, canon_*, leaf_key injetiva, prune_zero, canon_is_zero, divisão polinomial, tower read, rat_of) | todo o miolo | [OBBRIGATÓRIO] | segunda verdade aqui significaria provas inconsistentes; chave injetiva é condição da prova |
| src/internal/rat_detail.cpp | Gauss/Bareiss/Lagrange/rref (SLD-05) | eliminação exata em Q pura por decisão | [OBBRIGATÓRIO] | entrada não-racional → ausência estruturada, nunca palpite |
| src/internal/rat_detail.cpp:234 | rat_determinant | escala por MMC inline | [HÍBRIDO] ◆ | reimplementa integer_lcm da MESMA unidade em vez de chamá-la (reuso faltante) |
| src/internal/sqrt_detail.cpp | isqrt_floor/exact_sqrt | donas compartilhadas | [OBBRIGATÓRIO] | prova de quadratura perfeita; miss é ausência |
| src/internal/text.cpp:39,45 | Buffer::integer/rational | formatação | [GENÉRICO-PODIA] | evita segunda regra de formatação |
| src/internal/trace.hpp:43 | trace_expression | modo diagnóstico | [GENÉRICO-PODIA] | fora do caminho publicado |
| src/internal/trig_identities.* | pi_coefficient/periodic_residue/trig_id_equal/RatZ engine/is_unit | forma racional exata pós-rewrite | [OBBRIGATÓRIO] | motor de prova transcendental; residuo aprox cairia no polo errado |

## Tabela 2 — algebra/engine/internal: DUPLICATAS de reuso faltante

O problema deste bloco NÃO é especialização indevida (domina [OBBRIGATÓRIO] consumindo canon_rat_*
corretamente) — são segundos exemplares já caçados pelo pedido anterior e ainda vivos:

| # | Duplicata viva | Dona que já existe | Sítios |
|---|---|---|---|
| 1 | raiz inteira (sqrt+laço de ajuste / busca-binária) | detail::isqrt_floor (sqrt_detail.cpp:10) | complex.cpp:143 int_sqrt; expand_factor_detail.cpp:93 isqrt_floor |
| 2 | sqrt-exato de racional | detail::exact_sqrt (sqrt_detail.cpp:23) | complex.cpp:158 exact_rat_sqrt; expand_factor_detail.cpp:106/113 int/rat_square_root; **ode_special.cpp:109 integer/rational_square_root (dentro de src/, pode incluir internal/)** |
| 3 | divisão/inverso racional manual | canon_rat_div (poly_canon.cpp:502) + branch negativo de rat_pow_integer (:75) | expand_factor_detail.cpp:85/89/545; trig_solve não |
| 4 | conversão Rational→Expression fora da via única | canon_rat_expr (poly_canon.cpp:552, declaradamente ÚNICA) | factor.cpp:27 content_expression (perde caso inteiro→number) |
| 5 | produto manual de racionais | canon_rat_mul / canon_tower_read | trigonometric.cpp:583 nested_power_rule |
| 6 | MMC de denominadores | integer_lcm (rat_detail.cpp:121) | content_of (expand_factor_detail.cpp:527); rational_primitive_part (polynomial.cpp:774); inline em rat_determinant (rat_detail.cpp:234) |
| 7 | potência inteira de base racional | rat_pow_integer (poly_canon.cpp:70) | rules.cpp:59 fold_rational_power; structural.cpp:356 fold_rat_int_pow |
| 8 | montagem manual de Rational | canon_rat_neg/div/add | **ode_special.cpp:128-145 rational_negate/quotient/plus (segunda verdade aritmética dentro de src/ — alvo pendente do §2 do doc)**; ode_special.cpp:244 checked_long_* contêiner próprio de overflow |
| 9 | (menor) seed polinômio-unitário | não existe canon_poly_one() | trig_identities.cpp:360, simplify_detail.cpp:16, polynomial.cpp:149/300/504, rational.cpp:287 |

Demais linhas da tabela bruta do auditor algebra confirmam consumo correto de canon_rat_* em:
rules.cpp (fold_rational_chain/probes), complex.cpp campo ℚ(i), expand_factor_detail.cpp fatoração,
factor.cpp comparações unitárias, polynomial.cpp derivada/discriminante/Euclides mônico,
rational.cpp parciais, simplify_detail.cpp, structural.cpp guards, trigonometric.cpp parsers Euler.

## Tabela 3 — calculus (melhores candidatos a conversão)

| arquivo:linha | função | veredito | justificativa |
|---|---|---|---|
| calc_detail.cpp:155 fold_sum / :283 fold_product | [GENÉRICO-PODIA] | fusão aditiva/multiplicativa é regra formal; literais Numeric hoje ficam termos singleton (sem soma errada) |
| calc_detail.cpp:185-215 as_powered_factor/merge_same_base/exponential_node_of | [GENÉRICO-PODIA] | a^m·a^n=a^{m+n} vale p/ expoentes fora de Q (make_add no expoente bastaria); x^{√2}·x^{√2} não funde hoje |
| calc_detail.cpp:306-417 exact_power/notable/pi_angle/tabelas | [OBBRIGATÓRIO] | decisão de VALOR e enclausuração de π exigem Q |
| calc_detail.cpp:490 rational_exponent_of | [HÍBRIDO] | leitor simples; virar leitor+caminho simbólico desbloqueia os folds acima |
| calc_detail.cpp:557 affine_shape | [HÍBRIDO] | formas intermediárias caem em nulo silencioso com slope simbólico |
| calc_detail.cpp:591-622 domínios/gates log | [OBBRIGATÓRIO] | certificação ℝ e log(q<0) são decisões em Q |
| diff_detail.cpp:32-77,120 podas de zero/um | [OBBRIGATÓRIO] | política DIFF-GENERIC registrada: double não autoriza decisão de zero sem epsilon |
| diff_detail.cpp:183 rational_slope_of | [GENÉRICO-PODIA] | o PRÓPRIO comentário prova "vale para qualquer q real≠0" — restrição Q desnecessária |
| diff_detail.cpp:312 diff_core | [OBBRIGATÓRIO] | já corrigido (case Numeric→zero); restante default é ausência honesta |
| differentiate.cpp:22 integral_order / :182 mixed_partial_of | [HÍBRIDO] | integralidade é requisito real, MAS o canal escalar devolve null MUDO — assimetria remanescente (irmãs try_* já nomeiam InvalidArgument) |
| differentiate.cpp:116 derivative_orders | [GENÉRICO-PODIA] | descarte silencioso de ordens ilegíveis; migrar p/ try_derivative_orders |
| differentiate.cpp:139-238 try_* | [OBBRIGATÓRIO] | recusa tipada correta |
| integ_radical/integ_trigpow (estruturais) | [OBBRIGATÓRIO] | prova em Q(atom)[S]/(S^q−b) e identidades específicas do expoente 2/ímpar |
| integ_trigpow.cpp:112 product_data | [GENÉRICO-PODIA] | sen·cos→½[…] é incondicional p/ QUALQUER coeficiente; fator Numeric derruba o nó |
| integ_closure.cpp coord/Gauss | [OBBRIGATÓRIO] | coeficientes indeterminados = álgebra linear exata em Q |
| integrate.cpp guards :181-241 | [HÍBRIDO] | guards CEGOS a zeros vindos de nó Numeric (0·x⁻¹ escapa) — irmã do padrão B-03 |
| integrate.cpp:300 row_power / :1372 tower_self_rule / :1430,:1480 recorrências | [OBBRIGATÓRIO] | ∫xⁿ não-elementar fora de Q é matemática certa; (u^r)^n exige n∈Z; divisões de grau exigem Q |
| integrate.cpp:932 composite_kernel / :988 row_pow_parametric | [GENÉRICO-PODIA] | u-sub K(g)g′: proposta x^{n+1}/(n+1) é FORMalmente válida p/ expoente não-Q — o oráculo provaria d/dx; hoje cai em nulo silencioso |
| integrate.cpp:1186 row_reciprocal_split | [GENÉRICO-PODIA] | distribuição já funciona fora de inteiros; só o teste de sinal usa Q (adequado) |
| integrate.cpp:1387 row_exponent_combine | [GENÉRICO-PODIA] | x·x^r→x^{1+r} é lei formal; expoente não-Q impede fusão |
| integrate.cpp:1605 row_sqrt_quadratic paramétrico | [HÍBRIDO] | líder simbólico cai fora havendo linha irmã paramétrica — costura ausente |
| integrate.cpp:2008 bordas Constant/simbólica | [HÍBRIDO] | face definida tem canal SYM-BOUND; semi-reta morre em symbolic_bounds — assimetria entre canais |
| integrate.cpp:2117-2470 raízes/PV/FTC/ladder | [OBBRIGATÓRIO] | teoremas de intervalos float-free por design (DEC-55 proíbe amostragem p/ decisão de polo) |
| integ_detail.cpp:1716 integrates_symmetric_argument | [GENÉRICO-PODIA] | **PADRÃO REMANESCENTE nº1**: type-check NodeType::Rational onde o comentário admite qualquer real≠0 — ∫₋ᶜᶜodd(a·x)=0 morre com coef Numeric |
| integ_detail.cpp:626 coeff_is_zero | [HÍBRIDO] | zero não-dobrável infla poly_degree; poderia delegar a canon_is_zero |
| integ_detail.cpp:752 polos irracionais F4 | [HÍBRIDO] | superconjunto honesto, mas assimétrico entre canais (coberto só no gate FTC) |
| integ_detail.cpp PV (1325-1580) | [HÍBRIDO] | Puiseux é gap v1 NAMEADO — escopo, não bug |
| limit.cpp:63 apply_point | [GENÉRICO-PODIA] | **PADRÃO nº4**: alvo Constant (π/2) → Unknown SEM FailureKind nomeado |
| limit.cpp:29 carries_approximation | [HÍBRIDO] | veto total de Numeric INCONSISTENTE com integrate/diff pós-genéricos — decisão pendente de alinhar |
| limit_detail.cpp motor continuidade/polos/Taylor | dominância [OBBRIGATÓRIO] | proof-of-limits por multiplicidade/grau é teorema exato em Q |
| limit_detail.cpp:~960 polynomial_factor | [GENÉRICO-PODIA] | **PRECEDENTE POSITIVO**: já trata Numeric como átomo polinomial |
| limit_detail.cpp:1001 tails | [HÍBRIDO] | SIGN do scale é decisão real; Negative-Numeric escaparia do sinal |
| series.cpp:371 taylor_rational_coeffs (Laurent) | [GENÉRICO-PODIA] | **PADRÃO nº2**: canal Laurent exige Q onde Taylor (:262 push_series_term) JÁ propaga constantes exatas (e¹=e) |
| series.cpp:571 monomial_on_base/integrate_monomial | [GENÉRICO-PODIA] | **PADRÃO nº3**: ∫ c/(e+1)·base^{e+1} é propagação formal; coef não-Q cai em nulo; só polo simples exige recusa real |
| series.cpp convergence (|r|<1, tetos ±2048) | [OBBRIGATÓRIO] | convergência exige ordem decidível (DEC-32(i)) |
| series.cpp symbolic_path/geometric_split | [GENÉRICO-PODIA] | caminho simbólico com band declared é o modelo honesto — ligar ratio-Numeric nele |
| headers include/symmath/calculus/*.hpp | [HÍBRIDO] | política documentada pós-fix é ASIMÉTRICA (diff/integrate aceitam; limit veta) — alinhamento é decisão do dono |

## Tabela 4 — solver/linalg/numeric

Domínio massivamente [OBBRIGATÓRIO]; a specialização aqui é LEGÍTIMA (cadeias de prova inteiras).
Sítios ◆ = não catalogados antes desta varredura:

| bloco | veredito | nota ◆ |
|---|---|---|
| cardano_detail: icbrt_floor/exact_cbrt/cube_root_expr | [OBBRIGATÓRIO] | ◆ família de portões de RAIZ além de exact_sqrt (cuboperfect) |
| cardano_detail: Viète/Cardano/Ferrari/quartic witnesses | [OBBRIGATÓRIO] | ◆ cada passo preserva identidade exata das raízes; witness certificado |
| cardano_detail: scale_quartic_to_integers | [OBBRIGATÓRIO] | ◆ normalização inteira é pré-condição |
| numeric.cpp: seed_bracket/eval_exact trocas de sinal | [OBBRIGATÓRIO] | ◆ demonstração de signo exige avaliação exata |
| numeric.cpp:147 bracketed_root / :171 definite_integral | [HÍBRIDO] | ◆ recusas de estimativas/bordas fora de Q; ◈ rota de apresentação ~ rotulada fecharia sem tocar bisseção |
| numeric.cpp:192 approximation_of | [GENÉRICO-PODIA] | ◈ canal central de APRESENTAÇÃO ([lo,hi]→Approximation, DEC-07=B) |
| ode_exact: normalize_powers tetos fits_long_long (:330-424) / fold_rational_constants (:1323) | [HÍBRIDO] | ◆ tetos int64 AUXILIARES não catalogados (doc removeu só o teto de exact_sqrt) |
| ode_exact: wronskian/collapse_pythagorean | [OBBRIGATÓRIO] | ◆ independência linear e √(a²+b²) são provas de identidade |
| ode_families.cpp:381 rational_expression | [GENÉRICO-PODIA] | ◆ teto int64 local arbitrado — candidata a Integer arbitrário |
| ode_families.cpp:387 solve_power_series | [OBBRIGATÓRIO] | ◆ recusa de coef não-racional IDÊNTICA à de ode_exact, não catalogada |
| ode_special.cpp:109 integer/rational_square_root | [OBBRIGATÓRIO] | ◆ CÓPIA LOCAL do quadrado-perfeito que sobreviveu à consolidação §2 — dentro de src/, PODE incluir internal/ |
| ode_special.cpp:128-145 rational_negate/quotient/plus + :244 checked_long_* | [GENÉRICO-PODIA] | ◆ segunda verdade aritmética local contrária ao contrato canon_rat_* |
| ode_special.cpp: monic_system/residual_audit | [OBBRIGATÓRIO] | ◆ inversibilidade do líder Laurent = condição Nonzero-style em Q |
| solve.cpp: low_degree_roots | [HÍBRIDO] | fórmula exata de grau baixo + transporte |
| solve.cpp: integer/rational_nth_root (:550) | [OBBRIGATÓRIO] | ◆ espelho ímpar do exact_sqrt p/ índice n |
| solve.cpp: exp/log/power routes (:804-1111) | [OBBRIGATÓRIO] | ◆ família de recusas exp/log não itemizada antes; ◈ saída poderia carregar ~ separado da prova |
| solve.cpp: render/relatórios | [GENÉRICO-PODIA] | ◈ coluna ~aproximada caberia sem tocar Complete/Unknown |
| solve_detail: divisor_candidates/signed_sqrt/quadratic_roots/Bhaskara/deflação | [OBBRIGATÓRIO] | teorema da raíz racional + BHÁSCARA exato + resto ZERO DIVIDINDO |
| solve_detail: is_rational_one/read_x_term | [HÍBRIDO] | poda por valor legítima só em Q; genérico exigiria propagação estilo DIFF-GENERIC |
| trig_solve: síntese harmônica a·sin+b·cos/√(a²+b²) | [OBBRIGATÓRIO] | ◆ combinação de amplitude/fase exata não itemizada |
| eigen.cpp: charpoly/vetores/pares verificados/extensão Q[√d]/deflate/multiplicidade/completude ≥3 | [OBBRIGATÓRIO] | ◆ CADEIA EIGEN INTEIRA fora do Bucket A — todas provas de identidade/resíduo em Q |
| eigen.cpp: chaves estruturais + fallback unsupported | [GENÉRICO-PODIA/HÍBRIDO] | ◈ fallback poderia reportar autovalores ~ rotulados |
| linear_programming/lp_detail: simplex/razão mínima/fase-1/tableau | [OBBRIGATÓRIO] | ◆ LP SIMPLEX fora do Bucket A — vértice ótimo exige restrições EXATAS; degenerescência com double trocaria o vértice |
| matrix.cpp: fold_product/poda de zero/unidade | [HÍBRIDO] | gêmeo de diff_core pré-DIFF-GENERIC: estrutura genérica, poda só em Q |
| linalg/solve.cpp: Gauss/LU/Cramer/RREF/Mat-03/Mat-04/formal-inverse | [OBBRIGATÓRIO] | ◆ blocos Mat-03/04 não catalogados; pivô simbólico → Nonzero(pivô), nunca aproximação |
| linalg render_*/parametric_* | [GENÉRICO-PODIA/HÍBRIDO] | ◈ superfície de render é espaço natural p/ valores ~ |
| numeric/ode.cpp RK4/DP/Adams: malhas/estágios/tolerâncias | [GENÉRICO-PODIA] | aritmética de MÉTODO; nada publica prova; saída já ~implícita |
| numeric/ode.cpp parse_condition/initial | [HÍBRIDO] | ◆ estado inicial fora de Q recusa; ◈ estado ~ rotulado seria apresentação legítima |
| numeric/optimize/roots/sum/value: witnesses/BoundKind Estimated | [GENÉRICO-PODIA] | ◈ CAMINHO EXEMPLAR: Witness/BoundedValue já é o formato ~ nativo do módulo — modelar os refusos dos outros módulos nisso |
| numeric/roots.cpp: cauchy_bound/synth_divide/multiplicidade | [OBBRIGATÓRIO] | ◆ bounds de Cauchy dimensionam a busca; Ruffini com resto conferido é prova de witness |
| numeric/sum.cpp: wynn ε-algorithm tetos | [HÍBRIDO] | ◆ kMaxWynnOrder=12 anti-drift de DENOMINADOR — restrição de MEIO (representação), não de prova |
| numeric/value.cpp: trusted_value/n_value promotes | [HÍBRIDO] | ◈ slot natural p/ modo "~aproximado rotulado" sem alterar canal de prova |

## Conclusões da varredura

1. **A espinha dorsal está correta**: ~80% dos sítios são portões de prova legítimos — a disciplina
   "sem prova nada publicado" é o que sustenta o valor da casa. Conversão em massa NÃO é o caminho.
2. **Onde falta genericidade são 6 padrões remanescentes** (todos com precedente interno pronto):
   symmetrical-argument (integ_detail:1716), Laurent-vs-Taylor (series:371), integral-termo-a-termo
   (series:571), u-sub de expoente não-Q (integrate:932), alvo Constant em limit (limit:63), ordens
   silenciosas em differentiate (:116/:182). Cada um tem irmão já corrigido copiável.
3. **Reuso faltante concentra-se em 9 grupos** (§ Tabela 2) — incluindo duas segundas verdades
   aritméticas VIVAS dentro de src/ (ode_special.cpp) que o §2 do doc deixou implícitas.
4. **Canais de apresentação ~ já existem maduros** em src/numeric/ (Witness/BoundedValue/BoundKind
   Estimated/Dec-07) — são o modelo a copiar para os refusos ◆ de solver/limit/series, em vez de
   criar semântica nova.