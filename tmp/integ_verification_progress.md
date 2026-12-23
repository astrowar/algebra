# Progresso anti-bloqueio — FUZZ-DIFERENCIAL + FRONTEIRA DE COBERTURA

Estado: **FECHADO** (entregáveis 1 e 2 completos; commits locais 2e91c62 + 261d1f7; push NÃO autorizado).

Missão: (1) fuzz differential de integrate() com verificação d/dx(F)-f≡0 canônica + amostragem
numérica adversarial (caça de erros SILENCIOSOS); (2) corpus ~400+ formas novas além da tabela
campanha (~304 medidas), rodar SymMath vs GT Wolfram, quantificar fronteira.

## Resultado final (números medidos)

- Entregável 1: N=2048 integrandos determinísticos (seed 0x5EED20261701; as 512 primeiras = corrida
  primária): 1737 RESOLVED verificados (canônico 397 / oráculo 1340 / numérico adversarial),
  311 REFUSED, **SUSPECT=0 (erros silenciosos ZERO)**. Detector meta-validado (--selftest OK).
- Entregável 2: 503 formas NOVAS (513 geradas − dedupe campanha/local): PASS 428 (85,1%),
  BUG-COB 71 (recusa c/ GT elementar — fila de correção), TODO 3 (GT não-elementar legítimo),
  DUP 1. Silenciosos na fronteira: 0. Recusas todas pelo canal tipado honesto (failure=NotSupported).
- Top causas estruturais: C1 trig-log afim 18×, C3 hiperbólicas 14×, C2 ângulo-dobro prévio 12×,
  C4 sqrt circular direta 6×, C5 produto→soma 6×, C6 álgebra de log 6×, C7 cauda 9×.
- Migração-durante-campanha: base-a exponencial 8/8 PASS, artanh/arctan escalados+deslocados 32/32,
  quadráticos gerais 20/20 (confirmam grupos BUG-INT 1-6 do irmão independentemente). t0↔t1 diff=∅
  (sem mudança de engine dentro da minha janela).

## Janelas de rebuild (coordenação agent_send)

- [x] 'agent' confirmou estado seguro pós-commit 381389f antes do primeiro build meu.
- [x] Rebuild da suíte anunciado aos dois; 'agent-2' respondeu LIVRE (missão fechada em 6b52ad5);
      informei que nenhum dos pins dele (BUG-STRESS/HIP) foi exercitado pelas minhas sondas.
- [x] Aviso recíproco mantido até o fim.

## Artefatos

- Versionados: tests/integration_frontier_test.cpp, tests/runner_integration_frontier.cpp,
  CMakeLists.txt (bloco append-only integration_frontier), tools/integ_fronteira/{gen_corpus.py,
  gen_gt.py,classify.py}, docs/reference/fronteira_cobertura_integracao.md.
- Brutos (tmp/fuzzint/, não versionados por padrão casa): fuzz_probe.cpp/.exe, fuzz_512.tsv,
  fuzz_2048.tsv, frontier.psv (503), frontier_probe.cpp/.exe, frontier_sm_t0/t1.tsv, gt_fronteira_[0-5].wl/.out,
  matriz_fronteira.tsv, classify_out.txt, host_eval.hpp.

## Notas de ambiente registradas (não bloquearam)

- WolframScript 1.6.0 deste host: lookup cases[id] por chave-string em associações QUEBRA
  (medido em t5.wl/t6.wl) — contorno: lotes WL como linhas diretas {id, Check[...]} (gen_gt.py).
- DSL da casa não aceita expoente não-parentizado (^x) — gerador usa ^(x).
- Coluna DSL de tmp/campaign/casos.psv é sintaxe WL (espaços) — parser da casa não lê; dedupe
  contra campanha feito no lado WL normalizado + equivalent().
- Defeitos de GERADOR (não de cobertura): fc1005/fc1006 ("x--1"/"x--2") rejeitados pelo Wolfram;
  SymMath fecha ambos — fora da contagem de novidade.