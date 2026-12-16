# FRAG — [cases-c33] conversão da camada-numérica do ciclo-33 → pins-de-regressão permanentes

Commit-lote: ver pacote do dispatcher · Fonte READ-ONLY: `tmp/briefs/reports/shc_cycle_033_cases.tsv`
(~44 linhas medidas módulo-numérico) + `shc_cycle_033_numeric_layer_map.md`. Padrão absorvido de
`f1d5eec` ([cases-c27..c31]). TU novo aditivo: `tests/numeric_layer_c33_test.cpp` (família ctest
`solver`, runner existente via `SYM_MATH_REGISTER("numeric_layer_c33","solver",…)`) + hunk-aditivo-no-`CMakeLists.txt`
(+1 linha junto a `numeric_solver_test.cpp`). ZERO-produção-tocado.

## 1 O que foi escrito (tests + frag; ZERO-produção)
- **31 verificações / 11 grupos** em `tests/numeric_layer_c33_test.cpp`; suíte VERDE nos dois perfis.
- Refusas-honestas pinadas-como-comportamento-atual (canal tipado): tetos-de-integral
  (evaluation-limit/resource-limit + avisos nomeados ×2), domínio/intervalo (zero-width, invertida,
  breakpoints-declared-gap), assimetria-de-diagnóstico OBS-d (nintegrate-not-supported vs
  definite_integral-invalid-argument TIPADO; est=π recusa-nomeada via EXPECT_REJECT-adaptado-aos-2-perfis),
  ausências-de-somas/varreduras (cliff-exact_power-64 OBS-c, transcendental-fora-de-eval_exact,
  box-bit_length>40 resource-limit, tan não-amostrável-em-Q como controle-sonoro-da-família-c33).
- Verified-contidos: ∫₀³¹ sin ≈ 1−cos(31) (Estimated nunca-prova), ∫₀¹ x² = 1/3 (paridade-simbólica),
  black-box-x² mesmo-kernel, ∫₀¹ 1e12·x = 5e11 (OBS-b registrado-sem-fingir-cobertura),
  Σ1/k² k≤100 HUGE-RATIONAL BYTE-A-BYTE-vs-Fraction-do-host (literal 98-dígitos pinado-duro),
  Π(k−1)=0-exato Rigorous, n_value(1/3+1/6,16)=1/2 trajetória-exata-total, trusted_value(default)=nullopt
  DEC-07=B, tols-de-aproximately_equal (default+1e-15 verdadeiros; 1e-17 falso), compare_values Q×approx
  NotComparable (C2), roundtrip-payload 2.5, raízes completas ±2i e {−1,0,1} Σmult==grau,
  degradação-honesta Newton-em-x² (bound Unknown + leitura-nula) + warning-goal-above-visível-em-wd=20.

## 2 Evidência de medição (§7 ativa cumprida)
- TODAS as linhas RE-MEDIDAS pré-conversão contra lib PRISTINA (`git archive HEAD | tar -x -C
  tmp/exec-cases-c33`; probes `repro_c33.cpp`/`repro2.cpp`/`repro3.cpp` + driver-com-exceções p/ caminho-de-trap).
  Valor-exato V-e conferido INDEPENDENTEMENTE via Fraction-python (numerator/denominator 98 dígitos iguais).
- Re-verificação PÓS-LAND-do-S1-fix-do-colega (`9b4d7cd`, HEAD `d000548`): nova extração-pristina
  (`tmp/exec-cases-c33/head2`) roda **ctest COMPLETO 31/31 verde** + math_solver verde nos DOIS perfis —
  pins-alvo-intactos-pelo-fix (escopo-disjunto confirmado por construção).
- Lição-capturada-durante-o-lote: mini-binário-de-diagnóstico sem `-DSYMMATH_NO_EXCEPTIONS` exercita o
  branch-de-exceções do `EXPECT_REJECT` contra lib NE ⇒ RC=127 FALSO-POSITIVO de colisão; corrigido-o-comando,
  NÃO-o-teste (harness escolhe-branch-pela-macro; precedentemente-documentado-no-header-do-harness).

## 3 Marcadores-PENDENTE / flip-table
**NENHUM marcador** neste lote: nenhum caso-selecionado aguarda arbitragem-real (os três casos-de-arbitragem
do TSV — classificação-overflow do 178 e vizinhos — caem fora pelo ESCOPO-FECHADO §5). Nada-para-flipar;
tudo-pinado-é comportamento-atual-medido. Flip futuro só-via-missão-posterior (feature) do §7 deste frag.

## 4 DEDUP reportado (não-repitição — regra-do-lote)
Base COMMITADA de `tests/numeric_solver_test.cpp` varrida ANTES-da-escrita (working-tree tinha WIP-alheio-do-fix-corrente):
| Caso-já-pinado | Local | Decisão |
|---|---|---|
| ln2-alternante + wynn/ratio | :193/:217 | pulado |
| geométrica-de-ratio k=1..inf | :244 | pulado |
| dígitos-zero NUM-05 | :71 | pulado (TSV marca "[NUM-05 pin]") |
| testemunha-sqrt2-bracketed Rigorous | :82-90 | pulado (=caso-VERIFIED-do-TSV já-coberto) |
| bounded_roots_outcome(x²+1) roots=0 | :738 | pulado (TSV:748ff confirmou) |
| Newton cos-x recusa | :160 | pulado (variante-c33-cos−x/2 considerada near-duplicate; OMITIDA) |
| polo-de-borda-Diverged + singularidade-interior-aviso-como-DADO | :340-350 | pulado |
| BUG-18 janela-larga | :371 | pulado |
| produto-fatorial k≤5 | :308 | delta-zero-pinado aqui só pelo FATOR-ZERO explícito |
| parcela-opaca-NaN-na-soma | :320 | complementado só-pelo-infito-transcendental R8 |
Colisão-live-de-nomes repo-wide ("c33"/"numeric_layer") varrida-pré-escrita: única (dec33=DEC-33-distinto).
Coordenação-anti-colisão: `tests/numeric_solver_test.cpp` estava-em-WIP-do-colega → meu arquivo NOVO-distinto,
prioridade-dele-respeitada; seu fix-toquinho-de-CMakeLists-checkado-limpo-pré-staging.

## 5 Omissões-com-motivo (nem-todo-caso-vira-pin)
- **SHC-176 ×2 (publicação-errada-sem-sinal gaussiana)** e **SHC-177 ×2 (polo-internal-publicado-converged)**
  e **SHC-178 ×2 (veredato-errado-por-overflow; payload-zeroed-status-ok)**: EXCLUÍDOS por ordem-do-dispatch —
  S1-fix EM-ANDAMENTO (`9b4d7cd` landou durante-o-lote); pinar-defeituoso-como-'atual' colidiria-com-o-fix;
  cobertura-fica-no-PACKAGE-do-fix-com-RED/green-próprios (agora-landado: `d000548`).
- Capacidade SHC-172 (18.9 s/chamada — ctest-unsafe): já-omitido-com-mesma-raiz-no-frag-de-f1d5eec; não-duplicado-aqui.
- Classificação-overflow-do-178: "não-pin" por-design-do-dispatch.
- `n_value(sqrt(2),20)`-ausência: duplicata-de-:70 (pulado-pelo-dedup).

## 6 Portões medidos
build-dir-PRÓPRIIO-declarado `tmp/exec-cases-c33/build-tests` (+`head2/build`,`head2/build-exc`) ·
suíte 31/31 nos DOIS perfis (NE-clean + exceções) · ctest-COMPLETO-pristina-new-HEAD 31/31 ·
live-run: único-red = math_calculus WIP-alheio AGORA-RESOLVIDO-pelo-land-do-colega (atribuição-feita-com-build-base2-análogo) ·
`function_length.py --check` RC=0 (nenhuma-violação-fora-da-baseline; corpos ≤30) · module_budget N/A (tests-only) ·
staging-explícito só-{CMakeLists(+1), tests/numeric_layer_c33_test.cpp, docs/regressoes_cases_c33.md}; WIP-alheio-nunca-stagiado.

## 7 Gaps-registrados-como-GAP (missão-posterior-transforma-em-feature-quando-arbitrada)
Estas recusas são pinadas-COMO-ATUAL (drift-visíveis): quando arbitradas-viram-feature-e-o-status-tipa muda,
o-pin-QUEBRA-E-ASSIM-DEVOLVE-ao-OWNER-o-gatilho-de-flip (padrão-casa):
1. Integrais-de-teto-expicional (∫eˣ grandes): hoje evaluation-limit; candidato-a-certificação-por-escalamento.
2. Raízes-profundas 1/√x: hoje-resource-limit; header-já-declara-fora-da-certificação.
3. breakpoints=[·]: campo-existe-mas-recusado (declared-gap-do-header); consumidor-espera-consumação.
4. Assimetricidade-OBS-d: mesma-entrada-invertida ganha diagnósticos-distintos-pelas-duas-portas
   (not-supported × invalid-argument) — unificação-de-diagnostics é decisão-de-owner.
5. Cliff-exact_power-64 em somas semi-infinitas (k≥70) e termos-transcendentais: aceleração-cobre-Q-apenas.
6. OBS-b (registrado-sem-cobertura-falsa): modelo-de-erro-estático-de-integral-não-escala-com-magnitude
   (5e11±1e-15 publicadocom-confiança-idêntica-a-5e0±1e-15) — refinamento-de-erro-relativo é-missão-póstera.
7. Warning-goal-above-working-precision dispara até-EM-chamada-default-em-quadratura (medido-deterministicamente:
   presentes-em-todos-os-resultados-V-a..V-d) — ruído-vs-sinal é decisão-de-owner (pin-só-na-chamada-wd=20-foi-o-que-entrou).