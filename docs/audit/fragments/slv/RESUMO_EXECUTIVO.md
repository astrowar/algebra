# Resumo executivo — Auditoria de atalhos frente SOLVER-TRIG (worker shc-slv) · CONSOLIDAÇÃO

**Auditado:** worktree `C:/dev/algebra-shc-slv` detached @ **467de06** (`git status --short` só
`?? .szwork/` ⇒ produto intacto; a ablação foi revertida — original preservado em
`solve.cpp.orig`, patch gravado em `ablation_trig_dispatch.patch`, **nunca commitado**).
Build dedicado `.szwork/build-slv` (Debug + `SYMMATH_ALLOW_EXCEPTIONS=ON`, para que o caminho de
recusa vire dado capturável e não exceção).

> Documento escrito na fase de RETOMADA: as 4 fichas e o fragmento já estavam gravados; aqui está a
> consolidação/índice que faltava + verificação cruzada das evidências. Nenhum probe refeito.

## 1. Estado final da frente

| Item | Valor |
|---|---|
| Fichas | **4** — `SHC-SLV-01_card.md` … `SHC-SLV-04_card.md` (na raiz de `.szwork/shc-slv/`; a frente 04 cobre dois registros) |
| Fragmento de falhas | **7 registros** em `failures_slv.jsonl`: `SLVF-001..005` + herança `SLVF-H01/H02` |
| Casos medidos | **63** (`cases_467de06.jsonl`) **+8** follow-up (`cases_followup.jsonl`) = **71**; mesma matriz re-executada ablada (`*_ABLATED.jsonl`) |
| Ablação | `ablation_trig_dispatch.patch`: dispatch trig de `src/solver/solve.cpp:541` comentado |
| Verificadores | `verify_slv.py` (self-test anti-verificador-mudo OK; corrida real 63 casos: 0 FAIL, demais SKIP-sem-spec por ausência de spec pública), `kn_capture_check.py` (pontos-fixo/resíduos mpmath dps=60) |

## 2. Índice ficha ↔ registro do fragmento ↔ severidade

| Ficha | Registro(s) | Severidade | Atalho auditado (file:line @467de06) | Veredito da semente (iv) |
|---|---|---|---|---|
| SHC-SLV-01 | `SLVF-001` (+ componente S3 de cobertura) | **S1** | `src/solver/trig_solve.cpp:115` (`gated_family` fixa `integer(symbol("k"))`), `:252` (mono), `:277` (afim); contraste guardado `:332 fresh_parameter()` usado em `:429` (sub-lote D) | **VALIDADO**: gatilho estreito **e**, quando dispara com incógnita chamada `k`, publica raiz FALSA sob `Complete` |
| SHC-SLV-02 | `SLVF-002` | **S4** | `trig_solve.cpp:157-168 linear_coefficient` (`try_rational()` por filho; `pow(q,-1)` numérico não folded) | fragilidade-de-representação: `sin(x/2)=1/2` recusa vs `sin(x*(1/2))=1/2` Complete(2) |
| SHC-SLV-03 | `SLVF-003` | **S3** | `src/solver/solve.cpp:541/:545` exigem `refused.size()==1` | ausência honesta confirmada (capacidade perdida; fila pré-existente SLD-06) |
| SHC-SLV-04 | `SLVF-004` + `SLVF-005` | **S5** / **S5-info** | dobras mono p/ c=±1 (geradores duplicados); `rational_within_unit :59` só decide nó Rational ⇒ `sin(x)=pi()` povoa BranchLimited | cosmético/informativo |
| — | `SLVF-H01`, `SLVF-H02` | fixed-verified | herança da auditoria de soundness: SOLV-001/SOLV-002 **corrigidos em 467de06** | replay: resíduos 0.0 exatos (dps=60); `nonzero(a)` publicado como condition |

## 3. Verificação cruzada feita nesta retomada

- **Árvore limpa**: nenhum arquivo de produto alterado/restante da ablação (`solve.cpp` == 467de06;
  cópia `.orig` só dentro de `.szwork`).
- **Matriz ablada completa**: 63/63 e 8/8 ids presentes nos dois lados, sem caso perdido.
- **Nenhum caso vira ERRADO sem a família** (teste direto do "atalho mascara lacuna"):
  transições observadas em `cases_467de06` → `(complete→unknown) 10`, `(complete→branch-limited) 22`,
  `(branch-limited→unknown) 1`, e estáveis `(unknown→unknown) 17`, `(branch-limited→branch-limited) 8`.
  Nos 5 casos que permanecem `complete`/`complete` (TR-02, TR-05, H1, H2, H3) **geradores e
  condições são idênticos** — são caminhos NÃO-trig (herança SOLV + potências), logo invariância
  esperada confirmada caso a caso. Em `cases_followup`:
  `complete→unknown 4`, estáveis 4 ⇒ o sub-lote D é load-bearing nos zeros, mas nunca publica errado.
- **Evidência numérica do S1 reproduce a partir dos artefatos**: `kn_capture_evidence.jsonl` mostra
  auto-testes corretos (controle positivo `k=π` residual 1.1e-61; controle negativo `k=π/2` refutado)
  e depois KN-02 ponto-fixo `π/(1−2π) ≈ −0.594639875554` com resíduo `|sin| = 0.56021 ≠ 0`, e a
  solução verdadeira `k=π` fora da imagem de qualquer binding ⇒ INCOMPLETO+FALSO sob `Complete`.
- **Convenção de IDs**: fichas usam `SHC-SLV-NN`, o fragmento usa `SLVF-NNN`; a tabela §2 faz a
  ponte para a consolidação no relatório-mestre (§2/§8). Nada renomeado (caminhos citados nas fichas
  permanecem válidos).

## 4. TOP técnicas gerais ausentes (contribuição solve → §3 do relatório-mestre)

1. **Parâmetro fresco com guarda de captura nas dobras B/C** (generalizar `fresh_parameter()` de
   `trig_solve.cpp:332`, hoje usada só no sub-lote D): fecha a classe inteira `sin(k)=0` com
   incógnita `k`. Impacto ALTO (é o único S1 da frente) · redução BAIXA · risco BAIXO-MÉDIO
   (decisão de nome de parâmetro visível ao consumidor). Pré-requisito de teste: golden
   `solve(sin(k)=0,{k})` — hoje inexistente (goldens `solver_solve_test.cpp:635/:895` pinna só `x`,
   `:937` usa `k` via sub-lote D guardado).
2. **Fold de potências numéricas concretas antes da leitura de coeficientes**
   (`pow(Rational, negativo)` → Rational, espelhando `collect_denominators` `:353/:373`): remove a
   dependência da forma `operator/` vs `*rational()` (S4). Impacto MÉDIO · redução BAIXA · risco BAIXO.
3. **Prova de range estrutural além do nó Rational** (`|π| > 1` não provado ⇒ `rational_within_unit:59`):
   evitaria/BranchLimited-povoado enganosamente em ℝ e permitiria recusa nomeada. Impacto BAIXO-MÉDIO ·
   redução BAIXA · risco BAIXO (eco do "zero hole conhecido" do relatório F2 §3 itens 5–6).

## 5. Artefatos

Fichas `SHC-SLV-0[1-4]_card.md` · fragmento `failures_slv.jsonl` · probes
`slv_trig_probe.cpp/.exe(+_abl)`, `slv_followup_probe.cpp/.exe(+_abl)`, `iso_probe.cpp/.exe`,
`solve_probe0.cpp/.exe` · saídas `cases_467de06(.jsonl/_ABLATED)`, `cases_followup(.jsonl/_ABLATED)`,
`kn_capture_evidence.jsonl`, `kn_capture_out.txt`, `iso_out.txt`, `probe0_467de06.txt`,
`verify_out.txt`, `verify_followup_extra.jsonl` · verificadores `verify_slv.py`,
`kn_capture_check.py` · patch `ablation_trig_dispatch.patch` · original `solve.cpp.orig`.

## 6. Bloqueios

**Nenhum item BLOQUEADO nesta frente.**