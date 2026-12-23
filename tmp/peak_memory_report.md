# Relatório — PICO de memória viva por workload (high-water mark de heap)

**Data:** 2026-12-17 · **Branch:** v2 · **Alvo:** ESP32 (~600 KB de RAM livre)
**Missão:** medir QUANTAS operaçoes estouram o orçamento de 600 KB e ONDE está o pico.

## 1. Metodologia

- Sonda autônoma `tmp/peak_probe.cpp` (+ varredura extra `tmp/peak_probe_e2.cpp`), compilada
  direto com g++ contra cada archive — nenhum binário de teste do projeto foi executado
  (conforme aviso do hang pré-main, que agora está corrigido nos commits 08728e9/003add0).
- Override global de `operator new/delete` (scalar + array + alinhado, com header próprio de 16 B
  para sized-delete-safe) mantendo: `vivo` = somatório(alocado − liberado) em bytes pedidos,
  `HWM` = máximo atingido, contagem de blocos vivos como proxy de nós. Reset do HWM antes de
  cada workload; **pico_delta = HWM − vivo_no_reset** (memória transitória atribuída à operação).
- Workloads idênticos nas duas árvores (APIs conferidas como iguais entre `include/` e
  `tmp/wt-base/include/`). Builds medidos (todos linkaram limpo):

| Artefato | Árvore | Perfil | Diretório |
|---|---|---|---|
| probe_cur_exc.exe | atual (SSO commitada) | exceções (`build/libsymmath.a`) | rebuild limpo 2026-12-17 |
| probe_cur_emb.exe | atual | embarcado (`SYMMATH_NO_EXCEPTIONS`+`NO_IO`, -Oz) | `tmp/build-cur-emb/libsymmath.a` |
| probe_base_exc.exe | f6ec54e | exceções | `tmp/build-base/libsymmath.a` |
| probe_base_emb.exe | f6ec54e | embarcado | `tmp/build-base-emb/libsymmath.a` (construída p/ esta missão) |

- **Achado de compilação:** a árvore atual NÃO compilava no perfil embarcado: a mudança SSO não
  commitada tinha 3 `throw std::out_of_range` crus em `src/core/integer.cpp` (Limbs::at/pop_back),
  incompatíveis com `-fno-exceptions`. Foi aplicado o canal único da casa (`core/trap.hpp`,
  `reject()` sob `#ifndef SYMMATH_NO_EXCEPTIONS`) — hoje incluído na árvore commitada. Sem isso,
  o perfil embarcado simplesmente não linka.
- **Os dois perfis dão bytes IDÊNTICOS**: as flags `NO_EXCEPTIONS/NO_IO` só alteram canal de
  erro/EH e iostream, nenhum caminho de alocação. Abaixo, uma única coluna por build vale para
  ambos os perfis (medido explicitamente nos 4 binários; saída colida em `tmp/peak_*.out`).

## 2. Tabela comparativa — pico DELTA por workload (bytes de heap)

| Workload | Baseline (f6ec54e) | Atual (SSO) | Δ | Blocos pico (base→atual) |
|---|---:|---:|---:|---|
| A construção polinômio grau 3 | 2 472 | 2 144 | **−13%** | 49 → 31 |
| B EDO y''+(2/5)y=0 (ode_solve_exact) | 17 574 | 15 550 | **−12%** | 279 → 202 |
| B2 EDO y'+y=x | 12 688 | 11 232 | **−11%** | 171 → 115 |
| C integrate((x³+2x)/(x²+1), x) | 10 848 | 9 288 | **−14%** | 203 → 124 |
| C2 differentiate da mesma racional | 6 816 | 6 032 | **−12%** | 114 → 88 |
| D factor(expand((x−1)^5)) | 7 400 | 6 184 | **−16%** | 153 → 65 |
| D2 simplify((x²−1)/(x−1)) | 4 936 | 4 256 | **−14%** | 102 → 57 |
| E expand(pow(x+1,24)) | 21 736 | 18 576 | −15% | 399 → 201 |
| E expand(pow(x+1,48)) | 43 332 | 36 752 | −15% | 783 → 393 |
| E expand(pow(x+1,96)) | 87 184 | 75 228 | −14% | 1 551 → 954 |
| E expand(pow(x+1,192)) | 178 884 | 156 056 | −13% | 3 087 → 2 046 |
| E expand(pow(x+1,256)) * | 249 644 | 219 416 | −12% | 4 111 → 2 756 |
| E expand(pow(x+1,384)) * | 377 260 | 332 232 | −12% | 6 159 → 4 170 |
| E expand(pow(x+1,512)) * — RECUSADO | 143 708 | 123 616 | — | recusa pelo NodeBudget |

\* varredura adversarial (`probe_e2_*`); valores idênticos nos dois perfis de build.

Outros números relevantes:

- **Tráfego cumulativo de alocação** (todas as workloads A–E192): baseline 15 274 113 B →
  atual 3 435 848 B (**−77%**). A SSO derruba drasticamente o número de idas ao heap, o que é
  tão importante quanto o pico num MCU: menos fragmentação e menos churn.
- **Estado residente pós-workloads**: baseline deixa 54 blocos vivos (348 B residuais de estado
  global/internamento); atual deixa 1 bloco (104 B). Ganho pequeno mas gratuito.
- **Recusa do teto adversarial**: `default_limits()` tem `max_nodes=1024`, `recursion_depth=256`
  e **`memory_budget_bytes=0` (= sem teto de memória)**. O `expand(pow(x+1,n))` cresce quase
  linearmente e só é recusado pelo NodeBudget entre n=384 e n=512; logo antes da recusa o pico
  atinge **332 KB (atual) / 377 KB (baseline)** — ainda dentro de 600 KB, mas com folga de só ~1,8×.
- **estimate_footprint SUBESTIMA o heap real em ~1,6×** no caso pesado (n=384: estimativa
  212 508 B vs pico real 332 232 B). Quem cobrar orçamento pela estimativa precisa de fator de segurança.

## 3. Conclusão — o que cabe em 600 KB

- **ZERO das operações representativas estoura.** Construção de expressões, as duas classes de
  EDO exatas, integrate/diff de racional e simplify/fator de grau 5 picam entre **2 e 16 KB**,
  ou seja 1,7%–2,7% do orçamento: cabem com folga de 35×–280×. Rodando múltiplas dessas
  operações sequencialmente (mesmo sem liberar nada) seria preciso ~35 copies simultâneas para
  encostar nos 600 KB.
- **O limite de memória real não vem do heap, vem do NodeBudget.** Nenhuma operação reaches
  600 KB por conta própria dentro dos limites default: o teto efetivo hoje é `max_nodes=1024`,
  que informalmente segura o heap em ~330–380 KB (medido). Operações que RESPEITAM os limites
  nunca estouram o orçamento de RAM; o risco é justamente quem chama caminhos que não aplicam
  limites (ver recomendação 2).
- **Atenção empilhamento (stack):** o teto de profundidade de 512 frames já tem reserva
  documentada à parte (`internal::stack_budget.hpp`, frame×depth reservado do HWM de pilha); a
  medição acima é HEAP puro e deve ser somada a essa reserva ao dimensionar o firmware.
- O ganho SSO commitada (−11…−16% por pico, −77% em tráfego, −46 blocos em resident) aproxima
  o pior caso legítimo ainda mais do centro do intervalo seguro.

## 4. Recomendações (priorizadas)

1. **Ligar `ResourceLimits::memory_budget_bytes` por default no perfil embarcado** (hoje é 0 =
   ilimitado). Sugestão inicial: 393 216 B (64% de 600 KB), deixando reserve para pilha
   (512 × frame), dados da aplicação e fragmentação. Com SSO + fator de correção do item 3, o
   custo em falsos positivos sobre cargas legítimas é zero (maior pico legítimo medido: 16 KB).
2. **Fechar o buraco de limites em expand/canonicalização:** o sweep mostra que o único teto que
   pára o crescimento é o de NÓS; um caminho que ignorasse `default_limits()` (ou um usuário
   com limites explícitos frouxos) pode chegar a qualquer tamanho de heap antes do abort. Passar
   a checagem também por `estimate_footprint × 2` nos pontos de composição que já consultam
   `default_limits()` (`src/engine/composition.cpp`) dá um segundo cinto de contenção em bytes.
3. **Recalibrar `estimate_footprint` com fator de segurança medido (≥1,6×) ou trocar por amostra
   do contador real de heap.** A estimativa atual (sizeof nó + buffers + identifiers) não vê
   temporários de gcd/canon nem blocos de controle — no adversarial ela mente por 118 KB. Enquanto
   isso não existir, qualquer orçamento cobrado por ela é otimista exatamente onde dói.
4. (menor) Reduzir temporários da rota de verificação de resíduo em ODE (full_simplify da família
   domina o pico de 15,5 KB do workload B) e limpar o residuo de 54 blocos residentes do
   baseline — a versão atual já quase zerou isso; manter um pin de regressão.
5. (processo) Promover `tmp/peak_probe.cpp` a sonda de CI: pinar pico por workload por build e
   falhar se algum superar, ex.: 32 KB (representativos) e 350 KB (adversarial n=384). É barato
   (um TU, override de new/delete) e pega tanto regressão de algoritmo quanto de representação.

## 5. Artefatos

- Sondas: `tmp/peak_probe.cpp`, `tmp/peak_probe_e2.cpp`
- Binários: `tmp/probe_{cur,base}_{exc,emb}.exe`, `tmp/probe_e2_{cur,base}.exe`
- Saídas cruas: `tmp/peak_{cur_exc,cur_emb,base_exc,base_emb}.out`
- Libs auxiliares criadas (fora de tmp/wt-base e tmp/build-base, que não foram tocados):
  `tmp/build-cur-emb/libsymmath.a`, `tmp/build-base-emb/libsymmath.a`
- Reprodução:
  ```sh
  g++ -std=c++23 -O2 -Iinclude tmp/peak_probe.cpp build/libsymmath.a -o tmp/probe_cur_exc.exe
  g++ -std=c++23 -O2 -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO -fno-exceptions -fno-rtti \
      -Iinclude tmp/peak_probe.cpp tmp/build-cur-emb/libsymmath.a -o tmp/probe_cur_emb.exe
  # baseline: trocar include por tmp/wt-base/include e lib por tmp/build-base[-emb]/libsymmath.a
  ```