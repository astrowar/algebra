# EDO avançado numérico — guia de testes da face declarada

Guia da família **`numeric`** no alvo ctest **`math_ode_advanced`**, que cobre a SUPERFÍCIE DECLARADA
das lacunas numéricas de EDO do `docs/roadmap_edo.txt` (§2 métodos, §5 valor de contorno, §6 eventos /
rigidez / jacobiana). Arquivos:

| Suíte (`SYM_MATH_REGISTER`) | Arquivo | Alvo ctest | Escopo |
|---|---|---|---|
| `ode_advanced_contract` | `tests/ode_advanced_contract_test.cpp` (17 grupos, 61 checks) | `math_ode_advanced` | recusa namenada das quatro faces novas + pins dos fatos EXISTENTES tocados na triagem |

Receita CMake (bloco append no fim de `CMakeLists.txt`, modelado no bloco `symmath_math_calculus`):

```cmake
target_sources(symmath PRIVATE src/numeric/ode_advanced.cpp)   # entra sem reescrever add_library central
add_executable(symmath_math_ode_advanced tests/runner_math_ode_advanced.cpp
                                          tests/ode_advanced_contract_test.cpp)
add_test(NAME math_ode_advanced COMMAND symmath_math_ode_advanced numeric)
```

Rodar isolado: `ctest -R math_ode_advanced`. Zero regressões medidas no resto da suíte (ver §Validação).

Metodologia é a de sempre (`tests/CONVENTIONS.md`): esperado derivado à mão ou medido (M1), tolerâncias
só pelas constantes canônicas do harness (M2), recusa como afirmação tipada (M3/A5 — status antes de
valor). Este lote NÃO usa epsilon em nenhum ponto: todas as comparações são estruturais entre racionais
ou sobre enums/canais.

---

## Por que esta frente existe (e por que não implementa nada)

O `docs/roadmap_edo.txt` pede, entre outras coisas: eventos/detecção de raízes, problemas de valor de
contorno, estimativa de rigidez e jacobiana automática. Três desses pedidos já tinham card e estado
declarado em `docs/BLOCKING.md` §C e `docs/TODO_old.md`:

* eventos → **EDO-002b** (+2–3 KiB EST + superfície pública nova `OdeEvent`; alias de busca EDO-R-EVT);
* contorno → **SOLV-F4b** (alias EDO-R-BVP; dependências: famílias n∈ℤ, DES-10, trig_reduce automático);
* rigidez/implícitos/BDF → **EDO-005** (≥8–12 KiB EST, HOLD sob prioridade-TAMANHO; alias EDO-R-IMPL);
* jacobiana → **ROAD-012** (BACKLOG-HOLD; pré-requisito parcial de EDO-005).

A casa tem duas regras que se cruzam aqui: (1) superfície pública não nasce sem corpo medido; (2) ausência
honesta nunca palpite — e recusa sem NOME é diagnóstico perdido (lição SHC-206/SHC-251). A entrega deste
lote é exatamente a interseção: **superfície existente e linkável, corpo ausente, recusa nomeada**. Quem
pergunta recebe `FailureKind::NotSupported` + literal de motivo; quem manda entrada malformada recebe
`FailureKind::InvalidArgument` + motivo próprio. Nenhum número é fabricado, incluindo "zero travessias",
"resíduo 0" ou "não-rígido".

Ordem de checagem é CONTRATO (documentada no cabeçalho novo): validação estrutural ANTES de capacidade.
Isso é pinável e está pinado: uma pergunta legítima nunca cai em `InvalidArgument`, e uma entrada inválida
nunca chega perto da camada de capacidade.

---

## Tabela de triagem — item do roadmap → estado real → ação

Estado conforme o vocabulário declarado em `docs/roadmap_v0.4.txt`: **JÁ-EXISTE** (implementado e
observável hoje), **DECLARADO-SEM-CORPO** (enum/tipo existe, implementação recusa), **INEXISTENTE**
(sem tipo nem função). Coluna "ação" diz o que este lote fez.

### §2 Métodos passo fixo

| Item do roadmap | Estado real (medido/grep) | Onde vive | Ação neste lote |
|---|---|---|---|
| Euler explícito (ordem 1) | INEXISTENTE como slot próprio; alcançável por composição | `OdeMethod` não temslot; RK4 clássico cobre ordem superior | nenhuma (não inventar slot: DEC-44/DEC-35 exigem corpo medido por coeficiente) |
| Heun / RK2 / RK3 / Leapfrog | INEXISTENTE | idem | nenhuma |
| Runge-Kutta 4 | **JÁ-EXISTE** | `OdeMethod::ExplicitRungeKutta` → `run_rk4` em `src/numeric/ode.cpp` | pinado no grupo `metodos_com_corpo_integram` (controle positivo) |
| Adams-Bashforth / Adams-Moulton | **JÁ-EXISTE** (PECE AB4(55,−59,37,−9)/AM4(9,19,−5,1) com bootstrap RK4) | `OdeMethod::Adams` → `run_adams` | registrada na triagem; corpo já tinha pin próprio na família solver |
| Euler implícito | DECLARADO-SEM-CORPO | slot implícito devolve ausência (NUM-03 method-honesty) | recusa pinada (`slots_stiff_recusam_com_ausencia`) |

### §2 Métodos adaptativos

| Item | Estado real | Onde vive | Ação |
|---|---|---|---|
| Dormand-Prince 5(4) | **JÁ-EXISTE** (EDO-001) | `OdeMethod::AdaptiveRungeKutta` → `run_adaptive(kDP_FAMILY)` | pinado como controle positivo |
| RKF 4(5) Fehlberg | **JÁ-EXISTE** (EDO-R-MULT / DEC-35) | `OdeMethod::RungeKuttaFehlberg45` | registrado na triagem |
| Controlador adaptativo + tolerâncias abs/rel | **JÁ-EXISTE** | `OdeOptions::abs_tol/rel_tol` (por chamada, COB-06) | usado nos pins; ausência de tolerância cai na derivada dos dígitos |
| Estimativa de erro local | **JÁ-EXISTE** para os dois adaptativos | norma escalada por componente no `.cpp` | triagem |
| Bogacki-Shampine 3(2) | **recusado POR DESIGN** (DEC-44: tabela pública medida INVÁLIDA por prova negativa) | sem slot no enum — superfície não nasce sem corpo | nenhuma; pino de não-registro implícito (enum não mudou) |

### §2 Rigidez (stiff)

| Item | Estado real | Onde vive | Ação |
|---|---|---|---|
| BDF | DECLARADO-SEM-CORPO: `OdeMethod::BDF` existe mas recusa | `ode_solve_numeric` devolve `OdeSolution{}` (NotSupported/NotConverged, sem branches) | **pino do fato real** em `slots_stiff_recusam_com_ausencia`; nada foi reaberto |
| Runge-Kutta implícito | DECLARADO-SEM-CORPO | idem (`ImplicitRungeKutta`) | pino |
| Extrapolação | DECLARADO-SEM-CORPO | idem (`Extrapolation`) | pino |
| Rosenbrock | INEXISTENTE (nem slot) | — | nenhuma API nova: sem corpo, sem surface (card EDO-005) |
| Estimativa/controle de rigidez | INEXISTENTE até este lote (nada interrogável) | — | **API criada**: `StiffnessDiagnosis` + `stiffness_diagnosis()` — recusa nomeada `stiffness_measure_not_implemented` |

### §5 Valor inicial vs valor de contorno

| Item | Estado real | Onde vive | Ação |
|---|---|---|---|
| Condições iniciais (uma por componente, âncora racional) | **JÁ-EXISTE** | `read_initial` em `ode.cpp` | triagem; condição insuficiente = estado (`NotConverged`+`InvalidArgument`) |
| Integração para frente E para trás | **JÁ-EXISTE** (`direction = ±1` pela posição da âncora) | `prepare_walk` | **pino** em `denso_output_e_marcha_para_tras` (âncora em x=1 marcha até `reached == 0`) |
| Interpolação da solução / dense output | **JÁ-EXISTE** (EDO-004, Hermite cúbica com derivadas nodais guardadas) | `interpolate`/`hermite_segment` | **pino**: rota densa ≠ corda linear no mesmo par de nós; fallback histórico continua vivo quando `derivs` é limpo |
| Eventos / detecção de raízes | INEXISTENTE | — | **API criada**: `OdeEvent`, `OdeCrossing`, `OdeEventsOutcome`, `locate_ode_events()` — recusa `no_event_detection_hook` |
| BVP — shooting | INEXISTENTE; `ode.hpp` declara contorno FORA do domínio daquele header | — | **API criada**: `BvpCondition`, `BvpProblem`, `ShootingOutcome`, `bvp_shooting()` — recusa `bvp_backend_not_implemented` |
| BVP — diferenças finitas / colocação / resíduo controlado | INEXISTENTE | — | **sem função própria**: ficam dentro da mesma ausência de `bvp_shooting` (um card = um dono; regra de `TODO_old`) |

### §6 Funcionalidades complementares

| Item | Estado real | Onde vive | Ação |
|---|---|---|---|
| Jacobiana automática | INEXISTENTE publicamente (a convenção estado→símbolo vive interna em `ode.cpp`) | — | **API criada**: `JacobianOutcome` + `ode_jacobian()` — recusa `state_back_substitution_not_implemented` |
| Detecção de singularidades durante integração | PARCIAL: parada por `StepTooSmall` com solução parcial preservada | `advance_once`/`shrink_after_pole` | registrado; sem API nova (EDO-R-AUX permanece HOLD-declarado) |
| Estimar erro / análise de estabilidade / reinício após descontinuidade / preservação de invariantes | INEXISTENTE | card agrupado EDO-R-AUX (HOLD-declaração até consumidor concreto) | nenhuma (gatilho individual ainda não aceso) |
| Registro/descritor de funções especiais por EDO, resolutores simbólicos | **JÁ-EXISTE** (EDO-006 fases .1–.6, EDO-008) | `include/symmath/solver/ode_exact.hpp` | fora deste lote (família `solver`) |

---

## APIs criadas neste lote

Tudo em `include/symmath/numeric/ode_advanced.hpp` + corpos em `src/numeric/ode_advanced.cpp`. O include
entra no guarda-chuva `symmath/symmath.hpp` como APPEND no fim (DEC-35: nada acima muda de lugar).

| Símbolo | Papel | Estado do corpo |
|---|---|---|
| `OdeAdvancedFace` + `ode_advanced_face_name()` | registro observável das quatro faces (nomes ASCII estáveis de diagnostico) | completo (é só nomes) |
| `ode_advanced_absence_reason(face)` | literais canônicos de AUSÊNCIA por face | completo (é o vocabulário de recusa) |
| `ode_advanced_available(face)` | capacidade REAL do build; hoje `false` nas quatro | honesto: reflete os cards |
| `OdeEvent` / `OdeCrossing` / `OdeEventsOutcome` / `locate_ode_events()` | eventos e cruzamentos datados ao longo da trajetória | superfície; corpo = recusa nomeada |
| `BvpCondition` / `BvpProblem` / `ShootingOutcome` / `bvp_shooting()` | problema de valor de contorno pelo laço de shooting | superfície; corpo = recusa nomeada |
| `StiffnessDiagnosis` / `stiffness_diagnosis()` | veredito de rigidez MEDIDO (escalas opcionais vazias até haver corpo) | superfície; corpo = recusa nomeada |
| `JacobianOutcome` / `ode_jacobian()` | jacobiana ∂g_i/∂y_j do campo (declara tamanho, publica zero linhas) | superfície; corpo = recusa nomeada |

Decisões de desenho registradas:

1. **Ausência TIPADA em vez de exceção.** As quatro faces devolvem struct com canal; só `interpolate`
   (pré-existente) lança. Motivo: funciona IGUAL nos dois perfis de compilação (exceções em host e trap
   embarcado) e é pinável sem depender do modo — decisão que também protege os consumidores embarcados.
2. **Nenhum campo opcional preenchido com valor plausível.** `residual`, `fastest_scale`,
   `slowest_scale`, `ratio_estimate` são `std::optional` VAZIOS: opcional vazio significa "nada medido",
   que é diferente de zero. Mesma filosofia do `trusted_value()` de `numeric/value.hpp` (não deixar o
   default virar zero mágico).
3. **Um motivo distinto por sítio.** Cinco portas de validação do BVP têm cinco literals próprios; os
   quatro motivos de capacidade são pairwise distintos e isso está pinado.
4. **Tamanho primeiro.** O lote inteiro custa declaração: nenhum coeficiente, tabela ou motor novo.
   O footprint pesado (KiB) só entra quando EDO-005/EDO-002b landarem, cada um com sua medição.

---

## Grupos do teste — esperado e por-que-do-teste

Todos os grupos estão em `tests/ode_advanced_contract_test.cpp`, registrados como
`SYM_MATH_REGISTER("ode_advanced_contract", "numeric", ...)`. Total medido: **61 checks, 0 falhas** nos
dois perfis (`SYMMATH_ALLOW_EXCEPTIONS=ON` e o padrão embarcado sem exceções).

### `nomes_das_faces`
Por quê: os nomes são CANAL DE DIAGNOSTICO (log), não texto de apresentação — trocar literal silenciosamente
mudaria o vocabulário que consumidores usam para separar as faces. Esperado: `"events"`,
`"boundary-value"`, `"stiffness-diagnosis"`, `"automatic-jacobian"` (4 checks, igualdade de string exata).

### `capacidade_zero_declarada`
Por quê: capacidade ZERO é a declaração executável da ausência (EDO-002b/SOLV-F4b/EDO-005/ROAD-012 todos
pendentes). Um flip para `true` só pode vir junto de corpo medido; este pino obriga o flip a ser
deliberado e documentado (4 checks, um por face).

### `motivos_distintos_e_nomes`
Por quê: dois sítios compartilhando literal tornariam impossível dizer, pelo diagnostico, QUAL lacuna falta
(mesma lição de SHC-206/SHC-251 — canal genérico). Esperado: os quatro literais canônicos + comparação
pairwise de desigualdade (5 checks).

### `eventos_bem_formados_recusam_por_capacidade`
Por quê: entrada legítima (evento `g(x)=x` sobre sistema harmônico em [0,7]) tem que cair em CAPACIDADE
ausente, não em culpa do chamador. Esperado: `NotSupported`, `reason == ode_advanced_absence_reason(Events)`,
`crossings` vazio, `resolved() == false`, `status == NotConverged` (5 checks — A5: canal antes de conteúdo).

### `eventos_entrada_malformada`
Por quê: as três portas de validação da face de eventos precisam de pino individual; colapsá-las em
`NotSupported` faria a fronteira mentir sobre a natureza da recusa. Esperado: lista vazia →
`InvalidArgument/"empty_event_list"`; condição nula → `"null_condition"`; `direction = 2` →
`"direction_out_of_range"` (3 checks).

### `eventos_direcoes_validas_passam_o_gate`
Por quê: `-1` e `+1` são dominios PROMETIDOS pela superfície; se o gate os barrasse, a recusa viraria
muralha falsa (classe GAP/alcance da casa). Esperado: ambos atravessam a validação e caem na mesma
ausência nomeada de capacidade (2 checks).

### `eventos_sistema_e_intervalo_invalidos`
Por quê: sem estes pinos uma futura implementação poderia publicar cruzamento sobre borda simbólica —
plausível e errado (contrato exato da casa exige racionais onde há alegação numérica). Esperado:
`system_without_unknowns`, `system_without_variable`, `non_rational_interval_bounds` (3 checks).

### `contorno_bem_posto_recusa_por_backend`
Por quê: BVP bem posto (`y'' + y = 0` como par canônico, y(0)=0, y(1)=1) precisa recusar por backend
ausente SEM fingir progresso. Esperado: `NotSupported` + motivo canônico, `integrated == false`,
`residual` opcional VAZIO, e a `OdeSolution` interna também em ausência explicita (4 checks).

### `contorno_portas_de_validacao`
Por quê: cinco portas, cinco motivos. Esperado: `missing_boundary_conditions`, `component_out_of_range`,
`null_boundary_value`, `non_rational_interval_bounds`, `system_without_unknowns` (5 checks).

### `rigidez_nao_declara_sem_medicao`
Por quê: "stiff" sem espectro é OPINIÃO. O pino fixa que nada é alegado. Esperado: `NotSupported` +
motivo canônico, três escalas opcionais vazias, `sampled_nodes == 0`, `stiff_declared == false`,
`resolved() == false` (4 checks).

### `rigidez_portas_de_validacao`
Esperado: `system_without_unknowns`, `system_without_variable`, `non_rational_interval_bounds` (3 checks).

### `jacobiana_declara_tamanho_mas_publica_nada`
Por quê: separação importante — declarar o TAMANHO de estado pedido (informação gratuita e verdadeira lida
do sistema) não é publicar cálculo. Esperado: `components == 2`, `rows` vazio, `complete() == false`,
`NotSupported` + motivo canônico, `status == NotConverged` (4 checks).

### `jacobiana_portas_de_validacao`
Esperado: sistema vazio → `system_without_unknowns`; variável nula → `system_without_variable` (2 checks).

### `slots_stiff_recusam_com_ausencia` — PIN DO FATO EXISTENTE
Por quê: o roadmap quer BDF/implícito; hoje `ode_solve_numeric` RECUSA esses slots com ausência
estruturada (NUM-03 method-honesty: rodar RK4 rotulado de BDF seria fingir integração, classe CPL-07).
Congelar esse fato impede que o crescimento das faces novas reabra a porta por acidente. Esperado para
`BDF`, `ImplicitRungeKutta` e `Extrapolation`: `failure == NotSupported`, `status == NotConverged`,
`branches` vazio (3 checks).

### `metodos_com_corpo_integram` — CONTROLE POSITIVO DA MESMA PORTA
Por quê: sem discriminador, a recusa acima poderia ser uma muralha genérica que barra tudo. Esperado:
`ExplicitRungeKutta` converge (`None`/`Converged`) alcançando `reached == 1`, e `AdaptiveRungeKutta`
converge com `abs_tol = rel_tol = 1/10⁹` declaradas por chamada (4 checks).

### `denso_output_e_marcha_para_tras` — PIN DOS FATOS JÁ ENTREGUES
Por quê: dense output (EDO-004) e integração para trás (§5 do roadmap) SÃO capacidades existentes; duas
asserções aqui custam quase nada e protegem o que funciona contra o crescimento das faces novas.
Esperado: linha `derivs` alinhada aos nós; a rota DENSE dá valor DIFERENTE da corda linear calculada pela
mesma trajetória com `derivs` limpo (comparação EXATA entre racionais, sem epsilon); sistema ancorado em
x=1 marcha para trás até `reached == 0` (5 checks). Este foi o único check que preciseu de correção durante
a escrita: o ponto amostrado caiu originalmente exatamente SOBRE um nó (grade 1/10 e x=1/2 coincidem), onde
Dense e corda convergem por construção — corrigido para x=3/20, estritamente interior a um passo, com a
pré-condição virando check próprio.

### `extrapolacao_fora_dos_nos_e_recusada` — PIN DO CONTRATO LEGADO
Por quê: fora dos nós não há extrapolacao silenciosa (contract estabelecido em `ode.hpp`). Estes pontos
LANÇAM (`reject`/`domain_error`), então passam por `EXPECT_REJECT`, que já sabe se adaptar aos dois
perfis. Esperado: ponto x=2 fora dos nós, componente 5 fora do alcance e interpolante sem nós → recusa
(3 checks; no perfil sem exceções o macro registra a limitação em vez de fingir cobertura).

---

## Validação executada (medição desta sessão)

Toolchain: MinGW-w64 UCRT x86_64 g++ via CMake "MinGW Makefiles", `-DSYMMATH_CCACHE=ON -DSYMMATH_DEV_OPT=ON`.
Build dir EXCLUSIVO desta frente: `build-odeadv/` (regra operacional de árvore compartilhada); todo ctest
rodou com `--timeout` e saída capturada em ficheiro.

1. **Baseline ANTES de qualquer mudança**: configure + build completo da árvore → `BUILD_EXIT=0`. A árvore
   estava verde quando esta frente começou (registra-se porque a zona era compartilhada com outra frente).
2. **Perfil padrão (embarcado, sem exceções)**: `symmath_math_ode_advanced` compilou warning-free;
   `61 verificações, 0 falhas`; `ctest --timeout 60 -R math_ode_advanced` → Passed (0,38 s).
3. **Perfil de diagnósticos (`-DSYMMATH_ALLOW_EXCEPTIONS=ON`)**: mesmo TU/alvo compilou warning-free e
   rodou `61 verificações, 0 falhas` — com os `EXPECT_REJECT` exercitando lançamentos REAIS nesta variante.
4. **Smoke dos alvos existentes**: `ctest --timeout 60 -E "^math_calculus$"` no `build-odeadv` →
   **11/11 Passed** (`api_tour`, `demo_solve_verify`, `demo_integral_quadrature`, `demo_limit_two_routes`,
   `demo_ode_adaptive`, `contract_core`, `physics_example`, `embedded_min`, `wolfram_recipes`,
   `quartic_oscillator`, `math_ode_advanced`). Zero regressão atribuída a este lote: nenhum arquivo
   pré-existente mudou de comportamento; as únicas edições fora dos arquivos novos foram APPEND puro em
   `CMakeLists.txt` (bloco no fim) e em `include/symmath/symmath.hpp` (include no fim).
5. **Um alvo NÃO-verde que não é desta frente — medido, não presumido**: `math_calculus`
   (`tests/calculus_pole_audit_test.cpp`) TRAVA no último cenário
   (`singularidade_removivel_nao_e_polo`, integral definida de `x²·x⁻²`) e o ctest fica sem resumo.
   Atribuição medida por isolamento: foi construída uma árvore PRISTINA de HEAD em worktree git temporária
   (sem nenhum arquivo desta frente) e o binário `symmath_math_calculus.exe` travou IDENTEMENTE ali
   (exit 124 do `timeout` na mesma posição). Ou seja: hang pré-existente da família integração
   (cards SHC-248..251 / WIP de `integ_detail.cpp`), registrado como OAD-021 e FORA do escopo desta entrega.
   A worktree temporária foi removida depois da medição (`git worktree remove --force`).

---

## Decisões pendentes para o dono

IDs novos usam o prefixo **OAD-nnn**; a faixa 001–014 já está ocupada
(`docs/BLOCKING.md`, `docs/reference/contrato_apply_at_levels_arity.md`, `docs/roadmap_v0.4.txt`), por
isso esta frente começa em 015. Nada aqui foi adjudicado: os cards existentes (EDO-002b, SOLV-F4b,
EDO-005, ROAD-012) continuam sendo os donos das lacunas — este lote só tornou a superfície interrogável.

| ID sugerido | Pergunta | Contexto |
|---|---|---|
| OAD-015 | Refinamento de cruzamento de evento: bisseção racional entre nós vizinhos (reusa `src/numeric/roots.cpp`) ou reporting apenas do nó onde o sinal trocou? | Decide a FORMA de `OdeCrossing::position` antes de EDO-002b ter corpo; escolher depois obriga repino do formato público. |
| OAD-016 | Tangência (`g(node) == 0` exatamente num nó) conta como cruzamento? | Sem resposta ratificada, uma implementação futura teria que CHUTAR — e chute é o que este projeto recusa. Impacta diretamente `OdeEventsOutcome`. |
| OAD-017 | BVP: qual backend ganha primeiro — shooting, diferenças finitas ou colocação? E a política para valores de borda IRRACIONAIS (recusa hoje via `non_rational_interval_bounds`) | `ode.hpp` declara contorno fora do domínio; a superfície nova declara a borda sem escolher método. Um owner escolha evita dois donos para a mesma lacuna. |
| OAD-018 | `stiffness_diagnosis`: critério de rigidez declarado (razão de escalas? espectro da jacobiana?) antes de EDO-005 medir | Hoje a face devolve opcionais vazios; o critério precisa existir ANTES do corpo para o pino não ter que ser reescrito. |
| OAD-021 | Hang PRÉ-EXISTENTE de `math_calculus` no cenário `singularidade_removivel_nao_e_polo` — reproduzido em árvore PRISTINA de HEAD (`git worktree`) sem nenhum arquivo desta frente | Ver §Validação item 5: atribuição medida por worktree limpo; zona é a família integração (cards SHC-248..251 / WIP `integ_detail.cpp`). Registrado aqui só para não se perder a evidência. |
| OAD-019 | Face pública de jacobiana: expor `ode_jacobian()` própria ou fundir com o açúcar `jacobian` de ROAD-012? | Duas superfícies para a mesma capacidade duplicariam manutenção sob prioridade-TAMANHO; uma fusão é decisão de forma de API (owner). |
| OAD-020 | Registrar a família `numeric` na tabela de `SYMMATH_MODULE_TEST_TARGETS` / doc de testes como alvo próprio (hoje o alvo existe e roda por `add_test`, mas a tabela canônica de `CMakeLists.txt` segue intocada por append-only) | Evita que a próxima frente duplique o padrão; decisão de infra pertence a INFRA-TEST-SPEED (owner). |

Limitações declaradas deste lote (ausência afirmada, não escondida):

* nenhuma das quatro faces integra, resolve ou estima nada — é superfície + recusa;
* `bvp_shooting` não tem sibling para diferenças finitas/colocação de propósito (um card, um dono);
* a validação de `OdeEvent::condition` é estrutural (não nulo, direcao válida) — NÃO valida que a
  expressão seja amostrável em `x` e nas componentes do sistema; essa capacidade é parte da ausência;
* o alvo novo não entra em `embedded_min` nem nos portões de módulo (nenhum deles existe mais desde a
  aposentadoria do `tools/`), e fica DEPOIS dos blocos gc-sections/LTO do perfil embarcado no ficheiro — registrado para o dono decidir se quer o alvo realocado no split de infra.