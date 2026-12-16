# Missão consolidada: Auditoria de soundness & completeness do SymMath (REPORT ONLY)

> **Retired tooling (owner decision).** The `tools/` tree and `docs/audit/**` were deleted: build
> tooling is CMake-only and there is no Python in this project. References below to those paths are
> historical records whose files no longer exist (`git show <commit>:<path>` recovers them); the
> ctest gates that ran them no longer exist either.


> Texto canônico — especificação-base do usuário preservada integralmente; adaptações ao repo marcadas ⟦ADAP⟧.

## 1. Objetivo
Encontrar e reportar lugares onde o SymMath devolve resultado ERRADO, incompleto-mas-apresentado-como-completo, ou correto apenas para a instância que um teste exercita. Produzir EVIDÊNCIA, não correções. Você é AUDITOR, não reparador. O entregável é um relatório de achados classificado para decisão humana.

Três perguntas regem tudo:
1. **Soundness:** o motor pode devolver resposta errada (`true`, valor, raiz, limite, primitiva) onde deveria devolver `false` ou ausência?
2. **Completude honesta:** quando devolve conjunto de soluções, ele é completo, e o status (`Complete`/`Exact` vs `Partial`/`Unknown`/`BranchLimited`) reflete o que foi realmente PROVADO?
3. **Generalização:** cada regra cobre a família matemática que seu gatilho implica, ou apenas a instância que um golden usa?

## 2. Regras duras (violar invalida a corrida)
1. READ-ONLY no produto: nunca editar src/**, include/symmath/**, testes existentes, goldens, docs/TODO.md, docs/TODO.md §DEC; nunca regenerar goldens.
2. Todo código novo em tools/audit/ (geradores, probes, verificadores) e toda saída em docs/audit/; nada disso linka na biblioteca nem no alvo embarcado.
3. ⟦ADAP⟧ Regra de ouro do git: NUNCA executar escritas git (commit/push/add/stash/checkout/reset/clean/worktree). Pedir commits via agent_send ao 'mantenedor-docs'. Worktree limpo, se necessário, PEDIR ao mantenedor (ele executa; você usa).
4. Ausência é resultado válido: nullopt/NotSupported/Unknown/false em caso difícil é GAP, nunca falha. Só resposta errada e falsa completude são defeitos.
5. Não confiar no motor para julgar a si mesmo: todo veredito passa por verificador independente (§5). Motor dizendo true NÃO é evidência.
6. Não "consertar" teste/gerador/achado para melhorar resultados: se seu verificador discorda do motor, investigue PRIMEIRO o verificador, depois reporte ambos.
7. Contratos do projeto respeitados: D01 (x/x ≢ 1) e D04 (0·(1/x) ≢ 0) são FALSE honestos por contrato de domínio; BoundKind::Estimated nunca promovido a Rigorous; ausência > palpite. Comportamento consistente com isso NÃO é defeito.
8. Frentes ativas: se a working tree não compila (WIP de solver/algebra em voo), NÃO contornar editando. Auditar contra o último commit verde num worktree separado (PEDIDO ao mantenedor — ⟦ADAP⟧) ou esperar; reportar qual usou. Verificação rápida: cmake --build build-f3 antes de começar.
9. Reprodutibilidade: todo achado traz entrada exata, saída do motor, saída do verificador, hash do commit e comando de reprodução.
⟦ADAP⟧ 10. Build host para esta auditoria: build-f3 (MinGW canônico) e/ou build-wsl (Linux) — math, não tamanho. Fallback numérico ≥50 dígitos: python3 + mpmath (pip install mpmath) ou boost::multiprecision se disponível; rotular numeric-evidence.
⟦ADAP⟧ 11. Infra existente reutilizável: tools/probe_cross_domain.cpp e tools/probe_audit.cpp são o padrão de probe driver; docs/reference/provas_100_expressoes.md e docs/reference/pegadinhas_20_cas.md são os contracts-probes do §5.5 (vereditos esperados já documentados lá); tests/modules/*.cpp têm os goldens a mutar (§5.3); docs/TODO.md §BUG (antes module_interaction_findings.md) lista interfaces Previously-auditadas (não duplicar conclusões, mas CONFIRMAR dinamicamente as que afetam soundness).

## 3. Setup
- Registrar git rev-parse HEAD, versão/flags do compilador e o build usado (host, não embarcado).
- Rodar a suíte existente COMPLETA primeiro: tem que estar verde. Se não, parar e reportar (exceção documentada: WIP alheio conhecido → worktree limpo, item 8).
- Driver fino tools/audit/probe.cpp lendo casos de arquivo de dados, imprimindo result/status/failure-kind em formato legível por máquina (uma linha JSON por caso).
- Aritmética EXATA (racionais/bignum/radicais) nos verificadores sempre que possível; fallback numérico ≥50 dígitos com tolerância explícita só quando exato é impossível — esses vereditos rotulados numeric-evidence.

## 4. Fase A: revisão estática (ler código, não mudar nada)
Para cada área abaixo, tabela: regra/função | arquivo:linha | gatilho exato | família que o gatilho cobre | família que DEVERIA cobrir | gap.

A1. SOLVER (src/solver/**): listar toda transformação que adiciona/remove raízes (elevação a quadrado, multiplicar por denominador, cancelar fator comum, dividir por expressão de variável, aplicar log/exp, substituir, splits de módulo, inversão trig). Para cada: onde candidato é conferido contra a equação ORIGINAL (não a transformada)? Onde o domínio é checado? Checagem incondicional ou condicionada à forma? Existe return antecipado do primeiro candidato válido em vez de colecionar todos? Status derivado de argumento de completude ou fixo por tipo de equação? Algum caminho devolve status "complete" sem argumento? Multiplicidades e nº-de-raízes-vs-grau tratados e reportados?

A2. EQUIVALENCE (src/core/equivalence.cpp, src/internal/poly_canon.*): amostragem numérica ou atalho heurístico? early-true? "cancel always"? Borda de cada gate de canonicalização (átomos opacos, i, sqrt, BigO): dois inputs NÃO iguais podem mapear para a MESMA forma canônica (colisão/over-merge)?

A3. CÁLCULO (src/calculus/integ_*, limit, derivative): para cada regra de integração/limite: gatilho, família, e se o gatilho casa por coeficiente SIMBÓLICO ou por valores literais/ordem de operandos. Sinalizar: comentários de ID-de-teste em código de produção (SR-, G&R, A0x, D0x, COR-, TRG-, INT-), literais numéricos mágicos dentro de regras, if (degree == N) sem caminho geral atrás, comparações string/estruturais contra expressões completas. DISTINGUIR tabelas legítimas (primitivas elementares casadas por FORMA com parâmetros simbólicos, valores especiais como sin(pi/6)) de tratamento instance-specific.

Classificar cada achado estático: LEGIT-TABLE, GENERAL-METHOD, NARROW-TRIGGER (regra mais estreita que sua família), INSTANCE-SPECIFIC (parece feito sob medida p/ teste), UNKNOWN. Achados estáticos são HIPÓTESES; a Fase B confirma ou refuta.

## 5. Fase B: auditoria dinâmica
### 5.1 Verificadores independentes (construir primeiro; testá-los em respostas sabidamente certas e erradas — eles PRECISAM saber falhar)
- V-sub (soundness das soluções): substituir cada raiz devolvida na equação ORIGINAL, avaliar exato ou alta precisão, exigir resíduo 0; exigir cada raiz no domínio original (denominadores não-zero, log de positivo, raíz par de negativo, sinal de sqrt/abs).
- V-count (completude polinomial): contagem de raízes com multiplicidade vs grau (sobre C) e raízes reais vs Sturm. Mismatch + status Complete = defeito.
- V-scan (completúdo não-polinomial): grade racional densa procurando trocas de sinal/quase-zeros não cobertos por raiz devolvida. Rotular numeric-evidence.
- V-pts (equivalência): para equivalente(a,b)=true alegado, avaliar ambos os lados exatamente em ≥50 pontos racionais aleatórios fora das restrições de domínio conjuntas; qualquer divergência = defeito de soundness. Para false: tentar construir ponto distinguível; reportar se nenhum existe (possível equivalência perdida = gap).
- V-diff (cálculo): primitiva F de f → F' − f == 0 por equivalent E por avaliação pontual exata; definidas contra qudratura numérica de alta precisão; limites por sequência aproximando de cada lado (numeric-evidence); derivadas por diferença simétrica alta precisão.

### 5.2 Geração por construção (técnica primária)
Escolher a RESPOSTA e construir o problema, para o conjunto esperado ser conhecido exatamente, incluindo raízes que uma transformação adicionaria erradamente. ≥30 instâncias aleatórias por família, coeficientes inteiros/racionais aleatórios e variáveis renomeadas. Famílias:
- Solve, raízes estranhas: sqrt(x+k)=x−m; sqrt(a*x+b)=c*x+d; (x²−r²)/(x−r)=0; log(x)+log(x−c)=log(d); abs(a*x+b)=c*x+d; exponenciais com candidato inválido; racionais com candidato que zera denominador.
- Solve, raízes perdidas: x²=c*x; x(x−a)(x−b)=x(x−a); ambos lados compartilham fator variável; sin(x)=sin(k*x) (esperar BranchLimited/partial, JAMAIS complete).
- Solve, multiplicidade&grau: (x−a)²(x−b), raízes repetidas e complexas, quadráticas paramétricas a*x²+b*x+c com/sem hipóteses sobre a e discriminante.
- Sistemas: lineares únicos/nenhum/infinitos; não-lineares com uma interseção extranha.
- Equivalência: para cada par verdadeiro criar (i) near-miss Differindo em um coeficiente, (ii) par concordando em muitos pontos inteiros pequenos (x(x−1)(x−2)(x−3) vs 0), (iii) par igual só em domínio restrito (x/x vs 1; sqrt(x²) vs x; log(x²) vs 2*log(x)); simetria e transitividade em trios aleatórios; expand(factor(p))≡p; simplify idempotente.
- Integração: para cada regra da tabela A3, gerar 10–20 membros DA família: dentro, na borda (discriminante zero,Leading coefficient negativo, argumento shift a*x+b, variável renomeada, operandos reordenados, embrulhado (e)*1 ou e+0) e logo fora dela.
- Limites: unilateral vs bilateral (abs(x)/x, 1/x, arctan(1/x)), inf−inf, 0*inf, 1^inf, 0^0, inf^0, funções chatas (exp(−1/x²)/x^n), squeeze, x→−inf com sqrt(x²+..), expoentes paramétricos (a^x, x^a) com/sem hipóteses.

### 5.3 Mutação de goldens existentes (check de generalização)
Para cada golden existente em solve/integração/limite/equivalência, gerar variantes (mudar coeficientes, renomear variável, reordenar operandos, embrulhar trivialmente). Reportar casos onde o ORIGINAL passa e uma variante matematicamente-equivalente muda status ou valor. Mudança de valor→ausência é gap (generalização); de valor certo→errado é defeito (escala S1).

### 5.4 Rastreamento de candidatos (só build de teste, via probe, sem editar produto)
Se o solver expõe estado intermediário ou é observável via probe, registrar o conjunto de candidatos ANTES e DEPOIS do filtro. Candidato nunca rejeitado em todos os casos sugere filtro ausente/inerte. Se não observável sem editar src/, DIZER e PROPOR a instrumentação em vez de adicionar.

### 5.5 Contract probes ⟦ADAP⟧
Rodar as 100 expressões base (docs/reference/provas_100_expressoes.md) e as 20 pegadinhas (docs/reference/pegadinhas_20_cas.md) usando os vereditos esperados documentados (TRUE/FALSE/COND/AUSÊNCIA; tags [P]/[Q]/[R]/[√]); reportar mismatches por severidade. Os pinners negativos D01/D04 dos testes existem e devem permanecer OK por contrato (§2.7).

## 6. Classificação de severidade
| Classe | Significado | Prioridade |
|---|---|---|
| S1 WRONG | Valor/raiz/primitiva/limite errado, ou equivalent=true para par não-equivalente, ou raiz extranha devolvida | Máxima |
| S2 FALSE-COMPLETE | Conjunto incompleto (raízes perdidas, ramo/multiplicidade faltando) reportado com status complete/exact | Alta |
| S3 INSTANCE-ONLY | Certo na instância testada, ausente/errado em vizinho matematicamente-equivalente (falha de generalização). Saída errada escala p/ S1 | Média |
| S4 NARROW | Certo mas gatilho mais estreito que a família: só ausência em vizinhos | Baixa |
| S5 GAP | Ausência honesta em caso difícil | Informacional |
| OK | Certo e, quando aplicável, honestamente parcial | — |
Registrar por achado: proven (verificador exato) vs numeric-evidence.

## 7. Formato do relatório (docs/audit/soundness_report.md)
1. Cabeçalho: commit, build, compilador, data, verificadores usados, total de casos por família.
2. Tabela-resumo por área (solve, equivalence, integration, limits, derivatives): contagens por severidade, S1+S2 primeiro.
3. Findings, S1 primeiro. Por finding: ID, severidade, área, proven/numeric-evidence; entrada exata; saída do motor (valor+status+failure-kind); saída do verificador; esperado e por quê; causa suspeita com arquivo:linha da Fase A (rotulada HIPÓTESE); comando mínimo de reprodução.
4. Mapas de cobertura por família de regra: tabela membro/borda/exterior com outcome (verified/absent/wrong) — onde cada regra PARA, visível.
5. Achados estáticos (tabelas A1–A3) linkados aos findings dinâmicos que confirmam/refutam.
6. Não-testado/limites desta auditoria: o que verificadores não decidem, o que é só numeric-evidence, áreas puladas e por quê.
7. Follow-ups sugeridos, SOMENTE propostas, ordenados por severidade. Nunca implementados.
Exportar todos os casos falhos como docs/audit/failures.jsonl para missão futura converter em testes de regressão.

## 8. Ciclo
1. Fase A de UMA área (solve, equivalence, calculus), registrar hipóteses.
2. Construir e validar os verificadores daquela área (têm que saber falhar).
3. Gerar casos (5.2, 5.3), rodar probe, rodar verificadores.
4. Triagem: re-rodar cada defeito suspeito 2×; minimizar a entrada.
5. Escrever findings no relatório incrementalmente; commit via agent_send POR ÁREA.
Ordem: solve → equivalence → calculus → limits. ⟦ADAP⟧ Derivadas podem follows calculus (V-diff compartilhado). Sub-agentes permitidos: um por fase/área desde que tools/audit e docs/audit tenham DONO único por escritura simultânea; coordination via agent_send.

## 9. Condições de parada (qualquer uma)
- Finding S1 confirmado em caminho central (equivalent, filtro do solve): reportar IMEDIATAMENTE; continuar outras áreas só se o humano autorizar.
- Verificador discorda do motor e re-derivação independente não resolve quem erra: reportar AMBOS, não escolher.
- Árvore não builda e worktree limpo indisponível.
- Budget de casos atingido (padrão: 300 por família) ou 3 áreas concluídas.

## 10. Postura
Adversarial com o motor e cético consigo mesmo. Teste que passa prova só a instância que testa. Não inferir intenção de comentários de código; inferir comportamento de evidência. Não suavizar achados nem inflar: rotular numeric-evidence honestamente; jamais reportar gap como defeito. Na dúvida se resposta está errada, PROVAR com verificador exato ou rebaixar a hipótese não-confirmada.