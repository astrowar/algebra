# BUGS — defeitos conhecidos medidos do SymMath (registro 2026-12-16)

> Registro dos DEFECTOS confirmados-por-medição-reproduzível (não-gaps-de-capacidade: aqui entra
> valor/status publicado que mente sobre o que foi provado). Cada item: o-que-foi-medido + evidência +
> onde-a-correção-mora. Itens-cuja-correção-exige-opção-do-dono estão cross-referenciados em
> **`docs/BLOCKING.md`** (seção A); itens-corrigidos-hoje no registro §3. Gaps-de-capacidade-recusa-honesta
> NÃO-são-bugs(regra-da-casa: recusa≠defecto; vivem em TODO_old/relatórios-de-auditoria como lacunas).

## §0. TRIAGEM-DO-DONO (diretiva-8, 2026-12-16) — disposição por item

Classes: **RL→NS** = limitação-real→comportamento-DEVE-ser-recusa-nomeada(NãoSuportado/resource-limit/domínio-com-motivo); sem-expansão-de-capacidade-para-mascarar-insoundness · **DEF→FIX** = defeito-dentro-de-domínio-já-suportado→correção-mínima-de-honestidade(alinhar-publicação-com-prova) · **INV** = investigar-quando-a-zona-for-tocada. Texto-integral-da-diretiva: `docs/decisoes_dono_2026-12-16.md` §Diretiva-8.

| Item | Classe | Disposição-registrada |
|---|---|---|
| B-01 (SHC-179) | RL→NS | Bracketing-sob-descontinuidade=limitação-real-do-método→converter-publicação-Rigorous-em-recusa-nomeada(detecção-de-divergência-resíduo-relativo=mecanismos-de-recusa;opções-c34-válidas-como-escolha-de-mecanismo) |
| B-02 (SHC-180/O1) | RL→NS | Massa-fora-amostra/panels-subnormais=limitação-real-da-quadratura-amostrada→ausência/warning-em-vez-de-Converged+trustworthy=1;guard-generalizado=mecanismo-de-recusa |
| B-03 (cluster 104/144/163/113/142/143) | RL→NS | Indeterminados/fora-domínio=log-limitações-matemáticas-reais→HARMONIZAR-para-recusa:nos-sítios(kMulZero-Extended-recusa/fold_pow-guard-pow(0,0)-seguindo-pin-da-casa/simplify-guard-0·x⁻¹/series-integral-gateiam-ANTES-do-fold-cancel/XDO-03-cobre-base−1);central-vs-local(D4)narra-a-wiring |
| B-04 (null-subst 159/153) | DEF→FIX | Paridade/abort-defect→harmonização-recusa-nomeada(JÁ-enfileirada-TODO-§3-BUG-null-subst;irmã-replace_part-precedente) |
| B-05 (família-node_invariants 044/105/154/GAP-AW/131) | DEF→FIX | Validação-de-input-malformado→recusar-malformado(nomeado);choice-central-vs-local-segue-mesa-D4-mas-o-mínimo=recusa-em-arquitetura-qualquer |
| B-06 (SHC-169) | DEF→FIX (lean NS) | Descarte-silencioso-nunca-aceitável;lean=recusa-tipada(op-B-do-pin)até-publicar-completa-projetada |
| B-07 (SHC-178-i/ii) | DEF→FIX | (i)-veredicto-falso-sem-sinal→classificação-verdadeira(post-assemble);(ii)-montagem≥1e12=limitação-numérica-real→ResourceLimit-tipado(op-B-fit-diretiva) |
| B-08 (SHC-173 bare-catalog) | RL→NS (lean) | Notação-sem-parênteses=escolha-de-capacidade;lean=recusa-tipada+diagnóstico(op-B);devocional-aceita-só-com-gatilho-de-demanda |
| B-09 (SHC-174 teto-texto) | RL→NS | Teto-32bits-PERMANECE(limitação-real)+diagnóstico-honesto-motivo+coluna(op-B);parser-bignum-trigger-deferred |
| B-10 (SHC-187 escape) | DEF→FIX | Saída-deve-roundtrip OU recusar:escape-ou-recusa-em-emissão-para-nomes-non-grammar-safe(silencioso-cru-insuficiente-frente-à-diretiva;D17-choice-entre-mecanismos) |
| B-11 (SHC-171 ±0) | DEF→FIX | Consistência-interna(acoplamento-declarado-header×código)—fatia-canon;non-expansão |
| B-12 (SHC-168 ponte) | DEF→FIX (lean NS) | Doc-sozinha-insuficiente;normalizar-fixpoint-acotado(Gate-1-medido-zero-pins)OU-recusar-aplicações-encadeadas-com-parâmetro-stale |
| B-13 (SHC-158 guard-collapse) | RL→NS | Publicação-de-hipótese-falsa-sem-sinal→recusa/aussência-para-TODOS-os-predicados-no-colapso(pin-flip-ready-kShc158ColapsoLandado;diretiva-confirma-postura-recusa) |
| B-14 (SHC-110 ODE) | DEF→FIX (lean NS) | Preferir-recusa/downgrade-unverified-À-publicação-sob-residual-self-consistent-questionável |
| B-15 (parser.c:439 string) | DEF→FIX | Mensagem-runtime-stale→atualizar-para-verdade-medida(24-nomes/catálogo-atual;varredura-de-testes-de-mensagem-primeiro) |
| B-16 (ABSTRATAS-S2b) | INV | Dívida-registrada-sem-repro-completo→investigar-quando-zona-abstrata-for-tocada |
| RES-PERF (SER-HANG i-iii) | RL (declarado) | Manter-como-limites-de-custo-documentados;otimização-com-gatilho-de-consumidor |
| wd-warning (16>clamp-15) | DEF→FIX menor | Decidir-lado-da-intenção-original(default-ou-clamp) e alinhar |
| O5 (refutado) | — | Sem-ação(precedente-de-autocrítica-por-medição-independenteda-executor) |

## 1. ABERTOS — soundness/publicação-falsa (ordem por severidade medida)

### B-01 · SHC-179 — bracket-apertado-near-polo-uni-lateral vaza `Converged/Rigorous/trustworthy=1` em equação SEM raiz (S1-NOVA)
Bracket `[1/3−10⁻ᵏ,1]` (largura≈1, só UMA ponta near-polo) faz o cap ×4-pontas exceder qualquer resíduo-atingível ⇒ publicação Rigorous sem raiz existir (k=16/18/20 medido; f(w)≈3.4e15–5.1e15≠0 verificado-Fraction-exato; k≤15 recusado MAS por luck-magnitude-probabilístico). Brackets simétricos apertados fecham ACIDENTALMENTE (polo-cai-no-mid-exato→non-amostrável). Distingue-se do F1 (mecanismo-diverso; F1 corrigido em `626c8ea`). Evidência: tmp/briefs/reports/shc_cycle_034_residual_surfaces_map.md (opções-com-custo A/B/C no registro-central). Correção: BLOCKING-A (escolha-de-opção-do-dono).

### B-02 · SHC-180/O1 — guard-de-massa fecha INSTÂNCIAS não CLASSES: amostra-única-nonzero-desliga-o-guard (S1/S2)
`nintegrate_black_box` com massa-escondida-fora-amostra publica `Converged 0±1e-15 trustworthy=1` vs verdade 2e-3 EXATA (evals=5 todas-zero). O1 (QA-s1fix mediu): gauss coef−300 → UMA amostra-nonzero desliga `zero_span/saw_nonzero` → publicado 0±1e-15 vs verdade 0.10233 (14 ordens acima da cota); coef−2900 (panel-subnormal) → 0.03291. MESMA classe-do-SHC-176 (corrigido nas instâncias em `9b4d7cd`) via variação-trivial-de-parâmetro. Veredito-de-classe-c34: guards-desligados⇒toda-matriz-reabre-ao-pré-fix (paridade-total; ablação). Evidência: shc_cycle_034 + tmp/qa-s1ffre/. Correção-generalizada: BLOCKING-A (guard-de-massa-generalizado vs warning-aditivo vs combinado).

### B-03 · Cluster-definedade — publicações-de-indeterminado-inconsistentes-cross-camadas (S1 candidato na mainline)
- **SHC-104**: `kMulZero` (src/engine/rules.cpp:102-131) publica **0·(±∞ / complex-infinity / indeterminate) = 0**; guard DEC-13(a) cobre só Pow-negativo-literal; Extended escapam. Triplo-concorde: sympy (0*oo=nan) · a própria casa (`equivalent(mul(0,+inf),0)=FALSE` — o motor RECUSA o que a regra PUBLICA) · reach via fábricas públicas + extreme_for(). Zero-pins-cobrem-o-caso. Endurecimento ~5-10 LOC EST mas DEC-13 GOVERNA a regra ⇒ exige arbitragem (qual guarda vence).
- **SHC-144/163**: `fold_pow` dobra pow(0,0)→1 e integrate publica **Closed x+C** / definite [0,1]→**Closed 1**, lavando 0⁰≡1 que o próprio oráculo recusa (equivalent(z00,1)=F; simplify preserva); guard-138v2 `carries_div_zero_atom` pega pow(0,−k) MAS NÃO pow(0,0) (assimetria-na-mesma-linha ∫c dx); perna-1-structural compara lados já-foldados (contorna-o-oráculo-por-ORDEM-DAS-PERNAS). Pin-flip-ready `kClusterDefinedLandado` (tests/calculus_integral_series_test.cpp).
- **SHC-113**: simplify publica 0·x⁻¹→0 sem guard (comment BUG-21 :107-110) enquanto irmão-engine RECUSA (DEC-13(a)) e equivalent não-prova nem-sob-{nonzero x}; leak-especificamente-numerador-zero (não-S1: valor-correto-em-x≠0; alvo=inconsistência-intra-casa).
- **SHC-142/143**: `series(log(x²−1)−log(x−1),·,0)` publica `x − x²/2 + O(x³)` (fold cancela log(-1)−log(-1) ANTES-do-gate-de-coeficiente; contrato-é-'séries-reais'; limits RECUSA-a-mesma-expressão); iterada `∫₀¹∫₀ˣ dy/(y−x)dx` publica ConditionalUnchecked PORTANDO log(-1) (fallback-staged ignora CAL-001/DEC-55; XDO-03 só-pega-bases-colapsando-em-zero-LITERAL).
Evidência: relatórios-c16/c18/c24/c28 + cases tsv respectivamente. Correção: BLOCKING-A #1 (gate-central-canônico; prep-verificado; c30-b mediu que o canônico JÁ codifica a política sound `rat_pow_integer`→nullopt que o engine NÃO consulta — trabalho restante é contrato+wiring, NÃO capacidade).

### B-04 · SHC-159/153 — substituto-nulo: ABORT-do-processo no perfil-default + face-topo-silenciosa
Null-in-tree → reject vazando pela face-pura de `substitute` → **exit=127 (abort) medido no perfil NO_EXCEPTIONS**; null-no-topo → silencioso-indistinguível-de-resposta; from-nulo → no-op. Irmã `replace_part` recusa-nomeada-upfront o MESMO input (assimetria-de-endurecimento registrada). Mesmo choke-point-para-6-overloads. Evidência: relatórios-c26/c27. Correção-dispatchable-sem-arbitragem (harmonização-à-recusa-nomeada-existing-family): TODO.md §3 fila-menina (BUG-null-subst).

### B-05 · Família-node_invariants — fábricas/guards-sem-segunda-linha-de-defesa (robustness; S1 POTENCIAL em release)
- **SHC-044**: rules.cpp :139/:151-152/:197/:206 indexam args[0]/args[1] SEM guarda (irmão trig_zero:187 vigia); nós malformados construíveis por fábricas públicas arity-permissivas (make_fn(kind,{})/rebuild em nodes.cpp:62-66); RED-literal: assert '__n < size()' rc≠0 (NUNCA-publicação-de-valores); em release-sem-_GLIBCXX_ASSERTIONS poderia ser leitura-fora-de-faixa-silenciosa=S1-POTENCIAL.
- **SHC-105/B05**: special_zero_rule:208 args[0]-sem-guardo (abort rc=127 via make_fn(Log,{}) público); **Pow arity-3 malformado publica `x` DESCARTANDO args silenciosamente** (publication-wrong-value adjacente); node_invariants_hold DETECTA mas o motor não consulta.
- **SHC-154**: `Index{Position,0}`/`{FromEnd,0}`/negativo POD CONTORNA-a-fábrica-validadora→OOB-read order[-1] (assert medido; Release=UB; 3 modos medidos); assimetria-vs-guard-local-que-o-fix-SHC-150-deu à face replace_part.
- **GAP-AW**: rebuild(Rational,{x})→publica-dumpando-"0" (arg-drop→valor-plausível-literal; gradação-DEC-56-mais-próxima-de-S1-da-classe).
- **SHC-131**: buracos-do-detector-central: aridade-de-relacionais (EvNot-binário passa VALID); ordem-negativa-de-Derivative ({1,-2} passa VALID).
- **Dado-duro-c30-a**: ablação-B2 removendo-as-2-LOC-do-guard-de-null-central-em-push_operand ⇒ ctest 29/31 + **2 SEGFAULT distantes** (contract_api_shape/usage_scenarios) ⇒ ~18 fábricas × 20 call-sites dependem-de-um-choke-point-de-2-LOC-sem-segunda-linha-de-defesa.
Evidência: relatórios-c07/c16/c21/c26/c30. Correção: BLOCKING-A (arbitragem-estrutural node_invariants.hpp:1-7 = mesa_decisoes D4: guard-central-reutilizando-regras-do-detector ~40-60+10-20 EST blast-radius-28-rebuilds-em-8-TU vs guard-local-15-30-EST+divergência-permanente).

### B-06 · SHC-169 — `solve_values` descarta-SILENCIOSAMENTE-incógnitas-além-da-1ª (S2-MASKING; possivelmente-o-máis-danoso-da-zona-solver)
Sistema-2×2-completo→linha-size=1 `[3/2]`, y→1/2 SOME sem canal; header-promete-"cada-incógnita"; find_instance entrega duas; with_status/status=Values (DEC-15-não-cobre-coluna); ZERO-pins-cobriam-o-caso. Pin-flip-ready (tests/solver_systems_multi_test.cpp runner-novo; op-A publicar-todas / op-B recusa-tipada). Evidência: relatório-c29. Correção: BLOCKING-A (decisão-do-dono entre opções).

### B-07 · SHC-178-i/ii — classificação-overflow×canal-de-status mente nas bordas (S2-classe)
(i) ∫₀¹⁰⁰⁰e^xdx CONVERGENTE classificado **Diverged+InvalidArgument** por inf-no-double-na-borda (veredicto-falso-sem-sinal—recusa-excessiva-que-minte-sobre-a-causa); (ii) ∫₀²1e12·x→**Converged/failure=None** com payload **ZEROED-DEFAULT** (montagem≥1e12 ausente-sem-rebaixar-status—classify-before-assemble em integrate.cpp:404-406; direção-conservadora-mas-status-claim>MARCADO). Pins-flip-ready (`kPrepMesa3Landado`; tests/calculus_integral_series_test.cpp). Evidência: relatório-c33 + qa-s1ffre O-series. Correção: BLOCKING-A (op-A post-assemble-canal-honesto / op-B resource-limit-tipado-pré-assemble / combinado-por-sítio).

### B-08 · SHC-173 — bare-catalog-name-seguindo-fator-sem-'(' vira produto-símbolo SEM diagnóstico (S1-classe dual-read; DEC-49-Q2)
`sin x`→mul(sin,x); `abs -3`→abs−3; `log 10`→log·10; end-to-end-via-adapter-real: `diff("sin x","x")` publica **[exato] sin** (controle-com-parênteses dá cos(x) verde). Fora-da-cobertura-documental(grammar.md não-cobre); ZERO-tests-pinneiam(campo-livre-para-arbitragem). Dual-read-honesta: gramática-consistente=gap-documental vs notação-devocional=S1-classe(se-usuário-espera-derivação-de-senx). Pin-flip-ready (ui/tests/test_parser.c; macro SMU_PREP_SHC173_LANDADO). Evidência: relatório-c31. Correção: BLOCKING-A (D8: aceitar-devocional-com-desambiguação / recusa-tipada+diagnóstico / aceitar+warning).

### B-09 · SHC-174 — teto-de-inteiros-exatos-no-texto=LONG_MAX-32bits: recusa-sem-motivo/coluna (diagnóstico-mentiroso+reach-gap; DEC-49-Q1/Q3)
`2147483647` OK / `2147483648`→INVALID_ARG SEM motivo/coluna; op_eval descarta-o-err_cat; UNKNOWN_NAME usado-incorretamente-para-overflow-numérico. Lib guarda bignum nativamente⇒REACH-GAP-real: coeficientes-escalados-do-SHC-146(p|a₀/q|aₙ-teorema-LANDADO-exige-escalados!)existem-hoje-e-o-texto-NÃO-os-exprime. Q1/Q3-da-DEC-49-meio-implementados+tabela-completa-Q0–Q7-linha-a-linha(relatório-c31-§3a). Pin-flip-ready (ui/tests/test_parser.c). Correção: BLOCKING-A (D9: estender-parser-bignum / diagnóstico-honesto-motivo+coluna / sequenciado).

### B-10 · SHC-187 — Symbols/Extended emitem texto CRU sem escape → reparseamento silencioso-divergente (DEC-56/D17)
Medido-com-o-consumidor-existente(ui): `symbol("a b")`→reparseia MUL(a,b) silencioso; `"a+b"`→Add; `"(x)"`→nome-perdido; `"complex-infinity"`→SUB. Os 3 casos-divergentes-do-c31-B3 (+infinity→SYM / indeterminate→SYM / 3+4i→Add/Mul-equivalent=F) TÊM análogos-na-camada-de-EMISSÃO-da-lib reproduzidos-com-harness-independente⇒boundary-ui NÃO-é-o-lar-isolado-da-classe. Evidência: relatório-c36. Correção: BLOCKING-A (D17: escaping-canônico / recusa-tipada-non-grammar-safe / documentar+warning).

### B-11 · SHC-171 — paridade-intra-camada quebrada em ±0 (expr_equal=false × structural_order=0)
Payload Numeric ±0.0: `expr_equal=false` MAS `structural_order=0`, quebrando-o-acoplamento-que-o-próprio-header-declara(equivalence.hpp:52-54 vs equivalence.cpp:123); dedup-via-order funde ±0 / dedup-via-== mantém ambos ⇒ inconsistência-observável-conforme-caminho-de-dedup. Pin-flip-ready (`kShc171ParidadeLandada`; tests/equivalence_100_test.cpp). Insingo-direto-SHC-100-canon-(c). Evidência: relatório-c30 §3-c (tabela-paridade-9-pares). Correção: BLOCKING-A (fatia-canon-100 ou slice-±0-sozinho).

### B-12 · SHC-168 — ponte-vetorial-gr-X03 herda single-pass NÃO-declarado onde o solver entrega formas encadeadas (k-stale sem canal)
Geradores-trig-Complete publicam `x→arccos(1)+2π·k` com parâmetro-livre; fundir {gen, k→1} e aplicar pela ponte deixa **k STALE sem qualquer canal** (medido-em-7-famílias+cadeia-sintética+ponte-guardada). Simetria-honesta: single-pass-alinha-se-à-semântica-paralela-de-Wolfram/sympy(fonte-citada-em-solve.hpp:10)—gap=ausência-de-declaração+colisão-com-a-irmã-fixpoint-da-casa. Gate-1 MEDIDO(c29): normalizar-para-fixpoint-acotado⇒ctest-31/31-VERDE-no-ablado-ZERO-pins-quebrados; resíduo-de-decisão: orçamento-de-nós(x→x+1 infla 32 níveis-sem-cap)/paridade-em-ciclos/lockstep-das-3-irmãs/texto-header-additivo. Pins-flip-ready (tests/solver_funnel_c29_test.cpp). Evidência: relatório-c29. Correção: BLOCKING-A (**mesa_decisoes D6** — atenção: numeração-distinta-da-fila-do-dono-2026-12-16, onde D6=move-exact_sqrt; esta-ponte-é-o-item-D6-da-mesa-SHC).

### B-13 · SHC-158 — colapso-do-canal-Guarded publica hipótese-FALSA-sem-sinal (S2-MASKING)
`Positive(x−1)` + `x→1` publica `positive(add(1,mul(-1,1)))`=Positive(0) hipótese-falsa SEM sinal; colapso-só-existe-p/Nonzero; infra-generalizável(canonical_polynomial)-já-existe-mas-guard-colapsa-não-generaliza; contraste-Nonzero-intocado; nota-simetria-guard-138v2. Pin-flip-ready (`kShc158ColapsoLandado`). Evidência: relatório-c28. Correção: BLOCKING-A (ausência/recusa-para-TODOS-os-predicados = decisão-do-dono; vinculada-ao-cluster/B-03).

### B-14 · SHC-110 — DirectIntegrate/Separable publicam solução-autoconsistente-refutada-em-caso-conhecido (severidade DELEGADA-ao-dono)
SEM validação-de-pureza-da-dependente (irmãs SpecialODE/ConstantCoefficients validam); auto-detect classifica y''=y e publica C₁+C₂x+x²·y/2 com residual_verified=1—contra-exemplo-sympy medido(e^{±x} não é solução); formalmente-AUTOCONSISTENTE sob a semântica-opaca-de-residual-da-casa⇒auditor NÃO classificou S1(regra: nem-inflaciona-nem-suaviza). Se-o-dono-classificar-como-wrong-value-publicado⇒S1-core-path-prioridade-máxima; se-aceitar-semântica-current-como-contrato⇒downgrade-para-gap-de-validação-faltsoso. Evidência: relatório-c17(base ba34044). Correção: BLOCKING-A (classificação-de-severidade+política-de-verificação-de-soluções-ODE).

### B-15 · parser.c:439 — string-literal-de-mENSAGEM "confirmed catalog" stale (output-runtime-mente; fora-do-escopo-comment-only-de-175b)
Achado-da-varredura-[SHC-175b]: NÃO-é-comentário(sim-string-de-mensagem-de-runtime); mudá-lo-seria-mudança-de-comportamento⇒veio-para-a-mesa(correto-house-rule-comment-only-respeitado-em-1faec8f). Estado-do-catálogo-atual-medido-pelo-175b: fn_kind_of aceita 24 nomes(no-total; 16 catálogo + ==/!=/</>/and/or/not/O-BigO); porta-texto produz só NUM/SYM/FN/NEG/ADD/MUL/DIV/POW/EQ/LIST⇒Lambda/Apply/Hold/Derivative/RootOf/Extended/Piecewise/Inactive/Complex/Numeric INALCANÇÁVEIS-por-texto. Correção: BLOCKING-A-menor (atualizar-string-para-verdade-medida requires-varredura-de-testes-de-mensagem).

### B-16 · ABSTRATAS-S2b — rebuild_node perde fn_identity em filhos reescritos (dívida-viva-registrada-da-frente)
Gate ∫simétrico ímpar→0 landed (`adfea56` [ABSTRACT-S2B]); pendência-viva-registrada: rebuild_node perde fn_identity em filhos reescritos. Detalhes/no-antigo-registro(TODO_old §COR). Classificação: debt-registrado(sem-repro-completa-nesta-época)⇒investigar-quando-frente-abstrata-tocar-na-zona.

## 2. RESIDUAIS-de-Performance DECLARADOS (não-regressões; custo honesto registrado)

- **SER-HANG residuals** (lote arcsin/arccos taylor landed `b5bbdfc`; QA-approved-redelivery): (i) produtos-de-bases-DISTINTAS-não-monomiais permanecem superexponenciais (`((1−x²)²)^k` rc=124 tanto PRE quanto POST; candidato-novo-de-otimização-se-consumidor-pedir); (ii) `tan(x²)` o12 ≈ 97 s mesmo-com-a-coleção (famílias-trig-compostas-de-alta-order-seguem-pesadas); (iii) guardas-conservadoras NEGAM colapso quando a base não-é-racional-estritamente-positiva-no-ponto(irracional/zero/negativo/centros-fora-do-domínio)→desempenho-volta-ao-regime-pré-lote(recusa-honesta-correta;custo-de-speed-declarado). Regra-canônica-derivada: colapsar-quando-b(ponto)-estritamente-positivoOU-expoente-inteiro; ramo-indeterminável⇒AUSÊNCIA;jamais-valor-falso. FOLLOW-UP-S5-documental-open: comentário-da-guarda diz "sinal-constante-perto-do-ponto"-enquanto-o-código-testa-sinal-no-PONTO(alinhar-comentário-ou-provar-entorno; não-bloqueante; nenhum-caso-falso-publicado).
- **working_digits=16 > clamp-próprio(≤15)** ⇒ toda-chamada-default-emite-warning(OBS-a-c33; correção-requires-decidir-qual-lado-é-a-intenção-original⇒BLOCKING-A-menor D14f).
- **Build-time LTO +95% em x86**(neutro-em-xtensa; MinGW-LTO-quebrado-irrelevante-portão-é-COFF-sem-LTO; SZ-P1-registrado).

## 3. CORRIGIDOS-registrado-hoje (2026-12-16; permanentes-pós-gate+QA — detalhes/histórico-antigo-em-TODO_old-§1.1)

| Bug | Fix | Commit(s) | Veredito/permanência |
|---|---|---|---|
| bisseção publicava raiz-EXATA-FALSA quando f(mid)=0-exato(witness-local-era-o-VALOR-da-função-0; gate-de-resíduo-do-lote-original CERTIFICAVA-o-defeito-cap≥resíduo) | witness publica a POSIÇÃO(mid) | `626c8ea` (F1) | qa-s1ffre APPROVED(SAB-A/B negctl pins falham 4; verify_ff 16/16 SOUND POST/13/13 UNSOUND PRE) |
| pole-flip: witness RIGOROUS-sem-raiz-existente(f=1/(x−1/3)→witness-≈1/3-f(w)=6.8e15) | substituição-da-testemunha-na-equação-ORIGINAL-pré-rótulo⇒ Bound Unknown+GoalNotReached+InvalidArgument | `9b4d7cd` | PAR permanente(qa-s1fix+s1ffre) |
| quadratura sub-flowing publicava Converged±1e-15-com-massa-fora-da-cota(gaussiano √(π/10000)→0±unit) | guard-de-massa zero_span/saw_nonzero na face-expressional⇒ausência-tipada; fast-path-preserva-∫literalmente-zero | `9b4d7cd` | PAR permanente(classe-residual=O1/B-02 acima) |
| truncamento-SILENCIOSO de replace_all/levels(nós=1023-sem-sinal-enquanto rewrite() reportava ResourceLimit) + classe-domain_error-incoerente + alegação-documental-falsa | recusa-NOMEADA no ponto-de-parada + classe-canônica reject_overflow(4 sítios) + comentário/pin-corrigidos | `9928470`+`5667dad` | PAR permanente(qa-s152 RETURNED→ff APPROVED) |
| replace_part trocava TODAS-as-posições-de-NodePtr-compartilhado(violação-substituição-ÚNICA patterns.hpp:150) | endereçamento-por-posição-no-percorrido + paridade Position(n)≡FromEnd(size+1−n)≍legada(n−1) + bônus-POD-OOB→recusa-nomeada(154-intacto-para-arbitragem) | `1998ba0`+`70489dc`+sync`4ff1b23` | permanente(qa-s150 APPROVED 50/50) |
| teorema-das-raízes-rationais-INCOMPLETO(p|a₀ só; q|aₙ faltando→Irreducible-'PROVADO'-falso p/ 2x³−x²+2x−1=(2x−1)(x²+1)) + depois custo-combinatório-de-AUSÊNCIAS(~250× default-solve) | ±p/q completo via scaled_leading_local + dedup-por-fração-reduzida(set<Rational>;~11× release-paridade) | `8071ab3`+`ce168ed` | PAR permanente(qa-s146+s146ff APPROVED) |
| 17º-arg/17º-item→return -1-sem-fail()→SYM_ERR_SYNTAX mentindo-sobre-causa(SYM_ERR_SIZE existe-não-dispara) | fail(SYM_ERR_SIZE,"too many arguments/items (limit exceeded)") nos 2 laços(varredura-TU confirmou únicos 2 sítios-da-classe) | `fe3d516` | permanente(gate-duplo-projeto verde) |
| format_fixed caminho-'exato' colapsava magnitude≥floor(U64_MAX/10^d)-a-ZERO-silenciosamente(E2E: evaluate_numeric(exp(35))→~0.000000 vs 1.586e15; comentário 'cobre até 1e18' FALSO; generaliza to_string(d)) | guarda-de-escala na origem + comentário-corrigido + generalização-parâmetro | `47ae900` | **AGUARDANDO-package/gate/QA-re-view**(não-contar-como-permanente-ainda) |
| rat_gcd explosão-de-coeficientes(produtos-de-polinômios-inteiros) | primitiva-inteira-pós-divrem(anti-coefficient-explosion) | `5df84b7` | permanente(qa-perf APPROVED drift-zero sha256-idêntico×4-arquivos) |

## 4. COLISÕES/ADDENDA-informationais-registradas

- **SHC-130 addenda (c36)**: colisões string MEDIDAS `symbol("+infinity")≡PosInfinity` e `symbol("indeterminate")≡Indeterminate` em nós bem-formados(+2 derivadas-por-leitura-rotuladas). Classe-relacionada-B-10(escape/D17).
- **SAB-B note (qa-s1ffre)**: sob-sabotagem-artificial-B(publica-hi) uma suíte-c34 trava DEPOIS-da-detecção—binário-artificial-nada-a-ver-com-fonte(registrado-honestamente-no-veredito).
- **O5 REFUTADO (prep-lote-3)**: claim-'cota-missada-14×'-NÃO-reproduce-no-HEAD(gap-medido-5.35e-16≤cota-1e-15-razão-0.535-cota-COBRE-a-verdade;'14×'-era-comparação-inválida-contra-massa-TOTAL ignorando cauda [−∞,0.45]≈1.36e-13 excluída-por-domínio; variante-[0,10]-hoje-devolve-AUSÊNCIA-honesta-vacuidade-mortas-pelo-guard-176-landado). Registrado-como-precedente-de-autocrítica-por-medição-independenteda-executor; pin-duro-verde-hoja-em-tests/calculus_integral_series_test.cpp.

*Fim-do-registro-de-bugs. Novos-defeitos-medianidos-entrão-aqui-com-ID-B-nnsequencial(cross-ref-cartão-SHC/relatório-de-auditoria); correções-permanentes-migram-para-§3.*