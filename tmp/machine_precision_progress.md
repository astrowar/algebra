# machine_precision — progresso da missão (FINAL)

Missão do dono: tornar a PRECISÃO DA MÁQUINA (hoje assumida como binary64 implicitamente) um
PARÂMETRO DE CONFIGURAÇÃO explícito, único e consultável — pensando no alvo embarcado ESP32.

## Estado FINAL

| Fase | Estado | Commit / evidência |
|------|--------|--------------------|
| Pin RED-first (API inexistente ⇒ falha de compilação) | FECHADO | `58eae84` — tests/machine_precision_test.cpp + alvo ctest machine_precision; build falhou com "machine_precision.hpp: No such file" medido antes do plumbing |
| Ponto único machine_precision.{hpp,cpp} (sem lock) | FECHADO | `e05cb12` — default MEDIDO via numeric_limits<double>; from_ieee(24,8) p/ embedder; tabela EXATA de potências de dez (bit-a-bit vs literais) |
| Plumbing dos pontos hardcoded | FECHADO | `e05cb12` — 14 sítios em 7 arquivos (tabela completa em docs/machine_precision.md); defaults reproduzem o histórico bit-a-bit |
| Suite nova (default idêntico + binary32 simulada recusa nomeada) | FECHADO | pins verdes: recognize 1/3@1e-12 aceito no default; sob binary32 RECUSA com machine_resolution_floor==eps; witness rotula mantissa usada |
| Probe ESP32-simulado (só números) | FECHADO | tmp/machine_precision_probe.cpp — saída colada em docs/machine_precision.md §3 |
| Doc docs/machine_precision.md | FECHADO | `b943e74` — tabela antes→depois, derivações, API pública mínima, desvios, conexão ADIADO numv(pi)/numv(e) |
| Coordenação 'complex-feasibility' | ENVIADO | avisado antes de tocar headers citados por ele (aditivo, comportamento default inalterado); sem resposta necessária |

## Verificações finais

- ctest raiz: **18/18 verde** (17 históricos inalterados + machine_precision novo).
- ui: **91/91 verde** contra esta lib (medição em worktree limpo tmp/wt-mp-check @ e05cb12 —
  ATENÇÃO: a árvore ui/ tem WIP NÃO COMMITADO de outro agente que falha o pin de banner
  "18 funcs"; não é desta missão e o worktree isola a medição).
- tools/check_internal_strings.sh: verde ("OK: política de strings respeitada").
- Sem locks novos; sem push (3 commits locais).

## Desvios documentados (docs/machine_precision.md §4)

- Mundo EXATO (Q, interval, AlgebraicNumber/bisseção F4 "sem epsilon") NÃO recebe tolerância de
  máquina — lei exato≠aproximado; decisão registrada, não é [ADIADO] de trabalho.
- EDGE_LEVEL_TOL (1e-9) / EDGE_CERT_TRIGGER (1e-6): calibração custo/ruído do pipeline Simpson do
  mundo de referência; recalibração proporcional pertence ao port de float nativo.
- Amostragem segue double do host até port real; config governa política de publicação/tetos.