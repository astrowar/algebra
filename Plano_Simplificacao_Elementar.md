# Evolução da simplificação elementar do CAS

## 1. Objetivo e escopo

Proposta baseada no README e na arquitetura fornecidos; este documento é a
especificação original de implementação e aceção.

> **Status (2026-10-24) — implementado.** A simplificação elementar que este plano descreve está no
> código: `simplify_elementary` + a tier elementar (`src/elementary/`, com provadores de sinal e
> regras trigonométricas como `tan·cos → sin`) e os casos de aceção rodam em
> `tests/expression_elementary_tests.cpp` (SE-01…); a referência atual é a seção
> *Elementary tier (Phase 5)* em `API.md`. Retido como registro de projeto.

O objetivo é simplificar expressões que exigem uma transformação intermediária, como:

```text
tan(x)*cos(x)
→ (sin(x)/cos(x))*cos(x)
→ sin(x)
```

A transformação intermediária pode aumentar a árvore. Não se deve exigir que cada passo diminua o número de nós. Também não se deve chamar `expand()` para isso: seu contrato continua sendo distribuir produtos sobre somas.

Preservar:

- AST binário, move-only, com folhas `Number` e `Variable`.
- Contrato estritamente estrutural de `match()`.
- `Sub` como operador de primeira classe.
- Separação entre manipulação e decisão de igualdade.
- Guardas extraídos das árvores originais no equality engine.
- Gate de exatidão, orçamento compartilhado e honestidade dos certificados.
- Comportamento legado de `simplify` enquanto a migração não for explicitamente aprovada no projeto.

## 2. Aproveitar a infraestrutura existente

O sistema já possui `elementary_normalize`, regras de contexto, reescrita de tangente, identidades trigonométricas e limites de recursos. A primeira etapa é extrair esse mecanismo para reutilização, sem criar outro normalizador paralelo.

| Componente | Responsabilidade proposta |
| --- | --- |
| `simplify` | Redução local rápida e comportamento legado |
| Núcleo de reescrita elementar | Regras, condições de aplicação e passos de transformação |
| Normalizador elementar | Agendamento, iteração, estados visitados e orçamento |
| `simplify_elementary` | API de manipulação com resultado e restrições explícitas |
| `try_elementary_tier` | Consumidor do normalizador; decisão, domínio e evidência |
| `expand` | Distribuição algébrica já documentada |

Não fazer `simplify` chamar o normalizador se este já chama `simplify`: isso criaria recursão indireta e custo imprevisível. Derivadas e expansão devem continuar podendo solicitar somente redução local.

## 3. Contrato matemático e domínio

### 3.1 Dois modos de simplificação

Na primeira versão, trabalhar com semântica escalar real exata. Extensões complexas exigirão regras próprias, especialmente para potências, raízes e logaritmos.

Definir um modo da API de manipulação independente dos nomes da política de igualdade:

- `PreserveDomain`: devolver somente transformações que preservem o domínio sob o contexto. Se isso não puder ser demonstrado, manter a subexpressão.
- `OnOriginalDomain`: devolver expressão mais simples e as restrições que preservam exatamente o domínio original sob o contexto.

Em `OnOriginalDomain`, o resultado matemático é o par **expressão + restrições**, e não a expressão isolada. Para entrada `e`, saída `r` e restrição `G`, exigir, dentro do contexto:

```text
Dom(e) = Dom(r) ∩ G
e(v) = r(v) para todo v em Dom(e)
```

Uma transformação que introduz uma restrição nova que exclui pontos válidos da entrada deve ser rejeitada nos dois modos. Não basta preservar valores na interseção dos domínios.

| Entrada | Candidato | Restrição original relevante |
| --- | --- | --- |
| `tan(x)*cos(x)` | `sin(x)` | `cos(x) != 0` |
| `x/x` | `1` | `x != 0` |
| `0*(1/x)` | `0` | `x != 0` |
| `log(x)-log(x)` | `0` | `x > 0` |
| `a/(1/c)` | `a*c` | `c != 0`, além dos domínios de `a` e `c` |

Guardar restrições somente em texto ou trace não satisfaz o contrato. Elas precisam integrar o resultado e sua avaliação.

### 3.2 Não confundir com `CommonDomain`

`CommonDomain` continua sendo uma política do equality engine. `OnOriginalDomain` preserva o significado de uma entrada por meio de uma expressão restrita; não autoriza perder pontos do domínio original.

O equality engine deve continuar examinando as duas árvores originais, mesmo quando usa o normalizador compartilhado. Uma restrição carregada pelo simplificador não prova automaticamente equivalência de domínios.

### 3.3 Redução local legada e canal rigoroso

Extrair guardas antes de chamar o `simplify` legado evita perder restrições antigas, mas não torna qualquer regra legada válida. Por exemplo, uma regra indiscriminada de potência pode introduzir valores incorretos, não apenas remover singularidades.

Criar um perfil auditado de redução local para a nova API: somente regras com pré-condições conhecidas. O canal rigoroso não deve encaminhar a expressão irrestritamente ao simplificador legado. Se o domínio de uma função não registrada for desconhecido, preservar a subexpressão relevante e reportar a limitação.

O mesmo cuidado vale para `simplify(e, assumptions)`: um passe de contexto correto seguido de redução legada não auditada não garante, sozinho, o contrato forte documentado.

## 4. API proposta

Esboço conceitual, não código compilável contra a API atual:

```cpp
enum class SimplifyDomainMode { PreserveDomain, OnOriginalDomain };
enum class SimplifyStop { FixedPoint, CycleDetected, ResourceLimit,
                          UnsupportedSemantics };

struct SimplificationResult {
    Expr expression;                 // ownership conforme o tipo real do projeto
    std::vector<DomainGuard> restrictions;
    SimplifyStop stop;
    ResourceUsage usage;
    // Diagnósticos e passos opcionais; sem veredito Equal/NotEqual.
};

SimplificationResult simplify_elementary(
    Expr input, const RewriteContext& context,
    const SimplifyOptions& options);
```

`FixedPoint` significa estabilidade no conjunto configurado de regras, não simplicidade global. `ResourceLimit` devolve um resultado válido já confirmado; não devolve uma tentativa parcialmente aplicada. Falha de pré-condição de uma regra é normal e não exige um status global de erro.

`RewriteContext` pode inicialmente adaptar `EqualityContext`. Na extração definitiva, mover apenas vocabulário realmente compartilhado para um header inferior. Não criar um segundo sistema de hipóteses ou de orçamento.

Para `Real`, a versão inicial deve recusar a nova normalização algébrica com `UnsupportedSemantics`, devolvendo a entrada intacta. Isso não altera o suporte legado de `simplify` a números de máquina. Nunca converter silenciosamente `double` em racional exato.

## 5. Organização e dependências

Sugestão de divisão, ajustável aos headers existentes e ao limite de 200 linhas:

```text
rewrite_context.hpp       vocabulário mínimo e adaptadores
rewrite_types.hpp         opções, status e contratos de passos
rewrite_factors.hpp       visão temporária de produtos
rewrite_trig.hpp          regras trigonométricas
rewrite_normalize.hpp     driver e agendamento
simplify_elementary.hpp   API pública de manipulação
elementary_tier.hpp       integração com igualdade
```

Manter corpos não triviais em `src/*.cpp`, seguindo o layout híbrido atual. Headers novos não exigem entrada no CMake; fontes novas exigem.

O núcleo de reescrita não depende de `check_equality`, `try_elementary_tier` ou `proof_verify`. O equality engine injeta o mesmo orçamento da requisição. Chamadas independentes de simplificação podem construir seu próprio orçamento.

## 6. Visão temporária de fatores

Percorrer somente cadeias de `Mul` e coletar fatores em uma lista temporária. Não modificar a representação pública:

```text
((3*cos(x))*y)*tan(x)
→ [3, cos(x), y, tan(x)]
→ [3, y, sin(x)]
```

Requisitos:

1. Reconhecer fatores independentemente da associação e ordem.
2. Preservar multiplicidades; consumir somente os fatores usados pela regra.
3. Comparar os argumentos por estrutura normalizada sob semântica exata.
4. Não achatar `Div`, `Pow` ou chamadas desconhecidas como se fossem produtos.
5. Reconstruir uma árvore binária determinística.
6. Usar referências temporárias somente enquanto a árvore proprietária estiver viva; reconstruções usam clones ou movimentação controlada.

`tan(x+1)*cos(1+x)` pode ser reconhecido usando argumentos canonicalizados em cópias. Isso não muda `match()` nem dá licença para reassociar `Real`.

## 7. Regras iniciais

### 7.1 Atalhos diretos

```text
tan(u)*cos(u)       → sin(u)
tan(u)^n*cos(u)^n   → sin(u)^n    n inteiro positivo
```

O segundo caso deve começar com expoentes literais inteiros positivos e iguais. Não generalizar para expoentes simbólicos ou fracionários. Cada regra mantém a obrigação `cos(u) != 0` e os domínios de `u`.

Atalhos evitam alocação intermediária. A reescrita em quocientes continua necessária para casos que não tenham atalho.

### 7.2 Caminho por quocientes

```text
tan(u) → sin(u)/cos(u)
```

Aplicar como tentativa dirigida: reduzir o quociente antes de comparar seu custo com o original. Não converter tangentes isoladas permanentemente se o objetivo de saída prefere `tan(u)`.

Para reduzir fatores funcionais, uma extensão pode tratar chamadas como átomos opacos:

```text
S := sin(u), C := cos(u)
(S/C)*C → S
```

Isso exige adaptar ou criar um extrator interno; não presumir que o extrator polinomial atual aceita funções. Guardar uma tabela reversível de átomos, comparar estruturas em colisões de hash e preservar guardas. Não criar variáveis de usuário temporárias que possam colidir com nomes da entrada.

`S^2+C^2=1` é uma identidade adicional, não uma propriedade de funções racionais com átomos independentes.

### 7.3 Restrições de regras existentes

- `a/(1/c) → a*c`: perde a singularidade em `c=0`; carregar ou provar a restrição.
- `(a/b)*b^k → a*b^(k-1)`: começar com `k` inteiro positivo; conservar `b != 0` e os domínios internos.
- `log(a/b) → log(a)-log(b)`: exigir `a>0` e `b>0`. A razão positiva por si só não basta.
- `sqrt(a/b) → sqrt(a)/sqrt(b)`: exigir `a>=0` e `b>0` no contexto real.
- `sqrt(u^2) → abs(u)`: depende da semântica real.
- `Sub(a,b)` e `Add(a,Neg(b))` têm o mesmo domínio na semântica real escalar usual. Manter `Sub` é uma convenção estrutural; a perda de domínio vem de reduções que descartam operandos parciais.
- Ausência de `Div` não significa domínio total: `log`, `sqrt`, `tan` e funções registradas também podem ser parciais.

## 8. Agendamento, custo e terminação

Primeira versão: pipeline determinístico com tentativas limitadas, sem e-graph.

```text
validar semântica e contexto
analisar domínio da entrada original
executar redução local auditada
aplicar atalhos sobre fatores
se houver oportunidade, tentar tan → sin/cos + redução de quocientes
aplicar regras de contexto e identidades orientadas
validar obrigações do candidato
escolher candidato pelo custo
repetir enquanto houver progresso, sem revisitar estados
```

Uma tentativa é atômica: se exceder recursos antes de terminar, descartar seu estado provisório. Cobrar também o trabalho descartado.

Usar custo lexicográfico documentado, por exemplo `(nós, divisões, profundidade, chave estrutural)`. Outros pesos podem ser configurados depois. Na política padrão, uma tangente isolada deve vencer sua representação em quociente.

Comparar custos somente entre candidatos válidos no modo solicitado. A expressão com menos nós não pode vencer apagando uma obrigação.

O estado visitado inclui expressão e restrições normalizadas. Hash não basta para afirmar igualdade. No equality engine, estabilidade de chave pode encerrar a tentativa, mas uma chave coincidente não substitui a comparação estrutural final usada para provar igualdade.

Orçamento e ciclos são resultados diferentes. Limitar passos, nós por candidato, profundidade e quantidade de candidatos. Verificar limites antes de expansão/alocação potencialmente grande. Aumentar orçamento não deve tornar uma conclusão matemática falsa, mas não exigir que toda busca heurística produza sempre a mesma forma com limites diferentes.

## 9. Estratégia de testes

Todos os testes usam semântica real exata, salvo indicação. As tabelas definem aceitação após as etapas correspondentes; não afirmam que o código atual já passa.

Convenções:

- **O**: `OnOriginalDomain`; verificar expressão e domínio restrito completo.
- **P**: `PreserveDomain`; sem hipóteses adicionais, salvo coluna de contexto.
- Resultados algébricos são comparados estruturalmente após a normalização apropriada, não por texto impresso.
- Guardas podem ser redundantes; testar equivalência demonstrável ou obrigações esperadas, não ordem textual.
- Estados `FixedPoint` exigem orçamento suficiente e configuração sem ciclos deliberados.

### 9.1 Simplificação trigonométrica e fatores — 16 casos

| ID | Modo | Entrada | Resultado/obrigação |
| --- | --- | --- | --- |
| SE-01 | O | `tan(x)*cos(x)` | `sin(x)`; conservar `cos(x)!=0` |
| SE-02 | O | `cos(x)*tan(x)` | Igual a SE-01 |
| SE-03 | O | `3*cos(x)*y*tan(x)` | `3*y*sin(x)`; guarda de tangente |
| SE-04 | O | `tan(x)*(y*cos(x))` | `y*sin(x)`; guarda de tangente |
| SE-05 | O | `(y*tan(x))*cos(x)` | Igual a SE-04 |
| SE-06 | O | `tan(x+1)*cos(1+x)` | `sin(x+1)`; argumentos equivalentes por AC exata |
| SE-07 | O | `tan(x)*cos(y)` | Não cancelar fatores com argumentos diferentes |
| SE-08 | O | `tan(x)*cos(x)*cos(x)` | `sin(x)*cos(x)`; consumir um cosseno |
| SE-09 | O | `tan(x)^2*cos(x)^2` | `sin(x)^2`; conserva guarda |
| SE-10 | O | `tan(x)^3*cos(x)^3` | `sin(x)^3`; conserva guarda |
| SE-11 | O | `tan(x)^2*cos(y)^2` | Não aplicar o atalho de potências |
| SE-12 | O | `tan(x)/sin(x)` | `1/cos(x)`; conserva também `sin(x)!=0` |
| SE-13 | O | `(tan(x)*cos(x))/sin(x)` | `1`; conserva `cos(x)!=0` e `sin(x)!=0` |
| SE-14 | O | `2*tan(x)/(1+tan(x)^2)` | `sin(2*x)`; conserva domínio da entrada |
| SE-15 | O | `tan(x)` | Mantém `tan(x)` pelo custo padrão |
| SE-16 | O | `f(tan(x)*cos(x),y)` | Não trocar ordem dos argumentos; sem registro de `f`, preservar chamada e diagnosticar domínio não resolvido |

SE-14 requer a família de identidades já descrita na arquitetura, além da redução de fatores. O domínio original deve ser extraído integralmente; a implementação pode manter guardas redundantes.

### 9.2 Domínio e hipóteses — 16 casos

| ID | Modo/contexto | Entrada | Resultado/obrigação |
| --- | --- | --- | --- |
| SD-01 | P, vazio | `tan(x)*cos(x)` | Não devolver `sin(x)` irrestrito |
| SD-02 | P, hipótese expressional provada `cos(x)!=0` | `tan(x)*cos(x)` | `sin(x)` |
| SD-03 | P, `x>0` | `tan(x)*cos(x)` | Positividade de x não prova ausência de polos |
| SD-04 | O | `x/x` | `1`, restrição `x!=0` |
| SD-05 | P | `x/x` | Preservar restrição no AST original; não virar `1` |
| SD-06 | P, `x!=0` | `x/x` | `1` |
| SD-07 | O | `0*(1/x)` | `0`, restrição `x!=0` |
| SD-08 | P | `0*(1/x)` | Não apagar singularidade |
| SD-09 | O | `log(x)-log(x)` | `0`, restrição `x>0` |
| SD-10 | P | `log(x)-log(x)` | Não virar zero irrestrito |
| SD-11 | P, `x>0 && y>0` | `log(x/y)` | Regra de separação autorizada; seleção pode manter forma menor |
| SD-12 | P, `x<0 && y<0` | `log(x/y)` | Não separar em logs reais individuais |
| SD-13 | P, `x>=0 && y>0` | `sqrt(x/y)` | Regra de separação autorizada, sem perda de pontos |
| SD-14 | P, vazio | `sqrt(x/y)` | Não separar sem pré-condições |
| SD-15 | P, real exato | `sqrt(x^2)` | `abs(x)` |
| SD-16 | qualquer | contexto contraditório | Rejeitar contexto segundo contrato da API; nunca simplificar por explosão lógica |

SD-02 exige suporte a fatos sobre expressões no contexto interno. O extrator atual de strings de hipóteses só reconhece parte desse vocabulário: não presumir que `simplify(e, "cos(x)!=0")` já consiga provar esse fato. Implementar adaptador para guardas expressos ou testar diretamente o núcleo com um contexto adequado.

SD-11 e SD-13 devem testar separadamente a regra e o selecionador: o custo padrão pode preferir a forma compacta de entrada mesmo quando a separação é válida.

### 9.3 Regras negativas e semântica numérica — 10 casos

| ID | Entrada/configuração | Aceitação |
| --- | --- | --- |
| SN-01 | `tan(x)^a*cos(x)^a` | Não usar regra de expoentes inteiros |
| SN-02 | `tan(x)^(1/2)*cos(x)^(1/2)` | Não combinar por regra inteira |
| SN-03 | `tan(x)^2*cos(x)^3` | Não consumir três cossenos para duas tangentes; se reduzir, conservar fator residual |
| SN-04 | `(a/b)*b^2`, modo O | `a*b` com `b!=0` |
| SN-05 | `(a/b)*b^0`, modo P | Não cancelar b indevidamente |
| SN-06 | `a/(1/c)`, modo O | `a*c`, conservando `c!=0` |
| SN-07 | `0.5*tan(x)*cos(x)` | `UnsupportedSemantics`; entrada intacta na API inicial |
| SN-08 | `1/2*tan(x)*cos(x)`, modo O | `1/2*sin(x)` com aritmética exata |
| SN-09 | `1e100 + -1e100 + 1` | Nova API não reassocia entrada Real recusada |
| SN-10 | chamadas opacas `f(x)` e `g(x)` | Nunca colidir por nome, aridade ou hash; não introduzir identidades funcionais inventadas |

### 9.4 Orçamento, determinismo e ownership — 12 casos

| ID | Cenário | Aceitação |
| --- | --- | --- |
| SB-01 | Zero passos permitidos e entrada que exige reescrita | Resultado válido intacto, `ResourceLimit` ao tentar cobrar passo |
| SB-02 | Limite atingido após candidato válido | Devolver último melhor candidato confirmado |
| SB-03 | Limite atingido no meio de `tan → sin/cos → redução` | Descartar tentativa incompleta; cobrar recursos gastos |
| SB-04 | Candidato excederia limite de nós | Interromper antes de crescimento descontrolado |
| SB-05 | Entrada excede profundidade permitida | Preflight seguro antes de recursão, clone ou impressão |
| SB-06 | Regra reversa artificial cria ciclo em teste | `CycleDetected`, sem loop |
| SB-07 | Mesma entrada/contexto/opções repetidos | Mesma árvore, restrições e status; contadores determinísticos definidos |
| SB-08 | Normalizar resultado em ponto fixo com suas restrições | Idempotência estrutural e sem perda de guardas |
| SB-09 | Duas tentativas e dois lados no equality engine | Todos usam a mesma instância de orçamento; sem reset oculto |
| SB-10 | Colisão de hash injetada no helper | Comparação estrutural evita falso estado repetido ou falso casamento |
| SB-11 | ASan/UBSan, fatores repetidos e reconstruções | Sem use-after-free, double-free ou overflow indefinido |
| SB-12 | Trace ligado/desligado | Mesma transformação e status; truncar trace não altera resultado |

### 9.5 Integração com igualdade e regressão — 12 casos

| ID | Consulta/cenário | Aceitação |
| --- | --- | --- |
| SI-01 | `tan(x)*cos(x)` vs `sin(x)`, CommonDomain | `Equal` pela identidade; carregar guardas não provados |
| SI-02 | Mesma consulta, SameDomain, contexto vazio | Não retornar `Equal` por formas normalizadas iguais; `Unknown` é aceitável sem testemunha exata disponível |
| SI-03 | Mesma consulta, SameDomain, `cos(x)!=0` provado | `Equal`, após demonstrar equivalência de domínios no contexto |
| SI-04 | `x/x` vs `1`, SameDomain | `NotEqual` com testemunha exata `x=0` |
| SI-05 | `log(x)-log(x)` vs `0`, SameDomain | `NotEqual` com testemunha exata `x=0`, se função registrada no domínio |
| SI-06 | Certificado ElementaryRewrite ainda sem checker | `Unsupported`, nunca `Verified` por executar o normalizador novamente |
| SI-07 | Entrada Real no equality engine | Preservar gate atual; nenhum tier exato novo contorna CT-03 |
| SI-08 | `match(x+y, y+x)` sem metavariáveis | Continua falhando estruturalmente |
| SI-09 | `expand((x+y)^2)` | Continua sem expansão de potência |
| SI-10 | `canonicalize(x+x)` | Continua sem combinar para `2*x` |
| SI-11 | `canonicalize(log(x)-log(x))` | No perfil rigoroso corrigido, não apagar domínio; marcar mudança intencional de comportamento |
| SI-12 | Suites existentes de expressões, igualdade e sistemas | Preservar resultados; atualizar contagem de checks somente pela adição explícita de casos |

Não exigir testemunha racional em um polo trigonométrico como `pi/2`: ele não é uma valoração racional. Falhar em achar testemunha não prova equivalência de domínio. Não usar avaliação aproximada de seno/cosseno para produzir um veredito exato.

## 10. Exemplos de harness C++

Pseudocódigo para adaptar aos frameworks existentes, sem prometer compatibilidade binária ou nomes atuais:

```cpp
void run_simplify_elementary_tests() {
    expect_restricted_simplification(
        "SE-01", "tan(x)*cos(x)", "sin(x)",
        {"cos(x) != 0"});

    expect_preserved_domain(
        "SD-01", "tan(x)*cos(x)", empty_context());

    expect_no_rule(
        "SE-07", "tan(x)*cos(y)", RuleId::TanCosCancel);

    expect_restricted_simplification(
        "SN-08", "1/2*tan(x)*cos(x)", "1/2*sin(x)",
        {"cos(x) != 0"});

    expect_resource_stop_without_partial_commit("SB-03");
}
```

`expect_restricted_simplification` deve verificar a árvore, as restrições e a semântica do par. Não implementar esse helper apenas como `check_equality(...) == Equal`: isso pode reutilizar o mesmo bug ou retornar `Unknown` por incompletude.

Testes unitários de regras verificam pré-condições e consumo de fatores. Testes de integração verificam o resultado escolhido; uma regra válida pode não ser escolhida por custo.

Para valores racionais seguros, testar exatamente casos como `x/x` e quocientes polinomiais. Para trigonometria, usar valores simbólicos exatos suportados pelo avaliador, como zero quando a expressão estiver definida. Amostragem numérica adicional pode detectar defeitos, mas nunca substituir obrigações simbólicas nem justificar `Equal`.

## 11. Implementação incremental

1. Congelar baseline e documentar semântica: testes atuais, política de domínio da nova API e gate de Real.
2. Extrair o normalizador existente sem alterar seus consumidores; manter os testes de igualdade.
3. Auditar regras locais usadas no novo canal e registrar condições de validade.
4. Implementar visão de fatores e atalhos; passar SE-01…SE-11 e testes negativos correspondentes.
5. Implementar tentativas em quocientes e, se necessário, átomos opacos; passar SE-12…SE-15.
6. Expor expressão restrita e perfil `PreserveDomain`; passar a matriz SD.
7. Integrar orçamento, ciclos, ownership e trace; passar SB.
8. Reintegrar o equality engine e executar SI com as suites existentes.
9. Somente depois adicionar busca mais ampla por candidatos, fatoração e expansão seletiva.

Ao atualizar a documentação, corrigir as afirmações sobre domínio e terminação destacadas neste plano. A migração de regras legadas deve ser explícita, com testes de regressão que registrem a mudança.

## 12. Critérios de conclusão

- As 66 especificações de teste acima passam nas etapas correspondentes, com helpers adaptados e expectativas sem dependência de impressão.
- `tan(x)*cos(x)` chega a `sin(x)` sem chamar expansão distributiva e com domínio tratado conforme o modo.
- O caminho rápido legado continua disponível e não inicia buscas recursivas.
- O normalizador é compartilhado, sem duplicar regras ou resetar orçamento.
- Nenhuma comparação aproximada ou simples coincidência de hash produz prova exata.
- Certificados elementares permanecem `Unsupported` até existir checker independente de passos e obrigações.
- Resultados parciais por limite são válidos e explicitamente identificados.

O resultado é uma evolução incremental do mecanismo elementar existente: primeiro reutilização e contratos claros, depois reconhecimento de fatores, e por último exploração mais ampla de alternativas.
