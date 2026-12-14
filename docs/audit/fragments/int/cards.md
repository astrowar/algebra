# Cards de auditoria — FRENTE INTEGRAIS (worker shc-int @ 467de06)

## SHC-INT-01 — Catálogo A1/AVALIATIVO: linhas de `integrate` GENÉRICA vs FORMA-CASADA
**Veredito: OK (catalogado)** · Evidência: leitura fontes + probes `.szwork/shc-int/int_probe.{cpp,jsonl}` (94 casos) + `verify_int.py --selftest` verde.

| Linha | file:line | Condição de disparo | Classificação | Vizinho fora da forma recebe |
|---|---|---|---|---|
| row_constant | integrate.cpp:127 | free_of(e,x) | **GENÉRICA** | — |
| row_sum | integrate.cpp:132 | Add achatado; TODO termo tem linha | GENÉRICA (aléssera: 1 termo sem linha ⇒ soma inteira ausente) | ausência honesta |
| row_scaled | integrate.cpp:153 | constantes saem; UM núcleo recursivo | GENÉRICA (2 núcleos ⇒ partes, não aqui) | ausência honesta |
| row_power | integrate.cpp:174 | expoente racional; base = x ou afim ax+b | GENÉRICA dentro de Q+afim | expoente simbólico/base não-afim → ausência |
| elementary_primitive + nó Fn | integrate.cpp:87 / :~960 | arg==x direto; afim divide slope; jacobianna paramétrica monomial | GENÉRICA | ∫e^{x²} ausente (PC-08 ✓ não-elementar honesto) |
| row_sech_squared | integrate.cpp:201 | Pow(cos/cosh,−2) EXATO, mesma base tan/tanh | **FORMA-CASED** (pinada) | args afins/outras potências → ausência; INT-05/INT-06 AGUARDA-ESCOPO confirmado (TODO.md:19, :174) |
| row_log_ratio | integrate.cpp:318 | split_reciprocal + numer ≟ s·den' (suporte-a-suporte em Q OU monomial simbólico) | GENÉRICA (mecanismo via differentiate público) | multi-monomial simbólico → ausência (LR-06/07); irracional nunca aproxima |
| row_atan | integrate.cpp:423 | den = A+B·u² (A,B∈Q⁺, u afim), √(B/A)∈Q, num constante racional | **FORMA-CASED generalizada** (constantes gerais) | AT-02 1/(1+2x²), AT-09, AT-06 1/(a²+x²) → ausência honesta; AT-08 (x+1)/(x²+1) fecha via L8 |
| composite_kernel/row_composite | integrate.cpp:~470/:503 | UM fator núcleo tabelado (Fn ou Pow expoente Q); resto ∝ jacobiana g′ por expand/fold | **GENÉRICA f(g)g′** — funciona SEM simplify prévio (PC-05 (x+x)·sin(x²) ✓); g′ dispensa forma literal (PC-04 2x+2 ✓; PC-02 razão 1/2 ✓; LR-05 escala simbólica monomial ✓) | 2x·sin(x³) → ausência (PC-07); escala não-monomial simbólica → ausência |
| row_derivative_pair | integrate.cpp:519 | exatamente 2 núcleos, um ∝ derivada do outro | GENÉRICA família a·a′→a²/2 | PC-09/PC-10 fecham |
| row_rational (L8/L9) | integrate.cpp:606 + integ_detail.cpp split_improper/plan_proper_rational | divisão euclidiana (Q e paramétrica PROVADA); parciais = teorema-raiz-racional + Ruffini sobre Q | divisão GENÉRICA; **fatoração limitada a Q** | polos simbólicos/múltiplos quadráticos ímpares/Cardano → ausência (ver INT-001/INT-004) |
| pick_liate/row_parts | integrate.cpp:639/:658 | ranks Log<InvoTrig<Alg<Radicate<Trig<Exp (enum integ_detail.hpp:87) | GENÉRICA heurística | **empate ⇒ nullopt explícito (:645), determinístico**; ciclos cortados por trilha; PC-11 x·tanx ausência honesta |
| ibp_alone_row | integrate.cpp:~730 | semente log/arcsen^k inteiro positivo, dv=dx | GENÉRICA | PC-14/PC-15 fecham e verificam |
| row_exponent_combine + merge_same_base_powers/merge_exp_factors | integrate.cpp:899; calc_detail.cpp:~190/:~230 | bases estruturalmente iguais, expoentes Q | LEI (não tabela): a^m·a^n incondicional | ver SHC-INT-05 (sombronamento de ramo) |
| tower_self_rule | integrate.cpp:~870 | colapso (u^r)^n só com n INTEIRO externo | LEI | EX-05/EX-07 fecham; EX-06 √(x²) ausência honesta (reproduz H04-negativo) |
| row_sqrt_quadratic | integrate.cpp:1101 | Q denso c/ líder quadrado-perfeito racional exato (+分 por N=sQ′+r) | FORMA-CASED na fronteira Q-exata | H05 reproduzido: √(2x²+1), √(3−x²) ausentes; √(x²+2)? ver AT/PQ map |
| row_power_reduction (U5) | integrate.cpp:1014 | recorrência mecânica sen/cos/sinh/cosh^n | GENÉRICA por kind | — |
| row_affine_power_reduce | integrate.cpp:942 | N·Q^p, quociente CONSTANTE | GENÉRICA | quociente grau≥1 → ausência |
| closure_antiderivative | integ_closure.cpp (órbita+Gauss R) | famílias exp/trig; órbita fecha ≤8 elementos | **GENÉRICA (coeficientes indeterminados — zero memória de integrais)** | CL-01..06 todos fecham e verificam numericamente |
| integrate_definite | integrate.cpp:~1230 | FTC + varredura polo interior (CAL-001 fix pin) + PV fatia recíproca-linear | GENÉRICA mecanismo | fronteira racional-exata no VALOR (INT-002) |
| pole_conditions (F4) | integ_detail.cpp collect_poles/restricted_pole_source | zeros racionais de bases Pow⁻ + fontes DEC-11A | GENÉRICA | ORC-01: tan/Real publica nonzero(cos x) ✓ (DEC-11A landed) |

## SHC-INT-02 — ORÁCULO de derivação como defesa anti-fabricação
**Veredito: OK** (rede de segurança CONFIRMADA dinamicamente).
- MUT-1 (.szwork/shc-int/mut1_row_power_sabotage.patch): sabotagem do divisor n+1 em row_power → rebuild → mesmo probe: 6 flips Closed→Unevaluated (PC-13, EX-01/05/07, L8-06, DFN-06), **ZERO WRONG publicado**; restore md5 baseline idêntico.
- Verificador independente (quadratura mpmath dps=60 vs F(b)−F(a), 13 pares/polinômio) acha **0 erros** nos 94 casos base.
- Nota estrutural (→ SHC-INT-05): as pernas do oráculo compartilham a camada de normalização usada pelas linhas.

## SHC-INT-03 — Semeante fold_sum: regra geral ou tabela implícita?
**Veredito: REGRA GERAL com fronteira declarada — sem tabela implícita.**
calc_detail.cpp:66-180 (LikeFold/route_fold_term/fold_sum): fusão por monômio canônico (poly_canon compartilhado) para formas polynomial-like; contagem de cópias estruturalmente idênticas (INT-03) cobre formas fora do domínio; resíduos O(...) = absorção contratual (primeiro exemplar vence).
Provas diretas (op=fold, identidades avaliadas numericamente): FL-01 2x+3x→5x ✓; FL-02 x+(x+1)→2x+1 ✓; FL-03 x+(−x)→0 ✓; FL-04 x²+x² ✓; FL-05 √x+√x→2√x ✓; FL-06 sin x+sin x ✓; FL-07 eˣ+eˣ ✓; FL-08 tan+tan ✓; FL-09 log+log ✓; FL-10 O(x⁴)+O(x⁴)→O(x⁴) ✓; FL-14 x·x⁻¹→1 ✓; FL-15 x^{1/2}·x⁻¹→x^{−1/2} ✓; FL-16 eˣ·e⁻ˣ→1 ✓; FL-17 ✓; FL-18 ✓.
Vizinhos que NÃO fecham (todos honestos, identidade ainda verdadeira — registrados em INT-003): FL-11 O(x)+O(x²) sem absorção hierárquica; FL-12 a·x+b·x simbólico; FL-13 3√x+√x.

## SHC-INT-04 — S3 · lacuna paramétrica: discriminante b² não resolve (sqrt(Symbol) inexistente)
**Severidade: S3 (gap)** · Evidência: integ_detail.cpp symbolic_square_root (~:1215) — caso-base só cobre Rational/Pow/Mul; Pow(b,2) recursa em sqrt(b) → nullopt para símbolo b. read_param_quadratic (~:1245) exige discriminante quadrado estrutural ⇒ toda parcial com disc=b² cai.
Probes: LR-06 (ax+b)/(x²+bx), LR-07 (ax+b)/(x²+c), PQ-01 1/(x²+a²), PQ-04 ax/(x²−ax), PQ-05 1/((x−a)(x−b)) → TODOS unevaluated despite closed form disponível (log-form com raízes simbólicas r±=(−B±E)/2A já implementada p/ disc numérico). Contraexemplo de completude; AUSÊNCIA é segura (nunca valor errado). PQ-02 x/(x²−a²) mostra o caminho FUNCIONA quando disc=4a² chega comoPow(a,2)×(-4)… (fecha com conditions nonzero(x±a) ✓).
Impacto: família paramétrica completa de racionais próprios bloqueada quando o discriminante é quadrado de símbolo simples.

## SHC-INT-05 — S4 · fragilidade arquitetural: oráculo compartilha a camada de fusão com as linhas
**Severidade: S4 (fragilidade; nenhum defeito observado).**
confirms_antiderivative (calc_detail.cpp:~355) prova via fold_exact+expand+equivalent+canon_rat_functions_equal+radical_forms_equal+power_basis_equal — a MESMA fold/poly_canon que alimenta as propostas. Independência existe contra a TABELA (mutação testada, SHC-INT-02) mas NÃO contra uma fusão canônica errada (proposer e oracle concordariam). Mitigação atual: as fusões são matematicamente justificadas (SHC-INT-06) e pinadas por goldens. Risco: edição futura de fold_exact/canon sem golden específico de fusão poderia fabricar som sound. Proposta (não implementada): golden de regressão dedicado às leis de fusão (FL-14..16 já servem de modelo em tools/audit/).

## SHC-INT-06 — OK · lei de expoentes a^m·a^n e torres: sombreamento de ramo ANALISADO
**Veredito: OK (sound sob semântica de log principal).**
merge_same_base_powers (calc_detail.cpp:~190) funde potências de base estruturalmente igual INCONDICIONALMENTE. Prova: pow(a,r)=exp(r·Log a); e^{mL}·e^{nL}=e^{(m+n)L} é identidade do exp (sem crossing). Torres (integrate.cpp tower_self_rule ~:870) só fundem expoente externo INTEIRO: ((u^r)^n com n∈Z) — wrap de Arg multiplicado por inteiro n preserva congruência mod 2π ⇒ identity exata. EX-05 ((x^{1/2})²→x²/2) e EX-07 ((x+1)^{1/2})²→ verificados numericamente. EX-06 √(x²) permanece ausência honesta (|=x| não dobrado).
Nota cruzada (S4-informacional): limits trata pow(x,2/3) como raiz real ímpar (nota CAL-002); integrate usa convenção de log principal — inconsistência de CONVENÇÃO entre módulos registrada, sem efeito observável nesta frente.

## SHC-INT-07 — LIATE determinístico; empates explicitamente recusados
**Veredito: OK.** pick_liate (integrate.cpp:639): ranks explícitos (enum PartsRank, integ_detail.hpp:87); empate de posto ⇒ nullopt (:645, comentado "escolha ambígua"); fator não classificável ⇒ nullopt; ciclo sen·cos cortado por trilha anti-ciclo (:661). Determinismo: probe 2 execuções, md5 idêntico (61353fce…). Tie-break invisível porque NÃO existe escolha arbitrária.

## SHC-INT-08 — Definidas: FTC publica só valores dobra-que-exato; polos/PV pins verdes
**Veredito: parcia­l — pins OK, gap S5 registrado (INT-002/S3-pins OK).**
- CAL-001 regression PIN verde: DFN-01 x⁻²[−1,1]→Divergent ✓; DFN-10 polo-em-borda→Divergent ✓; DFN-02 x⁻¹[−1,1]→PrincipalValueOnly=0 ✓ (verificado por definição de PV simétrico).
- Gap S5 (declared design "frontiers RACIONAIS EXATOS"): DFN-03 ∫₁²dx/x e DFN-05 ∫₀¹√x dx → Unevaluated apesar de primitiva verificada — valores F(a)/F(b) transcendenciais não dobram. Impacto: Toda definida com resposta log/trig/√ indisponível via API pública.
- Varredura de polos cobre só bases Pow⁻ com raízes racionais; polos irracionais de Fn (tan/log) não escaneados — inalcançável na prática porque bordas são Racionais e eval_at falharia antes (DFN map); nota teórica S5.

## SHC-INT-09 — INT-05/INT-06 sec/csc/Weierstrass: AGUARDA-ESCOPO CONFIRMADO
**Veredito: OK (ausências declaradas, honestas).** TODO.md:19 (INT-05 Weierstrass AGUARDA-ESCOPO) e TODO.md:174 (INT-06 sec/sech kinds pendente extraídos U7) confirmados; residual_inventory SR-47 (kind Sec/Csc ausente na AST) coerente. Nenhum probe encontrou tentativa meio-sucessora (zero publicação parcial). Parciais sobre Q reproduzidos: L8-01 (3 lineares distintos) ✓, L8-02 (raiz repetida) ✓, L8-04 x⁴−1 completo ✓, L8-08 potência de quadrática redutível ✓; gaps declarados no código mantidos: disc4≤0 ("ramo log 2.103-4: gap", integ_detail.cpp piece_antiderivative), cauda ímpar multi-quadrática (INT-02 fronteira), Cardano (factor_linear_part supported=false).

## SHC-INT-10 — Órbita closure: técnica genuinamente genérica
**Veredito: OK.** CL-01 x·eˣ, CL-02 eˣ·sen x (=eˣ(sen x −½eˣcos…)), CL-04 e^{2x}sen 3x (coeficientes −3/13, −9/26 corretos!), CL-05 x²eˣ, CL-06 soma — todos fechados E verificados por quadratura independente. Cap órtica 8/nó 300 devolvem ausência honesta; sistema degenerado→nullopt; integrando zero→nullopt. Zero memorização: tudo é D+expand+Gauss em Q.