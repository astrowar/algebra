# Análise crítica dos docs de módulo (`core`, `algebra`, `solver`, `calculus`)

Objeto: os 4 documentos preservados em `sources/`, que tratam de
`src/core` (31 arquivos), `src/algebra` (17), `src/solver` (18) e
`src/calculus` (23). Método: leitura dos documentos + spot-checks
contra o código-fonte atual (citações, contagens, LOC, comportamentos).
Não há baseline git para separar autoria (agentes por módulo vs. outra
IA) — a avaliação é do texto como está.

## 1. As ideias que os documentos querem transmitir

Lidos em conjunto, os 4 docs não são um inventário de bugs; são um
argumento arquitetônico com tese única e consistente:

1. **Erro deve ser irrepresentável, não apenas detectável.**
   Prefira tipos que tornem o estado inválido impossível de construir
   (`ClosedFormRoot`, `CostVerdict`, `GateReport`, `RootSet`) a
   verificações posteriores em testes. A distinção *ocorrência vs.
   raiz distinta*, *raiz real vs. `RootOf`*, *“sem critério” vs.
   custo 0* é o fio condutor de quase todas as propostas.
2. **Uma única forma canônica, um único dono.**
   Chaves de agrupamento, dedup, normalização de radicais e
   classificação de potências não podem ser reimplementados localmente
   (`make_mul(others)`, `std::unique` sem sort, quatro guardas de
   `0^0`). O `FactorKey`/`canon_rat_*` existente deve ser o único ponto
   de verdade; cópias locais são onde os bugs moraram.
3. **Prova é relatório derivado, não flag.**
   `bool`/`publish_*` que mutam resultados escondem *qual* gate falhou.
   A proposta recorrente é um relatório de gates nomeados a partir do
   qual `residual_verified`/`ProofOrigin` sejam *derivados*, nunca
   afirmados.
4. **Estado pertence a uma tentativa, não ao laço.**
   O `tried` de `find_roots`, as constantes acumuladas em tentativas
   de publicação e os contextos de travessia devem nascer e morrer
   dentro da tentativa (RAII/escopo), porque o estado que atravessa
   uma mudança de problema é a fonte dos defeitos corrigidos.
5. **Taxonomia de falha é parte do contrato.**
   `ResourceLimit` usado para orçamento, “não provei” e “não
   suportado” destrói a informação que quem chama precisa. Recusas
   nomeadas, com o gate que falhou, são o substituto.
6. **Análise por arquivo, com evidência e alternativas.**
   Cada seção é: o que o arquivo faz → concern com `file:line` →
   proposta before/after → impactos curto/longo prazo →
   alternativas consideradas → risco/prioridade/esforço. E há um
   registro explícito de “sem proposta” (ex.: `algebra.md` § “No-proposal
   record”), em vez de preencher tudo com mudança.

## 2. O que resiste ao spot-check (confiável)

- **Citações de linha e contagens conferidas:** `complexity.cpp:20-36`
  (alias `leaf_count_cost`, `-1` sobrecarregado, `evaluate_cost` = 0),
  `equivalence.cpp:268` (`default: Equal`), `simplify.cpp:578`
  (`>= 0`), `stack_budget.hpp` (512), contagens exatas de
  `FailureKind::ResourceLimit` (ode_exact 17, ode_families 14,
  root_isolation 6), LOC dos arquivos. Os docs não são texto
  inventado sobre código não lido.
- **`complexity.cpp` é a seção exemplar:** concern real (recursão sem
  teto no próprio verificador de orçamento; payloads subcontados),
  proposta `CostVerdict`/`FootprintReport` com before/after e risco
  médio declarado (mudar `leaf_count_cost` muda resultados).
- **Disciplina de IDs entre módulos:** `algebra.md` aloca `T-18…T-23`
  justamente porque `T-13…T-17` já tinham outros significados —
  evidência de coordenação, não de geração isolada.
- **Seções de verificação** em todos os 4 docs (arquivos encontrados,
  lidos, nenhum não lido) e checklists de escopo por módulo.

## 3. Fragilidades e limites (o que NÃO é verdade ainda)

1. **Propostas são hipóteses de desenho, não fatos.**
   Os sketches before/after são plausíveis, mas nenhum foi exercitado
   contra o código. Afirmações como “`CostVerdict` preserva o
   comportamento” são promessas. Antes de implementar qualquer P0,
   é preciso um teste que falhe hoje e passe com a mudança.
2. **Colisão de IDs permanece.** 81 propostas, 44 IDs nus
   (`T-13`, `T-18`, `C-07`, `S-09`, `P-05`, `X-07` têm múltiplos
   significados — registrado em `ADDENDUM_PER_FILE.md`). Os docs
   individuais sinalizam a colisão, mas não a resolvem. Sem registry
   global, nenhuma implementação deve citar ID nu.
3. **Algumas afirmações são de leitura, não de demonstração.**
   “`estimate_footprint` subconta payloads” é verdade pelo código,
   mas nenhum teste mostra um orçamento sendo efetivamente burlado.
   Distinguir “verdade estrutural” de “bug reproduzível” é
   responsabilidade de quem implementar.
4. **Risco de over-engineering.** Vários tipos propostos
   (`CostVerdict`, `GateReport`, `PowerClass`) adicionam camadas
   sobre módulos pequenos; os próprios docs marcam esforço/risco,
   mas a decisão de *quando* um tipo compensa continua aberta.
5. **Sem baseline, sem atribuição.** Não se pode dizer se uma
   seção veio do agente por módulo ou da outra IA — e não importa
   para o veredito: a qualidade medida acima é do texto final.

## 4. Veredito

**Aceitar como análise de qualidade, não como especificação de
implementação.** Os 4 docs são um bom corpus de hipóteses
arquitetônicas com evidência. Ordem segura de uso:

1. Resolver o registry global de IDs (pré-requisito).
2. Para cada P0, confirmar com teste falhando antes de implementar.
3. Começar pelos quick wins já identificados (`T-08`, `C-04`,
   `T-09`, `T-07/S-01`) e só depois pelas mudanças estruturais
   (`T-01`/`T-02`, `OdeBasis`, cadeia de estratégias, migração de
   `ResourceLimit`).
4. Commitar `docs/architecture/` e `docs/critical-analysis/` antes
   de qualquer trabalho de implementação, para que a análise não
   fique só em disco local.
