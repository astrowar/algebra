# Resumo executivo — Auditoria de atalhos frente LIMITS (worker shc-lim) · CONSOLIDAÇÃO PÓS-VERIFICAÇÃO

**Auditado:** worktree `C:/dev/algebra-shc-lim` detached @ **467de06** (`git log -1` = 467de06;
`git status --short` só mostra `?? .szwork/` ⇒ produto intacto, REPORT-ONLY respeitado).
Builds dedicados: `.szwork/build-def`, `.szwork/build-CPL08`, `.szwork/build-CPL09`,
`.szwork/build-CPL10`. Ablação por patch (`ablation_guards.patch`,
`ablation_all_three_hooks.patch`) — **não commitado**; cópia-original preservada em
`limit_detail.orig.cpp`.

> Este resumo foi escrito na fase de RETOMADA (verificação de consistência interna da frente já
> gravada). Nenhuma ficha foi reescrita nem probe refeito: tudo abaixo é leitura/re-execução de
> artefatos existentes + um verificador de consistência novo (`check_consistency.py`).

## 1. Estado final da frente

| Item | Valor |
|---|---|
| Fichas | **5** — `cards/SHC-LIM-01..05_*.md` |
| Fragmento de falhas | **5 registros** `failures_lim.jsonl` (`SHC-LIM-01..05`; schema espelhando `docs/audit/failures.jsonl`) |
| Casos medidos | **55** variantes (famílias A/B/C/D em `out_base.jsonl`) **+3** da família E (`out_extra_full.jsonl`) = **58** |
| Builds de ablação | `noCPL08`, `noCPL09`, `noCPL10` (55 casos cada) + `extra_noCPL10` (3) |
| Verificador | `verify_limits.py` — `--selftest` OK (detecta valor errado / sinal errado / DNE falso; aprova claims certos; classifica ausência) |
| Verificador de consistência (novo nesta retomada) | `check_consistency.py` — parse de todos os JSONL, contagem de status por build, flips por ablação, cruzamento cards↔fragmento, presença dos arquivos referenciados |

## 2. Consistência verificada (fichas ↔ fragmentos ↔ builds de ablação)

Checagem executada por `python check_consistency.py`:

- **IDs**: `{SHC-LIM-01..05}` idênticos entre `cards/` e `failures_lim.jsonl` (sem órfãos nos dois lados).
- **Conjunto de casos estável entre builds**: os 55 ids de `out_base.jsonl` == os de cada
  `out_noCPL{08,09,10}.jsonl` ⇒ nenhum caso perdido/adicionado pela ablação.
- **Vereditos coerentes com as saídas**: `verdicts_*.jsonl` tem exatamente os mesmos ids do
  correspondente `out_*.jsonl`.
- **Flips de ablação batem com o que as fichas afirmam** (nenhum flip "surpresa"):

  | Ablação | exists→unknown | Outros flips | Afirmação no card/fragmento | Confere? |
  |---|---|---|---|---|
  | sem CPL-08 (`squeeze_sin_linear`) | **6** | 0 | "6 casos exists→unknown, resto idêntico" (SHC-LIM-01) | ✅ |
  | sem CPL-09 (`squeeze_exp_principal`) | **7** | 0 | "7 casos exists→unknown" (SHC-LIM-02) | ✅ |
  | sem CPL-10 (`difference_of_reciprocals`) | **0** nas 55 polinomiais | 0 | "0 mudanças nas 55 variantes polinomiais" (SHC-LIM-03) | ✅ |

  Flips sem CPL-08 (6): A01 `sin2x/x@0`, A03 `sin(-x)/x@0`, A12 `sin(x/2)/x@0`, A19
  `sin(x/3)/x@0`, **A13 `sin(a·x)/x@0` (paramétrico)**, D03a `sin2x/x@0` — todos `exists→unknown`.
  Flips sem CPL-09 (7): B03, B04, B05, B08, B09, B12, B13.
  **Nenhum caso troca de `exists` para OUTRO `exists` com valor diferente** ⇒ nenhum conflito de
  precedência detectável, o que sustenta o veredito REFUTADO de SHC-LIM-04 (ordem-de-if).
- **Classe única real do CPL-10 confirmada**: E01 (`cot x − 1/x@0`) e E02 (`2/(sin x+x) − 1/x@0`)
  são `exists(0)` **só** com o gancho (sem-CPL10 → `unknown`); E03 (M′≠0) permanece `unknown`
  honesto nos dois builds ⇒ a redundância demonstrada vale apenas na sub-classe polinomial
  (por isso a ficha corretamente NÃO propõe remoção).
- **Distribuição de vereditos** (`verdicts_*`): base = 23 OK / 28 GAP-absent-honest /
  4 UNVERIFIABLE-PARAMETRIC (total 55); sem-CPL08 = 18 OK / 33 GAP; sem-CPL09 = 17 OK / 34 GAP;
  sem-CPL10 = 23 OK / 28 GAP (idêntico ao base, como a ablação exige). Family `extra_full` =
  2 OK / 1 GAP.
- **Arquivos referenciados pelas fichas existem** (`probe_shc_lim.cpp`, `probe_extra.cpp`,
  `out_*.jsonl`, `verify_limits.py`, patches, builds `build-CPL08/09/10`). As únicas
  referências "ausentes" reportadas pelo checker são caminhos de PRODUTO
  (`src/calculus/limit_detail.cpp`, `src/algebra/../series.cpp`), que existem no worktree mas não
  dentro de `.szwork/shc-lim/` — falso positivo do checker, não lacuna.

## 3. Achado novo desta retomada (infra de evidência, S5-cosmético)

Os 5 `verdicts_*.jsonl** estavam gravados em **latin-1/cp1252**, não UTF-8 (bytes `0xE7` = "ç" em
`extrapolação`), logo `json.loads(abrir(f, encoding='utf-8'))` falha neles. Conteúdo íntegro;
apenas encoding. Para permitir a consolidação em `docs/audit/shortcut_failures.jsonl` sem mojibake
foram geradas cópias normalizadas (**aditivas; originais byte-a-byte intactos**):

`verdicts_base_utf8.jsonl` · `verdicts_noCPL08_utf8.jsonl` · `verdicts_noCPL09_utf8.jsonl` ·
`verdicts_noCPL10_utf8.jsonl` · `verdicts_extra_full_utf8.jsonl` (mesmas contagens de registro).
Os demais JSONL das frentes (`failures_lim.jsonl`, `out_*.jsonl`, todos os do shc-alg/shc-slv) já
são UTF-8 válidos.

## 4. Tabelão card → veredito → severidade

| Card | Atalho (file:line @467de06) | Veredito da semente | Severidade |
|---|---|---|---|
| SHC-LIM-01 | CPL-08 `squeeze_sin_linear` — `src/calculus/limit_detail.cpp:508`, gancho `finite_limit:810` | **VALIDADO-PARCIAL**: publicações corretas, mas vizinhança estrutural ampla cai em ausência honesta; comentário de fronteira (:~411) sub-declara os pontos cegos (denominador agrupado `pow(3x,-1)`, Mul aninhado `2·sin(x)/x`) | **S3+S4** |
| SHC-LIM-02 | CPL-09 `squeeze_exp_principal` — `limit_detail.cpp:618`, gancho `:820` | **VALIDADO-PARCIAL**: mesmo padrão; ASSIMETRIA com CPL-08 — aceita denominador negativo/agrupado (B05 `(eˣ−1)/(−2x)=−1/2`) onde CPL-08 declara ausência | **S3** (+assimetria S4 registrada) |
| SHC-LIM-03 | CPL-10 `difference_of_reciprocals` — `limit_detail.cpp:748`, ganho `:831` | **REDUNDANTE (não-errado)** na sub-classe polinomial — prova por ablação; valor único só p/ denominadores não-polinomiais (E01/E02); remoção NÃO proposta | **OK** (+S3 menor: escalares irracionais C04) |
| SHC-LIM-04 | ordem-de-if `finite_limit:782-846` | **REFUTADA**: nenhum conflito de precedência em 58 casos + gêmeos D01–D05; hand-offs CPL-10→rota-racional funcionam | **OK** |
| SHC-LIM-05 | valores publicados — `combine_coefficients` ~`:470` | coeficientes `pow(k,-1)` publicados como AST em vez de `rat(1,k)` ⇒ comparação estrutural de consumidores falharia | **S5** |

Sem registros S1/S2 nesta frente: os três ganchos de limites **publicam somente valores corretos**;
a lacuna dominante é AUSÊNCIA HONESTA onde a técnica geral (série+termo-líder de
`src/algebra/.../series.cpp:taylor()/truncate_to_order()`, explicitamente não consumida por
limites — comentário `limit_detail.cpp:~407`; ou rota derivacional N′/D′) cobriria.

## 5. TOP técnicas gerais ausentes (contribuição limits → §3 do relatório-mestre)

1. **Consumir série/Taylor como técnico geral de limite** (substitui CPL-08/CPL-09 por uma regra
   única): fecharia A02/A17/A18/D03b/D03c, B01/B02/B06/B11 de uma vez. Impacto ALTO · redução
   BAIXA-MÉDIA (código já existe, falta fiação) · risco MÉDIO (decisão de domínio/ramo).
2. **`absorb_factor` recursivo dentro de `Pow(base,-1)` + achatamento de Mul antes do gate**:
   elimina a dependência de forma-AST que hoje decide "publica valor" vs "Unknown" em formas
   matematicamente idênticas (S4 de SHC-LIM-01/02). Impacto MÉDIO · redução BAIXA · risco BAIXO.
3. **Refusão CPL-10 → rota racional quando ambos denominadores parseiam em `split_rat`**:
   reduz código duplicado mantendo resultado idêntico (prova de equivalência já está em disco).
   Impacto BAIXO-MÉDIO · redução BAIXA · risco BAIXO (pré-requisito: golden cobrindo E01/E02).

## 6. Artefatos

Fichas `cards/SHC-LIM-0[1-5]_*.md` · fragmento `failures_lim.jsonl` · probes
`probe_shc_lim.cpp` (+`probe.exe`, `probe_noCPL08/09/10.exe`, `probe_extra*.cpp/.exe`) · saídas
`out_{base,noCPL08,noCPL09,noCPL10,extra_full,extra_noCPL10}.jsonl` · vereditos `verdicts_*`
(+ cópias `_utf8`) · verificadores `verify_limits.py`, `check_consistency.py` · patches de ablação
`ablation_guards.patch`, `ablation_all_three_hooks.patch` · original preservada
`limit_detail.orig.cpp`.

## 7. Bloqueios

**Nenhum item BLOQUEADO nesta frente.**