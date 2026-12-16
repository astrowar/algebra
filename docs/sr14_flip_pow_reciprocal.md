# FRAG — [SR-14/INT-11] roteamento-genérico Pow(base,−k) em split_reciprocal · flip-autorizado-do-dono

Commit-lote: ver PACKAGE do dispatcher · Registro-vinculante: `docs/decisoes_dono_2026-12-16.md` §Bônus-SR-14
(:75) + cartão INT-11 (`docs/TODO.md`:233 🔓LIBERADO-condicionalmente) · Card-contexto G&R 2.173-family.

## Justificativa-MATEMÁTICA (condição-expressa-do-dono; NÃO é métrica-alvo)
Pow(b,−k) = 1/b^k para b≠0 — identidade-de-expoentes-em-Q ⇒ numa fatoração Mul, um fator Pow(b,−k) com
k INTEIRO ≥2 é estrutura-recíproca legítima cujo denominador é b^k. Sem b≠0 a identidade falha (0^(-k)
indefinido) ⇒ HIPÓTESE base≠0 EXPLÍCITA-obrigatória pelo canal-existing-Assumptions(nonzero) DEC-S2-style
(precedente-de-casa: gate-int-PAR(c) `nonzero(a)`/row_atan_symbolic — NENHUM-canal-novo-inventado).
Somado: toda publicação-Closed já-passa-pelo-oráculo-de-derivação-da-casa (`confirms_antiderivative`,
integrate.cpp:5-8) e os valores-pinados-foram-conferidos-vs-sympy-INDEPENDENTE neste lote.

## Implementação (só-aditivo-na-fronteira; zero-assinatura-pública-tocada)
- `src/calculus/integrate.cpp`: helper novo `generic_reciprocal_denominator` (identidade+cabeçalho-de-
  justificativa no-código) + `split_reciprocal(e, const Assumptions* hypotheses=nullptr)`; plumbing-de-
  hipóteses em `row_log_ratio`/`row_rational` (chamadores internos; assinatura-pública-intacta).
  Representação-escolhida-do-denominador: produto-repetido-de-b (forma-canonical-inv) p/ k≤32; pow-form
  acima-do-teto-defensivo/com-expoente-bilionário (fits_long_long-guard). Corpo ≤30 linhas (portão).
- **k=1 byte-idêntico** (contrato-legado D01/D04/2.173 intocado); fracionários-negative-FORA-do-escopo
  (generalização-posterior-meànsao; §gaps). Dois-polos: contagem-unificada-recusa-preservada.

## RULAGEM-DIRECTIVE-2 — PRIMEIRO-USO-NO-REPO (registrado-aqui-conforme-ordenado)
Cada pin-do-TU-novo `tests/sr14_pow_reciprocal_flip_test.cpp` rotulado **[CONTRACT]** (promessa-ao-usuário:
paridade-de-formas-2.173-class-em-forma-POW+gate-da-hipótese+log-form-afim) ou **[CHARACTERIZATION]**
(retrato-do-state-atual-medido-pré/pós-flip: legados-k=1/vizinhos-anti-SOLV-003-base-negativa-radical-
fracionária+ausências-honestas-permanentes — derrubáveis-por-correção-de-sonoridade-com-justificativa).
Convenção-nova-registrada-no-header-do-arquivo-para-sucessores.

## Evidência (§7 ativa; transições-measured RED→green + drift-zero-isolado)
Probes probe..probe6-vs-lib-PRISTINA e patch-ISOLADO (`git archive | tar -x -C tmp/exec-sr14/{...}`;
build-base-vs-pm-build; comparação-controlada-após-attrituição-de-um-falso-delta-de-conds-ao-WIP-alheio
-de-integ_detail-na-live-tree — lição-da-casa-atualizada: comparar SEMPRE patch-isolado-vs-pristine):
- **GANHOS-novos**(st7-absent→Closed sob nonzero explícita; primitivas sympy-✓): ∫dx/(x²+1)²-forma-POW
  (=porta-inv-controle-byte-idêntica) e ∫(x²+3)/(x²+1)²=2·[2.173-class]+arctan(x); log-form ∫(x+a)/(a+x)²
  =½·log((a+x)²). Re-routing-equivalente-medido: ∫(2x+1)^(−3)-sob-hipótese publica −1/(16(x+½)²) ≡ legado
  −1/(4(2x+1)²) (equivalência-exata-sympy✓).
- **DRIFT-ZERO-total** nos legsados-sem-hipótese: corpus p3/p6 byte-idêntico-base (incl. vizinhos
  anti-SOLV-003: (−x)^(−2/−3), (√x)^(−3/−4), (x+1)^(−3/2) — todos-resolvidos-pelas-rotas-legadas-intactas).
- Gate-da-hipótese-non-vacuoso: mesma-input-SEM-nonzero permanece ausência (pin-characterization).

## Dedup/localização-read-only-primeiro (como-ordenado)
Instância-2.173-1-JÁ-assertada-em `tests/calculus_integral_series_test.cpp:2546-2566` (∫dx/(x²+4x+5)² via
família-INT-03, oráculo-de-derivação+forma-canônica-pinada) — NÃO-duplicada: meu lote cobre a FORMA-POW
genérica (outro-caminho-de-código). D01/D04 = pins-de-recusa-em `tests/equivalence_100_test.cpp:232-233`
(intactos: ctest-completo-verde). Colisão-live-de-nomes ("sr14") varrida-pré-escrita: única. Coordenação:
Zona-src/calculus/integrate.cpp-clean-pré-edição (WIP-alheio-era integ_detail.cpp+agents.txt — intocados/
nunca-stagiados; internal/text+core_format-do-fix-SHC-186-já-landaram-pré-lote).

## Omissões-registradas (não-omissão-silenciosa)
- Expoentes-fracionários-negative (k∉ℤ): fora-do-flip (identidade-valeria-mas-consumidores-parciais
  assumem-inteiros; generalização-é-missão-própria → §gap-2).
- Bases-NÃO-afinas-com-full-parciais-atom-less ((x³+1)², (a−x)/(a+x)², x/(a+x)²): permanecem ausência-honesta
  (mecânica-de-parciais-sobre-Q(atoms)-livres é-generalização-distinta; pin-characterization-drift-visível).
- k>32: pow-form-preserva-identidade-sem-produto-expandido (teto-defensivo-de-bloat).

## Portões medidos
build-dir-PRÓPRIIO-declarado `tmp/exec-sr14/build-tests` (+`head/build`,`head/build-exc`; lib-isolada
pristina-com-patch `pm-build`) · **ctest-COMPLETO-extração-pristina-com-patch-isolado 31/31 verde** ·
math_calculus-verde-nos-DOIS-perfis · function_length RC=0 (split_reciprocal-refatorado-para-30-exatas;
violacões-baseline-intactas) · **module_budget-ΔRegistrado(diretiva-6): artefato=libsymmath.a alvo=symmath
toolchain=MinGW-UCRT/g++16.2 flags=Release+DEV_OPT=ON Δ=+1,928 B (3,865,796→3,867,724; +0.05%); linha-LTO=N/A
(builds-do-gate-sem-SYMMATH_LTO)** · staging-explícito só-desse-lote.

## Gaps→feature (missão-posterior-quando-arbitrada; pins-drift-visíveis-devolvem-gatilho)
1. Fracionários-negative-k no-split (consumidores-parciais-primeiro).
2. Parciais-plenos-sobre-Q(átomos-livres)[x] p/ bases-cúbicas/paramétricas não-afins (fecha os 3.characterization).
3. Eco-de-hipóteses-em-result.conditions para-o-route-novo (precedente-limitação-int-PAR(c)-registrada-lá;
   decisão-de-owner-se-propaga-ou-não).