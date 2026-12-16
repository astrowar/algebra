# FRAG — [cases-c35] deltas da camada séries/convergência → pins-de-regressão permanentes

Commit-lote: ver PACKAGE do dispatcher · Fonte READ-ONLY: `tmp/briefs/reports/shc_cycle_035_cases.tsv`
(57 casos ×6-colunas) + `shc_cycle_035_series_convergence_map.md`. Padrão da série absorvido (`f13e8eb`
[cases-c34], `2d767b0` [cases-c33]). TU novo aditivo `tests/series_limits_c35_test.cpp` (família
`calculus`, runner existente via SYM_MATH_REGISTER) + hunk +1-no-`CMakeLists.txt`. ZERO-produção-tocado.

## 1 O que foi escrito (tests + frag; ZERO-produção)
**18 verificações / 6 grupos**, VERDE nos dois perfis — a camada-c35 é SONORA (33 PASS/0 VIOLATION), logo
os pins são majoritariamente current-behavior-HONESTOS (não-gap):
- Taylor-deltas: SER-POLY-o4 fast-path estrutural-exato; SER-LAU-1-OV-SIN o5 (csc x⁻¹+x/6+7x³/360);
  ordem-negativa reject nomeado; integ-series-polo-simples ausência-null; COMPOSE u=x+x² residual-o4;
  exp(−x²)@o8 BRUTO como delta-complementar-do-integral-já-pinado.
- series_sum-deltas: r=63/64→64; start=−64→**2^65 bignum-exato na-borda-do-cap-local**; kpoly-start2→3/2;
  Σ0^(−k) RefusedOutOfFamily+InvalidArgument (0⁰-construção-fora).
- ASSIMETRIA-fiel-medida (item-2-do-dispatch): LADO-A series_sum CONSOME hipóteses (band-viaja-em-conditions
  → publica a/(1−a) conds=2 vs mesma-série-sem-band ausente); LADO-B limit() DESCARTA-na-porta
  (`src/calculus/limit.cpp:117` parâmetro-Assumptions-sem-nome; sen(a·x)/x→a IDÊNTICO com-e-sem-band).
  GAP-informacional §5/§7 para o gate-central cluster-definedade#1 (DEC-55-VIVA HEAD b42555b-reforça).
- Limites: CPL-09 (2/3, 4), CPL-10 (0, 1, two-sided-DoesNotExist guard-fails), GLD-01 (x²−4)/(x−2)→4,
  DEF-INF e^(−x)@−∞→+∞ + arctan@−∞→−π/2-form (DEC-34R1), OSC sin(1/x)-Bounded-not-resolved, DEC10
  FromBelow √x@0→0 (convenção-temporária-NÃO-defeito; header limit.hpp:70+), recusas-divergentes
  sen-x/x³±∞-nunca-publicado + sen-x/x@2-irracional-unknown.

## 2 Evidência de medição (§7 ativa — décima-primeira-vez-no-dia)
TODOS os casos RE-MEDIDOS pré-conversão contra lib PRISTINA (`git archive HEAD | tar -x -C
tmp/exec-cases-c35`; probes `repro_c35.cpp`/`repro35b.cpp`). Desvios-caught-corrigidos-para-o-MEDIDO:
(i) SER-EXPNEGSQ-integ+F(1/2)=4133/8960 JÁ-pinados (dedup §4 linha-1) → só-o-bruto-adicionado;
(ii) objetivo-infinito em limit() exige target EXPLÍCITO negative_infinity() (Expression()==0!) — primeira
medida-defeituosa caught-e-re-feita antes-do-pin; (iii) forma a·sin(a·x)/x mediu unknown = shape-dependência
JÁ-documentada (LIM-GLD-GAPS item-(a) TODO.md:299) — fora-do-meu-lote, caso-plain L16 já-pinado na base.
Non-vacuity: transições-measured-RED→green durante-o-lote (DEF-INF unknown→exists-corrigido-target; band-
vs-sem-band discriminador embutido; recusas-null-vs-valor-distinguidas).

## 3 Marcadores-PENDENTE / flip-table
**ZERO marcadores** (headline-honorado): nenhum cartão-da-zona-aguarda-arbitragem no c35; reserva SHC-181+
intocada. Tudo-pinado-é current-behavior-medido ⇒ flip-só-via-missão-posterior (§7). A assimetria-do-item-2
é gap-FUTURO-etiquetado-DEC-55 (natureza-diferente-dos-preps-mesa: sem flag-existente-para-flip).

## 4 DEDUP reportado (regra-da-série — a camada-c35 é densamente já-coberta)
Varredura-repo-wide + leitura-file:line-antes-da-escrita. LINHAS-do-TSV-JÁ-COBERTAS-na-base (NÃO-replicas):
| TSV-row | Cobertura-existente file:line |
|---|---|
| SER-SIN/COS/EXP/LOG1P/ARCSIN/SQRT1P/LAU-INVX coeficientes | calculus_coverage_series_limits :99/:123/:164/:322 + calculus_integral_series :470 (cos o6, prep-lote-3 b42555b) + gaps_documentados :141 (√(1+x)) |
| SER-EXPNEGSQ integ + F(1/2)=4133/8960 | calculus_coverage_series_limits :443-461 (sercrossi, idêntico-a-TSV) |
| SS-GEO r=1/2/start=1/r-neg-half | sersum_fatia_geometrica :952 + wrappers :975 |
| SS-GEO r=1/−1/3-2 bordas divergentes | sersum_divergentes :994 |
| SS-HARMONIC / SS-INV-SQUARE OutOfFamily | sersum_fora_da_familia :1019 |
| SS-GEO-LOWER-65-OVF cap±64 | sersum_fora_da_familia :1046 (EXPECT_REJECT teto-local) |
| SS-SCALE-c2/cneg2 4/3 + cfrac NonStructural + cap2049 | sersum_dec36_a2_* :1222/:1290/:1383 |
| SS-SYMBOL-RATIO-NOBAND ausência-policy | sersum_hypotheses :1047 + a3_simbolicas_band :1499 (k·x^k gêmeo-estrutural) |
| SS-ZERO-COEFF / SPLIT-OK/DIVERGENT/SYMBOLIC / MULTIADD-trinário-class | sersum_coeficiente_nulo :1086 + dec36_split_* :1109/:1142/:1160 |
| SS-POLY-kpoly-base/classe-q^s | sersum_dec36_a3_kpoly :1418 |
| LIM-CPL08 symbolic-a (fast-path-only) + squeeze L16/EX314-b/d | deriv_limit_pegadinhas :331-461 (L16/L16-c/EX314-a/b/d) |
| squeeze_* PROVADOS LEGIT-FAST-PATH (ablação-B2) | evidência-NUM-LIM-SQUEEZE docs/TODO.md:298 (contexto-lido; zero-remoção-proposta regra-6; os 5 pins-simbólicos-dependentes L16/EX314-d-param/a0/CPL08-O/D2iii LOCALIZADOS-neste-arquivo — NÃO-duplicados) |
Colisão-live-de-nomes ("c35"/"series_limits") varrida-pré-escrita: única (dec35 inexistente).
Coordenação-anti-colisão: prep-lote-3-do-colega landou limpo (b42555b); integ_detail-WIP-pausado isolado-
nunca-stagiado; CMakeLists-checkado-limpo-pré-staging; TU-NOVO-distinto-da-zona-numeric.

## 5 Omissões-com-motivo (nem-todo-caso-vira-pin)
- **SER-142-STALE** (log(x²−1)−log(x−1) shape): o próprio TSV declara "card AGUARDA-arbitragem; não-recriado
  / staleness-check-vivo-em-HEAD". Pin-shape-agora-COLIDIRIA-com-a-mesa-corrente-do-card-142 (mesma-raiz-
  estrutural-do-stop-early-da-série para 179/180/O1/178-i/ii). NENHUMA-outro-ID-da-lista-de-colisão-apareceu
  no TSV (verificado-row-a-row: 179/180/O1/178/O5 ausentes) — reportado-aqui-em-lugar-de-stop-por-ser-a-única.
- **SS-SYMBOL-RATIO-BAND numérico-a=1/3→1/2**: cross-check-numérico-duplicaria-verificação-estrutural-existente;
  pinado-o-canal-symbolic+conds (que-é-o-comportamento-distintivo-da-assimetria).
- Limite-multivariado-not-supported (LIM-GLD-GAPS-a/b/c, TODO.md:299): card-existente-ADIADO-COM-GATILHO —
  fora-do-lote-c35 (não-era-linha-do-TSV-convertível).

## 6 Portões medidos
build-dir-PRÓPRIIO-declarado `tmp/exec-cases-c35/build-tests` (+`head/build`,`head/build-exc`) · suíte
**18/18 nos DOIS perfis** · **ctest-COMPLETO-pristina-new-HEAD 31/31 verde** (lição-canônica `-C` explícito) ·
live-run: minha suíte-verde-inclusive-com-WIP-alheio-presente (math_calculus-live-red-if-any = integ_detail
WIP-atribuído-by-diff-scope-meus-arquivos-não-tocam-src/) · `function_length.py --check` RC=0 · module_budget
N/A tests-only · staging-explícito só-{CMakeLists(+1), tests/series_limits_c35_test.cpp,
docs/regressoes_cases_c35.md}.

## 7 Gaps-registrados-como-GAP (missão-posterior-transforma-em-feature-quando-arbitrada)
1. **ASSIMETRIA series_sum×limit()** (MEDIDA-fielmente herein): hypotheses-consomidas-por-um-lado-×-descartadas-
   pelo-outro-na-porta; quando-o-dono-arbitrar-o-gate-central-cluster-definedade#1 (DEC-55), o-limit()-passará-a-
   consumir-hipóteses-e-o-check-de-identidade-com-e-sem-band-AQUI-QUEBRA-devolvendo-o-gatilho (drift-visível-by-design).
2. SER-142-STALE: aguarda-arbitragem-do-card-142 (staleness-check-vivo); cobertura-póstera-no-resolution.
3. Fast-path-squeeze: reach-simbólica-de-limits mora-exclusivamente-nos-5-pins-simbólicos (ablação-B2-medida);
   qualquer-expansão-de-rota-geral-GLD-01-deve-revalidar-L16/EX314-d/a0/CPL08-O/D2iii (referência-cross-suite).
4. Shape-dependência a·sin(a·x)/x (LIM-GLD-GAPS-a): flatten-pré-canonicalização-adiado-COM-gatilho.