# Resumo executivo — Auditoria de atalhos frente ALG+TRIG+ENGINE (worker shc-alg)

**Auditado:** `C:/dev/algebra-shc-alg` detached @ **467de06** · build `.szwork/build-def` Debug
(MinGW Makefiles) · ctest **37/37 verde** antes E depois do lote · tree final limpa (só `.szwork/`
untracked; ablações restauradas byte-a-byte, patches guardados). Report-only integral.

## Tabelão card → veredito → severidade

| Card | Atalho (file:line) | Hipótese | Veredito | Severidade |
|---|---|---|---|---|
| SHC-ALG-01 | collect `polynomial.cpp` collected_term/collect_powers/pv_split | forma-casada? | **REFUTADO — regra genérica** (coef K simbólicos, fusão, átomos opacos); Laurent/O = ausências nomeadas honestas | OK (+S5 mapa) |
| SHC-ALG-02 | apart `rational.cpp` proper_part ~l.305-318 | casado? pow vs div? | fallback-Q **genérico** (provado por ablação); pow/div irrelevantes (same-output); mas **Q(x) descartado em frações impróprias sob SUCESSO** — golden :1092-1107 + contrato l.62 cristulam o errado ("risco de propagação", componente separado) | **S1** (frente congelada §10) + docs/golden S2-class |
| SHC-ALG-03 | trig_reduce recombine_sums `trigonometric.cpp` ~l.175 | par-canônico casado? | **REFUTADO — normalização polinomial geral sobre átomos** (4 sinais, hiperbólicos, coef ≠±1, 3 termos, ângulo composto); escalar×forma não recombinada | OK (+S3/S5 lacunas) |
| SHC-ALG-04 | collapse_hit tabela sinais `trig_identities.cpp:783-807` | estado pós-EQU-001 ok? tabela mascara técnica geral? | pins EQU-001/EQU-HYP **fixed-verified false honestos**; tabela correta nas 8 combinações; provas de ELIMINAÇÃO sobrevivem sem ela (abl.1) — mas a tabela é o ÚNICO fornecedor da síntese angle-duplo; `2sen²x≡1−cos2x` FALSE mesmo com ela; trig_to_exp não consumido pela decisão | OK + **S3** (síntese n·θ) + S5 (3 motores paralelos) |
| SHC-ALG-05 | candidate_impl guard `trig_identities.cpp:881` + simplify single-shot | (achado da varredura vizinha) | colapso piragráfico MORTO em somas ≥3 termos construídas por operador (guard compara contagem pós-flatten vs args não-flat); equivalent ainda prova via rewrite — simplify ecoa entrada | S3 |
| SHC-ALG-06 | engine step_node ordem / kReciprocalCancel `rules.cpp:121-142` | ordem-de-if decide resultado? | ORDEM **refutada** (gemeos permutados confluentes 9/9 forward==reverse); fragilidade real = shape-dependência (mul aninhado nunca cancela; pré-condição undocumented; sin(pi) inerte — π-table em outra unidade) | S4 (+S5 drift) |
| SHC-ALG-07 | rules "identidades seguras" × equivalent() D01/D04/F6 | (semeadas v-b/v) | transform publica 0·(1/x)→0, x·x⁻¹→1, 0⁰→1 que equivalent() RECUSA; 0⁰ inconsistente internamente; kPowZero = debt sincronizado DEC-09(A) | S2-candidato (triagem humana) |

## Contagem de variantes medidas
collect 20 · apart 16 (+ablação B2: 5 casos diferenciais) · trig_reduce/equiv/simplify 32 ·
engine rules 21 (9 singles + 9 twins confluence + 3 cross) · collapse/exp-path 23 (+ablação ABL1:
7 diferenciais) · depurações dirigidas (dbg_hyper/dbg3/dbg4/dbg5) ~15 asserções ·
**≈127 variantes/asserções**, verifier mpmath dps=60 self-testado (N1/N2 refutados; claims
12/13 PASS — C8 FAIL é evidência proposital do ALG-001).

## Ablações (B2) — patches salvos, arquivos restaurados
- `ablation_1_collapse.patch`: tabela de sinais off → NENHUM flip false→true; só perdas de síntese
  (ausências honestas) ⇒ remoção segura apenas se a técnica geral de folding existir.
- `ablation_2_apart_qfactor.patch`: fallback fatoração-Q off → AP-07/08/09/15 viram
  `pole_shape_unsupported` honesto ⇒ o fallback é generidade real, não máscara.

## TOP-3 técnicas gerais ausentes (impacto / redução-de-código / risco)
1. **Provedor de identidades via forma-normal exponencial** — Euler/hyperbólicas já existem
   (`trig_to_exp`, exp_power/exp_product) mas `equivalent()` NÃO o consome (CO-23); hoje a mesma
   teoria vive em 3 motores paralelos (pythagorean_rule, tabela de sinais, π-table). Unificar
   eliminaria tabelas e árvores duplicadas. Impacto ALTO · redução MÉDIA · risco MÉDIO-ALTO
   (ramos/domínio exigem arbitragem DEC).
2. **Síntese/folding de argumento n·θ (cos2t etc.)** — hoje só half-angle expansion + tabela
   unit-only; ABL-1 prova a perda; identidade textbook `2sen²x ≡ 1−cos2x` não provada nem
   simplificada. Impacto MÉDIO-ALTO (cobertura didática) · redução BAIXA (regra dirigida com gate
   de custo) · risco BAIXO-MÉDIO.
3. **Pré-canonicalização + composição iterativa de candidatas** — engine exige Mul flat
   (RW-T4/5/9 inertes) e simplify gera candidatas só da expressão original (chains perdidas;
   ALG-05/nested-Add + termos-zero). Uma passada de flatten na fronteira + fixpoint de candidatos
   remove classes inteiras de miss. Impacto MÉDIO · redução BAIXA · risco MUITO BAIXO.

## Artefatos
Probes/drivers: `p_{collect,apart,trigreduce,rules,collapse}.cpp/.exe/.jsonl` · ablações:
`*_ABL*.jsonl` + 2 patches · verificador: `verify_shc.py` (self-test) · dbg: `dbg{,3,4,5}_hyper*`
· cards: `cards/SHC-ALG-0[1-7].md` · fragmento regressões: `failures_alg.jsonl` (schema
docs/audit/failures.jsonl) · logs: configure/build/ctest(+final)/abl*_build.