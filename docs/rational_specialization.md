# Especialização em Racional: auditoria, conversão genérica e tabela de tipos

Arbitragem do dono (dez/2026): *"analise onde há especialização em Racional e tente converter para
API genérica que aceita qualquer tipo; adicione a cada função o tipo de número que aceita e o porquê"*
e, na sequência: *"uma das origens desse problema é a falta de reuso de funções — localize trechos de
código que já estão implementados como funções"*. Este documento é o registro das duas frentes.

## 1. Auditoria: onde a casa decide em Racional

`grep try_rational()` mede **270 sítios** em `src/`. Eles caem em três buckets comNaturezas DIFERENTES —
converter todos "para genérico" seria violar a disciplina da casa (*sem prova, nada publicado*):

### Bucket A — Portões de PROVA (permanentemente racionais, por decisão)

| Sítio | Por quê exige Q |
|---|---|
| `solver/ode_exact.cpp` (raízes características, resíduo) | Publicar exige identidade PROVADA; double opaco não prova `pow(√k)²=k`. Coeficiente fora de Q → recusa nomeada `invalid-argument`, nunca palpite. |
| `solver/solve.cpp`, `trig_solve`, `cardano_detail` | Classificação completa de raízes precisa de exatidão (Complete vs parcial muda o contrato). |
| `core/equivalence.hpp` (`equivalent`) | Só responde VERDADE sob prova; provas vivem em leis algébricas sobre Q. `~√2·~√2 = 2` permanece recusa honesta (pin: `numeric_injection`). |
| `internal/rat_detail.hpp` (Gauss/Bareiss) | O próprio header declara: *"esta unidade PERMANECE racional-pura de proposito"* (NOTA SLD-05) — pivô simbólico vira condição Nonzero(pivô), nunca valor aproximado. |

### Bucket B — Pipeline de VERIFICAÇÃO (devia ser genérica; corrigida agora)

O nó `Numeric` caía em `default` dos switches formais e produzia **ausência silenciosa**, derrubando
recursos vizinhos cujas provas dependem daquele passo:

- **`diff_core`** (`calculus/diff_detail.cpp`): corrigido via **DIFF-GENERIC** — constante deriva zero
  para TODO tipo numérico; linearity propaga payload estruturalmente. Podas POR VALOR (zero em Mul/Add)
  continuam só em Rational: double não autoriza decisão de zero sem epsilon nomeado.
- **`integrate`**: NÃO tinha defeito próprio — sua prova de primitiva deriva o resultado, e o null
  silencioso de `diff_core` causava a recusa `not-supported`. Corrigido o choke point, `∫~√2·x dx`
  fecha em `½·~√2·x²+C` com prova (`resolved=1`). Um sítio destravou dois recursos.

### Bucket C — Passagem estrutural (já genérica)

`n_evaluate` (dobra aritmética/trig/potência de payloads), `solve` (aceita coeficiente Numeric e
publica a quadrática), `substitute`/`format` (reconstruem/imprimem nós de qualquer tipo).

## 2. Reuso: segundos exemplares found and eliminados

O pedido do dono achou duplicatas reais — código que JA EXISTIA como função compartilhada e estava
reimplementado:

| Duplicata | Fonte única (já existia) | Estado |
|---|---|---|
| `local_rational_square_root` em `ode_exact.cpp` (laço `sqrt(int64)+ajuste`, teto `fits_long_long`) | `internal/sqrt_detail.hpp::detail::exact_sqrt` (+ `isqrt_floor` Newton sobre Integer arbitrário) — criada por reloc pure em D6-move, consumida por cardano_detail | **ELIMINADA** — os dois sítios callers de `ode_exact` usam `detail::exact_sqrt`; domain idêntico (negativo→nullopt) e semanticamente MAIS forte (sem teto int64) |
| `rational_product` / `rational_sum` / `make_neg_rational` em `ode_exact.cpp` | `internal/poly_canon.hpp::canon_rat_mul/add/neg/div` — contrato rat_detail: *"nenhuma segunda verdade aritmetica vive aqui"* | **ELIMINADAS** — viraram fachada fina sobre `canon_rat_*` (nomes mantidos, ~20 sítios callers intactos); montagem manual de `Rational(...)`, berço do bug EDO-2A/DEN, substituída por `canon_rat_div` |
| `deq_rational_is_square` no adaptador UI (3ª cópia do teste de quadrado perfeito) | mesma matemática de `detail::exact_sqrt` | **PERMANECE, com razão estrutural**: `ui/` é projeto isolado e só inclui headers PÚBLICOS (`include/symmath/`); `internal/` não é alcançável pela dependência unidirecional. Recomendação ao dono: promover `exact_sqrt` para API pública (core) ou expor via engine — decisão de superfície de API, registrada como follow-up |

Verificação pós-consolidação: ctest 13/13 + 11/11, sweep de 1075 EDOs (perfis inteiro/fração) com
resultado IDÊNTICO bytes-a-bytes nas famílias publicadas — consolidação foi comportamento-preservante,
como deve ser refatoração.

## 3. Tabela por função: tipo numérico aceito e por quê

| Função | Rational/Integer | Constant (π,e,i) | Numeric (~payload) | Symbol/fora | Regra |
|---|---|---|---|---|---|
| `differentiate` | ✅ aritmética exata | ✅ deriva zero | ✅ desde DIFF-GENERIC (constante→0; linearity propaga) | ausência honesta fora das regras formais | Derivar é regra FORMAL; nenhum passo avalia o número |
| `integrate` | ✅ tabela de linhas em Q | ✅ formas cobertas | ✅ via linearity + prova por derivação (DIFF-GENERIC) | status Unevaluated + failure nomeado; SEM fallback numérico silencioso (escopo Wolfram deliberado) | Integração é busca de forma + PROVA por derivação |
| `equivalent` | ✅ decide sob prova | ✅ onde há lei canônica | ❌ recusa — payload opaco não prova identidade | depende domínio/hipóteses | Verdade só sob prova; prova exige Q |
| `solve` (algébrico) | ✅ raízes completas em Q | ✅ | ✅ coeficiente Numeric entra na fórmula quadrática | recusa nomeada (Unknown ≠ completo) | Completude exige classificação exata |
| `ode_solve_exact` (coeficientes) | ✅ publica com prova de resíduo | ✅ quando a linha cobre | ❌ `invalid-argument` nomeado | — | Raiz/resíduo PROVADO exige aritmética exata |
| `n_evaluate` | dobra para forma exata quando possível | dobráveis onde há valor definido | ✅ é o destino da ilha (rotulado `~`) | mantém símbolo | Ilha opt-in D29; saída sempre rotulada aproximada |
| `rat_detail`/linalg (pivôs) | ✅ pura por decisão SLD-05 | — | ❌ absence tipada (nullopt/failure) | pivô simbólico → condição Nonzero | Eliminação com pivô desconhecido exigiria normalização genérica inexistente |

## 4. Follow-ups registrados

1. **Promover `exact_sqrt` a API pública** (ou rota de engine) para eliminar a 3ª cópia no adaptador UI — decisão de superfície de API do dono.
2. `numv(pi)`/`numv(e)` ainda recusam: constantes não dobram em Numeric dentro de `n_evaluate` (capacidade, tabela pendente).
3. ODE numéricas (`src/numeric/`) sem comando na UI — capacidade própria, fora desta fatia.

## 5. Varredura completa src/+include (quatro auditores paralelos)

Registro BRUTO completo em **`docs/audit_rational_sweep.md`**: ~280 sítios classificados um a um como
[OBBRIGATÓRIO] / [GENÉRICO-PODIA] / [HÍBRIDO], com ◆ marcando sítios antes não catalogados (cadeia
eigen, LP/simplex, witnesses Cardano/Ferrari, blocos Mat-03/04, bisseção/multiplicidade, tetos int64
auxiliares). Leituras principais:

- ~80% dos sítios são portões de prova legítimos — conversão em massa NÃO é o caminho.
- **6 padrões remanescentes** onde genericidade fecharia cobertura com precedente interno pronto:
  `integ_detail.cpp:1716` (symmetric-argument), `series.cpp:371` (Laurent vs Taylor),
  `series.cpp:571` (integral termo-a-termo), `integrate.cpp:932` (u-sub expoente não-Q),
  `limit.cpp:63` (alvo Constant → Unknown mudo), `differentiate.cpp:116/182` (ordens silenciosas).
- **9 grupos de reuso faltante** (Tabela 2 do doc da varredura), incluindo duas segundas verdades
  aritméticas VIVAS dentro de src/: `ode_special.cpp:109` (cópia do quadrado-perfeito que sobreviveu
  à consolidação §2 — pode incluir internal/) e `ode_special.cpp:128-145` (montagem manual de Rational).
- Os canais de apresentação `~` já maduros vivem em `src/numeric/` (Witness/BoundedValue/
  BoundKind::Estimated, DEC-07=B) — modelo a copiar para os refusos ◆ em vez de semântica nova.
---

## Ledger REUSE — [DESIG-FASE2] leitura afim a·v+b consolidada em internal/linear_form (arbitragem do dono)

A missão desigualdades (fase 2) criou um leitor de forma linear `linearize` local em
`src/inequalities/transformations.cpp`, sobreposto conceitualmente ao leitor paramétrico do solver
(`read_x_term`/`read_param_coeffs` → `parametric_linear_root`, rota exp/log/Bhaskara). Por lei da
casa (precedente REUSE/CANON 51ec302; contrato "nenhuma segunda verdade aritmética"):

- **DONO ÚNICO**: `src/internal/linear_form.hpp/.cpp` (`internal::linear_form`) — decomposição por
  termo COM distribuição estrutural (convolução de produtos, espelhando `read_poly_monomials`),
  montagem canônica dos slots por make_add/make_mul na ordem de primeira aparição, guardas de
  higiene (`is_zero_term`, `mentions`) espelhadas. Aritmética exclusivamente via fábricas/funções
  canônicas do core.
- **Consumidores**: `inequalities/normalize_linear` (decisão de SENTIDO via sinal do líder: ordem
  canônica em Q para racionais; SignAnalysis+hipóteses para simbólicos) e
  `solver/solve_detail::parametric_linear_root` (mantém APENAS sua camada semântica: root=(-b)/A +
  condições nonzero(líder)). Critério de aceitação da fusão: comportamento observável IDÊNTICO —
  medido: ctest raiz completo verde (goldens byte-a-byte das rotas exp/log/Bhaskara intactos).
- Regra permanente registrada nesta missão: antes de qualquer transformação nova, grepar a lib pelo
  conceito (linearize/affine/isolate/monotonia...) e reutilizar o dono existente.
