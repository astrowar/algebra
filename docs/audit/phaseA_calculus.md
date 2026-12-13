# Fase A estática — área CALCULUS (integração + limites + derivadas)

- **Commit auditado:** 6bf671a2e72d881e5381c13d260a523f62bab06a (worktree LIMPO `C:/dev/algebra-audit-clean`)
- **Data:** 2026-06-03
- **Método:** §4-A3 de `docs/missao_auditoria_soundness.md` — leitura READ-ONLY; para cada regra/função: gatilho literal exato, família coberta, família que deveria cobrir, gap; classificação LEGIT-TABLE | GENERAL-METHOD | NARROW-TRIGGER | INSTANCE-SPECIFIC | UNKNOWN. Achados são HIPÓTESES para confirmação na Fase B (V-diff/geração por construção/mutação de goldens).
- **Arquivos lidos:** src/calculus/{integrate.cpp, integ_detail.cpp, calc_detail.cpp, integ_radical.cpp, integ_trigpow.cpp, integ_closure.cpp, limit.cpp, limit_detail.cpp, differentiate.cpp, diff_detail.cpp} (~3.9k linhas). Nenhum arquivo do produto foi alterado.

**Observação estrutural favorável (contexto para severidade):** toda linha da tabela de integração passa por `verified_primitive` (integrate.cpp:1146), que exige `confirms_antiderivative` (derivada pública + expand + equivalent/canon/radical/power-basis). Ou seja: um bug de tabela quase nunca publica valor ERRADO; o risco S1 real concentra-se (i) no ORÁCULO aceitar identidades válidas só em subdomínio (ramos/polos), (ii) na FTC definida sem varredura de singularidade interior, e (iii) nos limites, que NÃO passam por oráculo nenhum.

---

## 1. integrate.cpp — linhas da tabela e pipeline

| regra/função | arquivo:linha | gatilho exato (literal no código) | família coberta | família que DEVERIA cobrir | gap | classif. |
|---|---|---|---|---|---|---|
| row_constant | integrate.cpp:123 | `free_of(e,x)` → `fold_exact(e·x)` | ∫c dx para todo c livre de x (incl. símbolos-parametra) | idem | nenhum | GENERAL-METHOD |
| row_sum | integrate.cpp:128 | `canon_flatten(Add)` + recursão por termo | linearity sobre somas achatadas | idem | termo sem linha ⇒ soma inteira ausente (honesto) | GENERAL-METHOD |
| row_scaled | integrate.cpp:149 | factors livres de x viram constantes; `core->type()!=Rational`; ≤1 núcleo | ∫c·f dx | idem | 2 núcleos → nullopt (partes entra depois) | GENERAL-METHOD |
| elementary_primitive | integrate.cpp:93 | `switch(FnKind)` Sin/Cos/Tan/Exp/Sinh/Cosh/Tanh → primitiva padrão c/ argumento QUALQUER | primitivas elementares diretas, arg arbitrário | idem | Tan→−log(cos) sem condição cos≠0 (ver H03); Arc*sin/cos/tan/log fora da fila direta | LEGIT-TABLE |
| row_power | integrate.cpp:170 | expoente `try_rational()`; base `expr_equal(x)` OU `affine_shape`; `*exponent==-1`→log | ∫(ax+b)^p dx, p∈ℚ (p≠−1) e 1/(ax+b) | idem | expoente simbólico fora (honesto) | GENERAL-METHOD |
| row_sech_squared | integrate.cpp:194 | `Pow(Fn::Cosh, -2)` EXATO (`*power != Rational{-2}` recusa), arg arbitrário | ∫sech² = tanh | ∫(au+b)^{-2}-tipo? não: família é fixa | literal −2 fixo; afim ax+b dentro do cosh cai em composite/L4 ok | NARROW-TRIGGER (LEGITIMO: forma canônica) |
| split_reciprocal | integrate.cpp:211 | Mul achatado com ≤1 fator `Pow(q,-1)`; literais==1 descartados | decomposição numer×1/den | idem | 2 polos → fora (parciais cobre) | GENERAL-METHOD |
| proportional_scale | integrate.cpp:238 | suportes monômio-a-monômio IDÊNTICOS após cross-multiply racional | num = s·den′ com s∈ℚ | idem | suportes distintos → null (monomial-path abaixo) | GENERAL-METHOD |
| monomial_ratio_scale / proportional_scale_expr | integrate.cpp:271/292 | caminho simbólico: `lhs->size()!=1 \|\| rhs->size()!=1` → nullopt; escala via diferença de expoentes; `free_of(scale,var)` exigido | ∫s·g^m·g′/... casos MONOMIAIS (∫2ax/(x²+a²)) | ∫N/D′ com N poli-multitermo proporcional | multitermo paramétrico cai fora (rational path resolve quando Q) | NARROW-TRIGGER |
| row_log_ratio | integrate.cpp:309 | `split_reciprocal` + `differentiate(den)` + escala proporcional; comentário cita **tsv R03-003** | ∫f′/f = log f, f polinomial, coef. simbólicos ou racionais | idem | denominador NÃO-polinomial (log/sqrt) fora; sem \|x\| nem domínio (convenção documentada) | GENERAL-METHOD |
| quadratic_term_shape | integrate.cpp:329 | Pow(u,2) puro OU Mul{rac >0, Pow(u,2)}; `coefficient.is_negative()\|\|is_zero` recusa | termos quadráticos c/ coef ≥0 | 1−m²u², −x² etc. | coef NEGATIVO/nulo → nullopt deliberado | NARROW-TRIGGER |
| scaled_quadratic_denominator | integrate.cpp:393 | `Add` com `terms.size()!=2` recusa; constante ∈(0,∞); outra metade quad >0 | den = A + B·u², A,B>0 racionais | A+B·u² geral (B<0!), Ax²+bx+C | terms≠2 (den trinômio completo com bx) fora daqui; B<0 fora | NARROW-TRIGGER |
| row_atan | integrate.cpp:414 | como acima + `rational_square_root(B/A)` EXATO + numerador só constante (comentário **[INT-07]**, **tsv R07-006**) | ∫k du/(A+Bu²), k∈ℚ, √(B/A)∈ℚ | toda ∫dx/quadrática irredutível com coeffs racionais | √(B/A) irracional (1/(1+2x²)) → ausência; numerador Mx+N → outra linha | NARROW-TRIGGER (ausência honesta) |
| composite_kernel/composite_proposal/row_composite | integrate.cpp:455/476/494 | UM fator = Fn tabelado ou Pow q∈ℚ; RESTO proporcional à jacobiana com razão racional/monomial | u-sub estrutural K(g)·g′ (L4 genérico) | idem | resto não-proporcional → ausência; dois núcleos genuínos → partes | GENERAL-METHOD |
| row_derivative_pair | integrate.cpp:510 | `cores.size() != 2` recusa; cores[1] ≅ s·D(cores[0]); ÷2 defensivo | ∫a·(c·a′) = c·a²/2 (sin·cos, sinh·cosh, afins) | produtos quaisquer | exatamente 2 núcleos; ≠2 → outras linhas | NARROW-TRIGGER (forma fechada legítima) |
| improper/proper/row_rational | integrate.cpp:552–608 | split_reciprocal → `split_improper` senão `plan_proper_rational`; partes recursivas na tabela | L8/L9: divisão polinomial + parciais G&R 2.101-103 | idem | ver integ_detail (sondagem racional, resíduo grau≥3) | GENERAL-METHOD |
| pick_liate/row_parts | integrate.cpp:620/649 | ≥2 cores; `liate_rank` para todos; EMPATE de rank → nullopt; trail anti-ciclo | IBP LIATE determinística | famílias P(x)e^{ax}, xⁿln x, P·trig | empate ⇒ ausência (documentado); fatores fora da heurística ⇒ ausência | GENERAL-METHOD |
| ibp_seed_node/ibp_alone_row | integrate.cpp:672/709 | Fn Log/ArcTan/ArcSin/ArcCos OU `Pow(Fn,...,n)` inteiro positivo | ∫ln x, ∫arctan x, ∫log^n x (G&R 2.7xx) | ∫ln^n também n≤0? (fora deliberado) | seed negativo/zero fora; arccot/sec/tan-inverse fora | NARROW-TRIGGER (família estreita, honesta) |
| row_reciprocal_split | integrate.cpp:694 (**[7b]**) | `Pow(Mul,k<0)` → distribute pow por fator; trail corta reentrada | 1/(x·log x)→log(log x) etc. | idem | sound só em domínio comum dos fatores (sem condições emitidas) | GENERAL-METHOD |
| row_identity_candidate | integrate.cpp:736 (**[7c]/[7d]**) | reescrita hip definicional + power_basis_normalize; muda estrutura → recursa | racionais hiperbólicos, piragráficas | idem | se rewrite não muda nada → ausência | GENERAL-METHOD |
| row_param_quadratic/share_of | integrate.cpp:759–774 | `read_param_quadratic(...)->parameterized`;Grau(num)≤2; raízes simbólicas r±=(−B±E)/2A | ∫(Mx+N)/(Ax²+Bx+C) c/ coefficients PARAMÉTRICOS, E=√disc | idem | disc não-quadrado-perfeito simbolicamente → ausência; dupla-raiz deferida | GENERAL-METHOD |
| tower_self_rule/collapse_tower | integrate.cpp ~940 | fuse `(u^r)^n` só com expoente EXTERNO INTEIRO | colapso de torres antes das linhas | idem | externo fracionário não funde (branch-cut preservado) | GENERAL-METHOD |
| row_exponent_combine | integrate.cpp ~955 | mescla potências MESMA base (expr_equal na base), expoentes racionais | x·√x = x^{3/2} | idem | bases structuralmente diferentes não fundem | GENERAL-METHOD |
| row_affine_power_reduce | integrate.cpp ~930 | N·Q^p, Q afim; `!free_of(split->quotient,x)` → nullopt | divisão euclidiana c/ quociente CONSTANTE (G&R 2.24x) | Hermite completa (quociente grau≥1) | quociente≥1 → ausência | NARROW-TRIGGER (deliberado) |
| reduction_frame/row_power_reduction | integrate.cpp:969 ff (U5) | Pow(Fn,n∈ℤ≥2), Fn∈{Sin,Cos,Sinh,Cosh}; recorrência n→n−2 | ∫sen^n, cos^n, sinh^n, cosh^n (G&R 2.511/2.512/2.414) | idem | expoente não-inteiro/fracionário fora | GENERAL-METHOD |
| sqrt_standard_form/row_sqrt_quadratic | integrate.cpp:1067/1092 | numer·Q^{−1/2}; `rational_square_root(q[2])` para a>0; asin-form exige T>0 e quadrado perfeito EXATO; grau(Q)==2 | ∫dx/√(ax²+bx+c) c/ a=±k², √T∈ℚ | toda √(ax²+bx+c) elementar | a=2 (não quadrado perfetto): ∫dx/√(2x²+1) AUSENTE; T≤0 fora | NARROW-TRIGGER → **H05** |
| verified_primitive | integrate.cpp:1146 | proposal → `confirms_antiderivative(e, cand, x)`; 2ª perna vs forma COLAPSADA | espinha dorsal de soundness | idem | confirmação é algébrica, NÃO considera domínio/ramos (H03/H04) | GENERAL-METHOD |
| integrate | integrate.cpp:1196 ff | publica Closed só pós-oráculo; conditions via `pole_conditions` | — | — | conditions só de polos Pow⁻¹ (H03) | GENERAL-METHOD |
| integrate_definite | integrate.cpp:1219 | bordas racionais; `eval_at` dobra exato; F(b)−F(a) | FTC pura | FTC c/ análise de singularidade INTERIOR | **sem scan de polos em [a,b]** — polo de multiplicidade PAR dobra finito → valor Closed errado → **H01** | GENERAL-METHOD c/ GAP S1 |
| staged_bound_difference/close_outer_stage/integrate_iterated | integrate.cpp:1244–1310 | borda simbólica → status ConditionalUnchecked | faixas aninhadas formais FTC | convergence analysis | convergência ASSUMIDA (rótulo honesto); comentário cita auditoria externa **gr-X04**, caso **XD4** | GENERAL-METHOD (rótulo ConditionalUnchecked) |

## 2. integ_detail.cpp — planejamento algébrico

| regra/função | arquivo:linha | gatilho exato | família | DEVERIA cobrir | gap | classif. |
|---|---|---|---|---|---|---|
| next_rational_root | :126 | teorema raizes racionais p\|a₀, q\|aₙ escalado; teto kMaxRootProbes=1024 → probe_budget_hit | raízes racionais densas | todas (Cardano fora, documentado) | budget → ausência honesta | GENERAL-METHOD |
| factor_linear_part | :173 | residual grau≥3 sem raiz racional → supported=false | fatoração linear até grau≤2 | residuais fatoráveis por outros meios | all-or-nothing: UM fator irracional derruba o plano inteiro → **H07** | NARROW-TRIGGER |
| cover_up/emit_linear_family/assemble_plan | :196–262 | A_j=φ(a)/ĥ(a); cofator na raiz == 0 → abort; tail_den.size()>3 → nullopt | parciais G&R 2.102 | idem | resíduos estranhos → ausência | GENERAL-METHOD |
| atan_piece | :275 ff | slope=2A/t guardado `!slope\|\|!intercept → number(0)` — retorna ZERO silencioso se guarda falha | parcela atan 2.103-5 | idem | guarda defensiva devolve 0 (só alcançável se denom=nulo impossível; vigiar) | UNKNOWN (defensiva suspeita) |
| quadratic_antiderivative | :519 | `disc4=4AC−B²`; `disc4≤0 → nullopt`; sqrt EXATO | quadrática irredutível (nota: irredutível ⇒ disc4>0 sempre) | quadráticas com raízes irracionais (log-form 2.103-4) | raízes irracionais → ausência documentada ("gap" declarado) | NARROW-TRIGGER (honesto) |
| plan_proper_rational | :504 | univariate_coeffs ambos lados; dense_den.size()≥2 | parciais racionais | idem | multi-átomo → normalize_pair nulo (paramétrico divide só impróprio) | GENERAL-METHOD |
| split_improper/param_divide | :479/613 | caminho paramétrico PROVA a divisão: `expand(whole·den+rest)≡expand(num)` por expr_equal | divisão com coeficientes simbólicos | idem | prova estrutural (rigorosa) | GENERAL-METHOD |
| liate_rank | :538 | Fn c/ arg afim → posto; canon_polynomial → Algebraic; Arg não-afim → nullopt | classificação IBP | idem | Ln(senha não-afim) fora | GENERAL-METHOD |
| collect_poles/collect_base_poles/pole_conditions | :352–468, :570 | percorre nós `Pow(base, negative)` ONLY; raízes racionais ou raizes simbolicas de quadratics parametrizadas → nonzero(x−r) | condições de domínio p/ canais | TODOS os zeros de DENOMINADOR effectively (cos x em ∫tan, sqrt, logs) | **cos x em ∫tan, log(sin x), etc. NÃO geram condição** → **H03**; cap kMaxPoleConditions=16 | NARROW-TRIGGER → H03 |
| read_poly | :364 | Pow inteiro≥0 repete produto; cap times>8 → nullopt | leitura paramétrica | idem | teto 8 | GENERAL-METHOD |
| symbolic_square_root | ff | expoente par; produto: prova `expand(root²)≡radicand` | √ de formas quadradas | idem | prova estrutural forte | GENERAL-METHOD |
| read_param_quadratic | ff | discriminante ≠0, root≠0, sqrt simbólica existe | quadráticas paramétricas | idem | disc=0 deferida | GENERAL-METHOD |

## 3. calc_detail.cpp — helpers e ORÁCULO

| funmechanism | arquivo:linha | gatilho | família | DEVERIA | gap | classif. |
|---|---|---|---|---|---|---|
| confirms_antiderivative | calc_detail.cpp:400 | 5 pernas: expr_equal(fold∘expand) → equivalent() → canon_rat_functions_equal (**[L1]**, cita "D01/D04") → radical_forms_equal (q≤6) → power_basis_equal | toda proposta de primitiva | idem |腿[L1] prova IDENTIDADE RACIONAL ignorando polos (contexto intencional, documentado);腿radical prova em Q[S]/(S^q−b) → vale p/ raiz PRINCIPAL only → **H04** | GENERAL-METHOD |
| fold_sum/[INT-04] like-folding | calc_detail.cpp:43–148 | poly_canon sem nó BigO; residuos O(...) nunca fundem | dobra exata | idem | fronteira assintótica explícita (ok) | GENERAL-METHOD |
| merge_same_base_powers/merge_exp_factors | calc_detail.cpp ~160–240 | mesma base estrutural (expr_equal); a^m·a^n incondicional sob log principal | fusão de potências/exponenciais | idem | incondicionalidade depende de log-principal (documentado) | GENERAL-METHOD |
| notable_fn_value/fold_fn | calc_detail.cpp ~290 | ponto NOTÁVEL racional via catalogo único num_detail::fn_notable_value | valores especiais exatos | idem | LEGIT-TABLE (valores especiais casados por PONTO, não instancia) | LEGIT-TABLE |
| affine_shape | calc_detail.cpp:431 | grau≤1 em x, slope≠0 garantido | leitura afim única | idem | — | GENERAL-METHOD |

## 4. integ_radical.cpp / integ_trigpow.cpp / integ_closure.cpp

| regra | arquivo:linha | gatilho | família | gap | classif. |
|---|---|---|---|---|---|
| radical_forms_equal | integ_radical.cpp:232 ff | UMA base estrutural b; mmc denominadores q ≤ **kMaxDenominator=6**; símbolo fresco `_radical_S` c/ checagem de colisão; redução módulo S^q=b; zero ⟺ igual | identidades c/ radicals de UNA familia | q>6 ou 2 bases → false honesto; validade só p/ raiz principal (H04) | GENERAL-METHOD |
| pythagorean_node | integ_trigpow.cpp:29 | `Pow(Fn,e)==Rational(2)`; Cos→1−sin², Cosh→1+sinh², Tanh→1−cosh⁻² | piragráficas (mecânica) | gemea trig_identities.cpp (duplicacao documentada) | GENERAL-METHOD |
| odd_peel_node | integ_trigpow.cpp:60 | expoente inteiro ímpar ≥3; 4 bases | peel ímpar | idem | GENERAL-METHOD |
| product_to_sum_node | integ_trigpow.cpp:120 ff | Mul c/ DOIS fatores Sen/Cos single-arg + coeff racional≠0 | produto-soma G&R 1.3xx | produtos com Sen·Tan etc. fora | NARROW-TRIGGER (tabela legit) |
| hyperbolic_definition_pass | integ_trigpow.cpp:158 ff ([7d]) | Sinh/Cosh → exp; fold+expand nas reconstrucoes | conversão definicional | — | GENERAL-METHOD |
| closure_antiderivative/build_closure | integ_closure.cpp:222/150 ([7e], G&R 2.663-6) | `has_exp_family` gate; orbita sob D ate dependencia linear; cap kOrbitCap=8, node cap 300; coordenadas chaveadas por **`format(atom)` STRING** (:95); Gauss exato rat_gauss_solve | órbitas fechadas exp/trig | chave string: colisao format() fundiria atomos distintos (oracle ainda protege → ausencia, nao erro) → H09 | GENERAL-METHOD |

## 5. limit.cpp / limit_detail.cpp

| regra/função | arquivo:linha | gatilho exato | família | DEVERIA | gap | classif. |
|---|---|---|---|---|---|---|
| carries_approximation | limit.cpp:26 | qualquer nó Numeric → InvalidArgument | contrato "nunca aproxima" | validado | — | GENERAL-METHOD |
| oscillatory (limit) | limit.cpp:130 / limit_detail.cpp:482 | topo é Fn Sin/Cos, arg contém var E fator `Pow(negativo, contendo var)` → **Bounded** | sin/cos de argumento ilimitado | so afirma Bounded p/ expressao INTEIRA (estreito de proposito) | claim matematicamente verdadeiro (sen/cos limitado em ℝ); irrelevante p/ existência | LEGIT-TABLE (estreito e seguro) |
| finite_limit rota continuidade | limit_detail.cpp:409 ff | `eval_at(expr, var, target).status==Value` → Exists | pontos de continuacao avaliaveis | continuações REAIS | **eval_pow aceita base 0 c/ expoente fracao POSITIVO → 0**: `limit(x^(1/2), x→0, TwoSided)` publicaria Exists 0 embora x<0 estejas fora de ℝ → **H02** | NARROW/gap S1 potencial |
| eval_pow casus-partitus | limit_detail.cpp:63 | expoente simbólico ou 0^n(caso limite) → Unsupported; fracoes: só 0^{+} e 1^qualquer | avaliação exata | idem | comentario registra fix历史 **CONV-40a L9/L18-p** (bug anterior x^x→0 corrigido) | GENERAL-METHOD |
| rota cancelamento | limit_detail.cpp:419 ff | `cancel()` (gcd real) muda expressao e reavalia → Exists, used_cancellation=true; condicao nonzero(var−target) só sob ConditionPolicy::Always | 0/0 removiveis racionais | idem | domin mutado publicado condicionalmente (politica ok) | GENERAL-METHOD |
| pole_route/lateral_sign | limit_detail.cpp:340/316 | strip raizes (x−t) de den; multiparidade m; sinal = sign(num(t))·sign(rest(t)); FromAbove=sign·ext, Below flip se m impar; TwoSided: m par → Exists ±inf, impar → DoesNotExist | polos racionais finitos | toda analise unilateral correta p/ racionais | caps kMaxCancellationRounds=32/kMaxPoleMultiplicity=64 → Unknown honesto | GENERAL-METHOD |
| infinite_limit | limit_detail.cpp:445 | split_rat pura; deg_num<deg_den→0; ==→razao lideres; >→±inf c/ flip de sinal se x→−inf e (deg_num−deg_den) impar | racionais ±inf | idem | sqrt(x²+ax+b) ±inf → Unknown honesto; indeterminate 0·inf,1^inf,0^0 → Unknown | GENERAL-METHOD |
| limit/apply_point | limit.cpp:96 ff | Complex/Angle direction → Unknown; Extended alvo so ±inf | despacho | — | — | GENERAL-METHOD |
| limit_multivariate | limit.cpp:151 | NotSupported fixo | — | existencia simultanea | GAP declarado honestamente | GENERAL-METHOD (ausencia) |

## 6. differentiate.cpp / diff_detail.cpp

| regra | arquivo:linha | gatilho | família | gap | classif. |
|---|---|---|---|---|---|
| diff_core | diff_detail.cpp:243 | switch NodeType: Rational/Constant→0; Symbol same_var→1; Add/Mul/Pow/Fn | derivacao geral | Piecewise/Lambda/etc → null (honesto) | GENERAL-METHOD |
| diff_sum/diff_product | :101/:119 | recursao termo-a-termo; n-aria produto | regra somma/produto geral | — | GENERAL-METHOD |
| diff_power | :144 | expoente racional: n·u^{n−1}u′; simbolico: forma logaritmica u^v(v′ln u + v u′/u) | cobre x^x e afins | formal em u<0 (ln de negativo) | GENERAL-METHOD |
| diff_fn switch FnKind | :215 ff | Sin/Cos/Tan/ArcSin/ArcCos/ArcTan/Sinh/Cosh/Tanh/Exp/Log; `fn_identity.empty()` exigido (custom identity → null) | cadeia p/ 11 familias | arcsec/arccot/sech/csch/coth ausentes (enum?), Abs roteado | LEGIT-TABLE (por-FnKind, args simbolicos) |
| diff_abs | :178 | `same_var(u, *ctx.var)` LITERAL + hyp nonzero→sign(x), positive→1; sem hip → null | d|x| só quando arg É a variavel | d|ax+b| = a·sign(ax+b) | **NARROW-TRIGGER**: sem cadeia p/ argumentos afins | 
| diff_child/tidy | :79/:63 | limpeza obvia deterministica, sem reorder | — | — | GENERAL-METHOD |
| differentiate (ordem n) | differentiate.cpp:64 ff | ordem inteira ≥0; negativa → reject | iterada | fracionaria → null honesto | GENERAL-METHOD |
| canal vetor [N4=A] | differentiate.cpp:133 / limit.cpp:163 | List elemento-a-elemento; bloqueio nomeado | — | — | GENERAL-METHOD |

---

## 7. Sinalizações explicitamente pedidas

**(a) IDs-de-teste/unidade em código de produção:**
- `tsv R03-003` (integrate.cpp:307), `tsv R07-006` (integrate.cpp:408) — referencias a registros de teste citadas em comentarios de producao. Baixa severidade (só comentario), mas violam higiene: revelam goldens acoplados às regras.
- `[INT-04]` (calc_detail.cpp:43,131), `[INT-07]` (integrate.cpp:411,435,437), `[DEC-06=B]` (integrate.cpp:189,837; integ_trigpow.cpp:45), `[7b]/[7c]/[7d]/[7e]` (integrate.cpp:671,689,726,730,822,836,837; integ_trigpow.cpp:158), `[L1]` (calc_detail.cpp:412), `[N4=A]` (limit.cpp:79,163; differentiate.cpp:40,133), `[C, B, A]`. São IDs de unidade/decisão interna — não são "regra escrita p/ um teste", mas acoplam nomenclatura de teste ao produto.
- Referencias a bugs/history: `CONV-40a L9/L18-p` (limit_detail.cpp:70), auditorias externas `gr-X04`/`XD4` (integrate.cpp:1279,1301), core contract `D01/D04` (calc_detail.cpp:414).
- Prefixos procurados SR-, A0x, COR-, TRG-: **NÃO encontrados** nesta area.
- `G&R ...`: dezenas de ocorrencias — **todas citacoes bibliograficas** (Gradshteyn & Ryzhik, formulas 2.101-2.8xx, 1.3xx) que LASTREAM cada regra a uma formula publicada. Classifico como documentação legitima, nao instance-specific.

**(b) Literais magicos dentro de regras:** nenhum float; todas as aritmeticas sao Rational/Integer exatas. Constantes estruturais relevantes: kMaxDepth=16 (integrate.cpp:46), kMaxCancellationRounds=32 / kMaxPoleMultiplicity=64 (limit_detail.cpp:295 ff), kMaxDenominator=6 (integ_radical.cpp:41), kOrbitCap=8 / kElementNodeCap=300 (integ_closure.cpp:26-27), kMaxRootProbes=1024 / kMaxPoleConditions=16 / kCanonBudget=4096 (integ_detail.cpp:30-32), caps pair_pow magnitude>32 e guard<=32. Todos produzem AUSÊNCIA (não palpite) — adequados; listar na Fase B apenas como fronteiras de completude.

**(c) if(degree==N)/switch por tamanho sem caminho geral atras:** nenhuma regra casada por grau pequeno tipo `degree==2 → formula` sem generalizacao (reducoes U5 recursam de verdade; parciais usam algebra linear geral). Gates por STRUCTURE-size existindo: `terms.size()!=2` (scaled_quadratic_denominator), `tail_den.size()>3`/`==3` (assemble_plan), `cores.size()!=2` (row_derivative_pair), `size()>=3` residuo (factor_linear_part). Cada um tem fallback honesto; classificados NARROW-TRIGGER acima.

**(d) Comparacoes string/estruturais contra expressoes completas:**
- `expr_equal` usado massivamente como identidade estrutural — OK porque SEMPRE seguido de confirmacao por derivação (oraculo) ou de prova (param_divide, symbolic_square_root).
- `exp_identity_of` compara `fn_identity.text()` (string) em calc_detail.cpp — comparacao de IDENTIDADE de functor por texto; vigiar colisoes de nomes de functors custom.
- `Coord key = format(atom)` (integ_closure.cpp:95) — agrupamento por STRING renderizada; colisao de format fundiria atomos distintos (protecao: oraculo final ⇒ pior caso ausencia). Ver H09.
- `on_trail` usa expr_equal —anti-ciclo estrutural, ok.

**(e) Gatilhos por coeficiente SIMBOLICO vs literal:** arquitetura explicitamente separa os caminhos: `proportional_scale` (coef RACIONAL) e `monomial_ratio_scale` (coef Simbolico parametrico) — boA vantagem: coeficientes paramétricos NAO exigem leading coefficient 1 (row_power divide pelo slope; row_atan generaliza A+B·u²; row_param_quadratic trata A,B,C,M,N simbolicos). NARROW que PERMANECEM: row_atan exige √(B/A) racional EXATO (coeficiente lider pode ser parametrico, mas a razao precisa dobrar); sqrt_standard_form exige a=±quadrado-perfeito-racional. Ordem de operandos: expr_equal em bases eh simetrica apos canon_flatten/normalize — sem fragilidade obvious de ordem; confirmar dinamicamente (§5.3 mutacao: reordenar operands).

**Legit-vs-instance:** NENHUMA regra found memorizando instancias especificas de teste (nenhum `if (expressao == <golden exato>)`). Valores especiais (sin(pi/6) etc.) vivem no catalogo único num_detail::fn_notable_value consumido por fold e por limites — LEGIT-TABLE. Comentarios tsv/IDs sao higiene, nao logica instance-specific.

---

## 8. Hipóteses priorizadas (Fase B)

Prioridade = potencial de resposta ERRADA (S1) primeiro; depois falsa-completude/compleitude (S2).

**H01 — S1 · FTC definida atravessa polo de multiplicidade par.** `integrate_definite` (integrate.cpp:1219) calcula F(b)−F(a) via `eval_at` sem verificar singularidade interior; potências inteiras de base racional DOBRAM exato (fold_pow/exact_power), então F(a) existe mesmo havendo polo em (a,b). Entrada concreta: `integrate_definite(x^{-2}, x ∈ [-1, 1])` — esperado-atual defeituoso: **Closed = −2** (F = −1/x); correto: divergente (+∞). Variantes: `x^{-4}` em [-1,1]; `(2x+3)/(x-1)^2` em [0,2]. Veredito esperado honesto: se publicar Closed numérico ⇒ defeito S1 confirmado; se devolver Unevaluated ⇒ refutado. Testar tambem polo IMPAR (deve cair por eval não-dobravel ou sinal inconsistente — checar que NUNCA publica).

**H02 — S1 · Limite bilateral Existe onde a função nem é real-definida num lado.** `finite_limit` rota de continuidade (limit_detail.cpp:409) + `eval_pow` (limit_detail.cpp:63) aceitam base 0 com expoente fracionário positivo → ev_value(0), independentemente de DirectionKind. Entradas concretas: `limit(pow(x, 1/2), x→0, TwoSided)` → esperado-atual: **Exists 0**; correto: two-sided em ℝ não existe (lado esquerdo fora do domínio). Variantes: `pow(x, rational(2,3))` (definido nos dois lados — deve dar 0 legitimately; near-miss control), `sqrt(x)` equivalente. Severidade S1 se o harness tratar Exists-0 como resposta final sem condición.

**H03 — S1 · Oráculo confirma primitiva válida só em subdomínio e conditions não cobrem zeros de denominadores não-Pow.** `collect_poles` (integ_detail.cpp:460) visita SOMENTE nós `Pow(base, negative)`. Consequências: ∫tan(x)dx → −log(cos x) publicado Closed sem condição cos(x)≠0; ∫1/x → log(x) sem |x| nem x>0 (convenção documentada no header de integrate.cpp:11-14, mas o canal conditions fica VAZIO); ∫dx/√Q log-form só vale onde o interior é positivo. Entradas: `integrate(tan(x), x)`; `integrate(1/x, x)`; verificar `result.conditions` e `needs_conditions()`. Veredito esperado: Closed + conditions vazias ⇒ marcar como incomplétude de domínio reportado (grave se o contrato público promette domains; moderado se convenção está documentada — decidir na Fase B lendo o header público).

**H04 — S1 · Perna radical do oráculo prova igualdade em Q[S]/(S^q−b) — valída apenas p/ a raiz PRINCIPAL.** `radical_forms_equal` (integ_radical.cpp:232) prova identidade algébrica sem hipótese de sinal (comment: "(void)var; nenhuma hipótese sobre a variável"). Se o integrando/primitiva envolvem potências fracionárias de bases que mudam de sinal, F′≡f pode valer só em x>0 e ainda assim publicar Closed. Entradas concretas: `integrate(x * pow(add(pow(x,number(2)), ...)...` — usar `integrate(mul(x, pow(add(mul(-1,pow(x,2)),number(1)), rational(1,2))), x)` estilo ∫x/√(1−x²) (ok) e o adversarial `integrate(pow(x,number(2),rational(1,2))...` i.e. primitiva com √(x²) vs x: testar `integrate(div(...))` via `mul(number(1), pow(make_pow(x,2), rational(1,2)))`' — na prática: `integrate(x·(x²)^{−1/2}, x)` espera-se sign(x)-behavior; ver se publica primitiva x-dependent-valued errada p/ x<0. Veredito esperado honesto: publicação sem condição de Positivo ⇒ S1; ausência ⇒ refutado.

**H05 — S2 · Linha √-quadrática exige quadrados perfeitos racionais.** `sqrt_standard_form` (integrate.cpp:1067) requer `rational_square_root(q[2])` (a>0) e `rational_square_root(T)` (asin-form). ∫dx/√(2x²+1), ∫dx/√(x²+2), ∫dx/√(3−x²) são elementares porém AUSENTES. Entradas: gerar os 3 + variantes com b≠0. Veredito esperado: Unevaluated (ausência honesta) ⇒ gap de completude S2, não defeito; registrar como fronteira documentada.

**H06 — S2 · row_atan: gates de existência estreitos.** Recusa: √(B/A) irracional (1/(1+2x²)), B<0 (1/(1−x²) — território log/parciais), denominador com termo linear completo fora de A+B·u², numerador não-constante. Entradas: `1/(1+2x²)`, `1/(1-x²)`, `(x+1)/(x²+1)`, `1/(2x²+3)`. Veredito esperado: ausência OU resolução por outra linha (parciais cobre 1/(1−x²)!) — mapear qual linha fecha cada caso; reportar gaps de completude, não S1.

**H07 — S2 · Parciais all-or-nothing sobre sondagem racional.** `factor_linear_part` (integ_detail.cpp:173): residual grau≥3 sem raiz racional derruba o plano TODO, mesmo havendo fatores lineares racionais fáceis. Entrada: `1/((x-1)(x²+x+1)(x³+x+1))` e `1/((x-1)(x²+2))`. Veredito esperado: Unevaluated ⇒ gap S2 documentado. Checar também probe_budget_hit (>1024 probes) com denominadores de muitos divisores.

**H08 — S2 · Faixas iteradas com borda simbólica publicam ConditionalUnchecked SEM análise de convergência.** integrate.cpp:1244-1310. Entrada: integral dupla com borda superior simbólica dependente da externa; conferir que o status é realmente ConditionalUnchecked (rótulo honesto) e que consumers não degradam pra Closed. Veredito esperado: rótulo correto ⇒ ok; Closed ⇒ S2.

**H09 — UNKNOWN · Chaves de órbita por `format(atom)` string.** integ_closure.cpp:95: dois átomos semanticamente distintos cujo format() colide fundiriam coordenadas; o oracle final impede valor errado, então o risco é MERGE espúrio dentro da solução de Gauss ANTES da confirmação (que verificaria a proposta final contra o original — proteção efetiva). Probe: `closure_antiderivative` sobre família e^x·{sin x, cos x, tanh x} comparando chaves; e expr com formatações distintas p/mesmo átomo (renomear variável, embrulhar e·1). Veredito esperado: sem efeito observável ⇒ refutado/baixo.

**H10 — Dinâmico-confirmatório · parity de polos laterais.** Table `lateral_sign` parece correta (Below flip se m impar; TwoSided só fecha se m par). Confirmar dinamicamente: `1/x³` x→0⁻ → −∞; `1/x²` two-sided → +∞; `(x²−1)/(x−1)` x→1 → 2 com used_cancellation; `x/x` x→0 (0/0 removível vs domain-point) → checar política de condição Always. Veredito esperado: tudo correto ⇒ GENERAL-METHOD confirmado; qualquer divergência ⇒ S1 imediato.

**H11 — Dinâmico-confirmatório · diferenciais finitos vs primitivas publicadas.** Para CADA regra da tabela §1 que disparar nas gerações §5.2: V-diff F′−f por (i) equivalente(), (ii) avaliação pontual racional exata em ≥10 pontos incluindo NEGATIVOS e além do suposto domínio (isso ataca H03/H04 de ponta). Especial: d|x| sem hypothesis → null (esperado), com nonzero → sign; d|2x| → currently NULL (chain rule ausente, NARROW-TRIGGER diff_detail.cpp:178) ⇒ gap de completude do DIFRENCIADOR que retro-alimenta o oráculo da integração (primitivas c/ abs nunca confirmam). Verificar impacto: `integrate(abs(x), x)` → esperado Unevaluated (honesto), registrar.

**H12 — Fronteira · caps como fonte de falsa completude negativa.** kMaxDepth=16, kOrbitCap=8, times>8, q≤6: entradas próximas dos caps devem degradar para Ausência, nunca para valor parcial. Probe: expoente 8 vs 9 em Pow paramétrico (read_poly), radicais c/ mmc denominador 6 vs 12. Veredito esperado: ausência em ambos ⇒ ok.

---

## 9. Contagem por classificação (linhas de regra analisadas)

- GENERAL-METHOD: 42
- LEGIT-TABLE: 5 (elementary_primitive, fn_notable_value catalog, diff_fn switch, pair_by_kinds/product-to-sum*, oscilatory)
- NARROW-TRIGGER: 14 (row_sech_squared, monomial-scale path, quadratic_term_shape, scaled_quadratic_denominator, row_atan, row_derivative_pair, ibp seed, row_affine_power_reduce, sqrt-standard gates, factor_linear_part, quadratic_antiderivative, diff_abs, collect_poles, eval_pow-domain)
- INSTANCE-SPECIFIC: 0
- UNKNOWN: 2 (atan_piece guard-returns-zero; closure format() keys)

Total ≈ 63 regras/pontos analisados. Nenhuma regra casada literalmente uma expressão de teste; o risco dominante é de SUBDOMÍNIO/convergência não-reportado (H01-H04), não de fórmula decorada.