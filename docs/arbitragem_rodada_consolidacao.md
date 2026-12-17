# Arbitragem do dono — rodada de consolidação (dez/2026)

Decisão por item sobre a fila pós-desigualdades/quântico/complex:

| Item | Decisão | Prioridade | Requisitos amarrados |
|---|---|---|---|
| ℂ/Q(i) motor polinomial completo | **Adiar** (meia-medida: fundação Gaussian permanece) | P2 | `(1+i)(1−i)=2` sem expand manual DEVE ser suportável no futuro; gatilho p/ reabrir = demanda real em fatoração/simplificação/resolução sobre Q(i) |
| Newton em Q(i) | **Adiar** | P3 | Se um dia: residual \|f(z)\| cotado, critério de convergência, derivada nula, divergência, limite de iterações, não-finitos — E distinguir convergência do algoritmo de garantia matemática de existência/unicidade |
| Airy scaling paramétrico | **Aprovar** | P1 | `y''+kxy=0 ⇒ y=C₁·Ai(−k^(1/3)x)+C₂·Bi(−k^(1/3)x)` com **k≠0**; k=0 ⇒ y''=0 linear (caso separado); ramos da potência fracionária preservados se k complexo |
| Parabólicas cilíndricas | Adiar junto da decisão 5 | P2 | Não introduzir família de especiais sem infra numérica definida antes |
| Digitação de transcendentes | **Aprovar com restrições** | P1 | Distinção obrigatória: constante exata simbólica (`Pi`) vs aproximação (`numv(Pi)`); `NumericOrigin{Exact, MachineApproximation, ArbitraryApproximation}`; arredondamento/precisão explícitos nos resultados; **regra inegociável: aproximação jamais promovida silenciosamente a exato** |
| Node pool/slab (R2) | **Manter adiado** | P3 | Estresse exigido se reaberto: DAG compartilhado, destruição iterativa, refs concorrentes, lifetime entre operações, falhas de alocação. Não trocar ownership validado por economia que deixou de ser necessária |
| Memory budget 256 KB (R4) | **Aprovar** | P1 | Verificação ANTES das alocações contabilizadas; recusa estruturada; nenhum resultado parcial como sucesso; configurável POR OPERAÇÃO; contabilização consistente temporária+permanente; testes de ultrapassagem; desligar explicitamente possível; no ESP32 considerar memória EFETIVAMENTE disponível |
| Push (~15 commits) | **Autorizar após validação** | P0 | Árvore compreendida; testes passando; nada misturado; benchmarks registrados; goldens preservados; sem squash automático de decisões arquiteturais independentes |

## Ordem de execução autorizada (roadmap)

1. **Sincronização dos commits** — validar testes/goldens/histórico e fazer push;
2. **Memory budget** — default 256 KB + recusa estruturada;
3. **Transcendentes numéricas** — numv(Pi)/numv(e) com precisão e origem explícitas;
4. **Airy scaling** — generalização paramétrica + testes de equivalência;
5. **Revisão de integração** — RAM, CPU, determinismo e regressões.

Fora do escopo desta rodada: motor polinomial Q(i) completo, Newton Q(i), parabólicas cilíndricas, node pool/slab.

## Critérios permanentes (quatro propriedades fundamentais)

| Propriedade | Exigência |
|---|---|
| Determinismo | mesma entrada ⇒ resultado canônico consistente |
| Exatidão | nunca perder exatidão silenciosamente |
| Memória | operações limitadas falham de maneira controlada |
| Compatibilidade | não alterar resultados matemáticos já validados |

Qualquer alteração em `poly_canon` preserva os goldens de ordenação canônica.

## Orientação estratégica do dono

Três grandes frentes (fundação algébrica / computação numérica / matemática avançada) NÃO avançam
simultaneamente. A rodada atual consolida infraestrutura numérica e de memória; depois se investe em
expansão do domínio complexo e funções especiais. Próximo marco: **versão estável do Numeric Core**
com precisão e aproximação bem definidas — fundação para toda a matemática avançada futura.
## Decisões provisórias (pós-revisão de integração, aguardando confirmação do dono)

A revisão mediu dois pontos abertos; até nova arbitragem do dono, valem os default conservadores:

1. **Custo do gate MEM-BUDGET** (+5..13% hot path / ~x2 em expand n24-64 com budget ON):
   ACEITO como preço da contenção no host; se CPU virar gargalo no embarcado, migra para
   faturamento amostral (cobrança só em pontos de amortização da composição).
2. **Gate não dispara no adversarial n=384** (pico real 308 KB > budget 256 KB): mantido
   max_nodes como teto efetivo nesse caso; ampliação de cobertura pré-alocação ao percurso
   Limbs registrada como dívida (casa com melhorias futuras de R3/scratch).
3. **Enum simbólico das famílias EDO**: OdeSolutionMethod (opção A, append-only) adotada
   conservadoramente enquanto o dono não confirma/rejeita vs sub-namespace symmath::symbolic.
