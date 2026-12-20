# Expression Matcher — especificação de testes, fuzzing e mutation testing

## Propósito e escopo

Construir primeiro uma suíte capaz de detectar defeitos reais de um
expression matcher e de um unificador simbólico, antes de otimizar ou
reescrever a implementação do CAS. Esta especificação é direcionada ao
projeto SymMath/CAS embarcado, cuja ROM é restrita (cerca de 1 MB).
O código de referência, os geradores, os oráculos, os mutantes e a
instrumentação pesada devem ficar no host. O firmware de produção não
deve depender deles.

**Fuzzing** aqui significa geração e mutação automatizada de entradas,
não fuzzy matching aproximado. O matcher trabalha com termos e
restrições simbólicas exatas. A meta é detectar tanto falsos positivos
(soundness violada) quanto falsos negativos (completude violada dentro
do subconjunto e dos limites prometidos), bindings errados, erros de
estado, divergências entre builds e falhas de recursos.

A suíte deve ser independente do algoritmo escolhido para implementar
o matcher. Não exigir que a implementação de produção siga o algoritmo
lento usado pelo oráculo.

### Entregáveis sugeridos

Nomes ilustrativos; adaptar à estrutura real do repositório:

```text
tests/
  matcher/
    contracts.md
    regression_cases.jsonl
    corpus/
    oracle/
      reference_ast.py
      reference_match.py
      reference_unify.py
    generators/
      grammar.py
      mutations.py
    matcher_harness.cpp
    resource_tests.cpp
tools/
  mutation_match.py
  fuzz_match.py
  minimize_match_case.py
  compare_match_results.py
```

A infraestrutura deve produzir fixtures portáveis, resultados por caso
e reproduções mínimas. Não incluir esses módulos no binário embarcado.

## 1. Auditoria do harness existente

Baseada no código mutation_match_harness.cpp apresentado pelo autor; a
implementação de internal/pattern_match.hpp, o script Python e a build
não foram inspecionados. Os contratos abaixo precisam ser confirmados
ou explicitamente definidos antes de classificar resultados.

| Prioridade | Problema | Risco / ação |
|---|---|---|
| P0 | Soundness usa unify_expressions para validar sua própria saída | Oráculo circular; substituir por comparador estrutural independente |
| P0 | match_pattern só testa se a expressão instanciada volta a casar | Um binding errado ainda pode produzir expressão que casa; comparar com o sujeito original |
| P0 | Poucos positivos construídos; verificações condicionais | Matcher quase sempre falso pode passar muitos testes |
| P0 | Teste "Var inconsistente" usa symbol("b"), não metavariável | Não testa consistência de binding |
| P0 | Occurs-check repete apenas u contra u+1 | Não detecta ciclos indiretos, cadeias de bindings e referências aninhadas |
| P0 | Falta teste de rollback de bindings em busca AC | Falhas podem contaminar tentativas e chamadas posteriores |
| P1 | gen_leaf chama gen_expr(0) para Lambda | Recursão não respeita profundidade; corpo raramente referencia t |
| P1 | Chamadas de gen_expr e pick no mesmo conjunto de argumentos C++ | Ordem de avaliação pode alterar sequência aleatória entre compiladores |
| P1 | Seed zero do Xorshift fica no estado zero | Geração degenerada; validar/remapear seed |
| P1 | Racional 1/2 contra 1*2^(-1) tratado como negativo absoluto | Depende da política de canonicalização dos construtores |
| P1 | Teto de 4 operandos e fallback de 8 no unificador AC | Limitação de capacidade, não incompatibilidade matemática |
| P1 | equivalent como oráculo de rewrite e canonical_unify | Pode compartilhar matcher/simplificador e mascarar defeitos |
| P1 | rewrite_first só é verificado se retornar resultado | Falsos negativos não detectados em regras que deveriam disparar |
| P1 | gen_expr pode gerar 0^(-1), log(0), tan(pi/2) etc. | Separar testes estruturais, semânticos válidos e de domínio inválido |
| P1 | Mensagem de erro genérica, poucos dados para reprodução | Serializar AST, padrão, seed, estado, bindings e expectativas |
| P2 | g_pass/g_fail são totais agregados | Não sabem quantos testes de cada propriedade foram realmente ativados |
| P2 | Testes negativos fixos são úteis, mas insuficientes | Adicionar famílias parametrizadas e negativos quase iguais aos positivos |
| P2 | strtoull/strtoll sem validação de conversão | Entrada inválida, negativa ou overflow pode produzir execução vazia ou degenerada |
| P2 | Contadores int e estado global | Preferir uint64_t checado; PRNG local por caso/worker |

Conservar testes regressivos úteis já existentes: funções distintas,
símbolos rígidos diferentes, constantes distintas, expoentes diferentes,
identidade customizada, argumentos inconsistentes, Lambda com corpos
diferentes, variável repetida e teto histórico. Reclassificar as
expectativas dependentes de domínio/canonicalização/capacidade.

## 2. Definir o contrato antes de gerar milhares de casos

Testar exatamente a modalidade exposta pelo CAS. Os termos "match",
"unify", "equivalent" e "canonical" não são sinônimos.

### 2.1 Operações

| Operação | Entrada e comportamento esperado |
|---|---|
| estrutural | igualdade de árvore, tipos, valores, identidades, ordem e aridade |
| AC equality | igualdade sob associatividade/comutatividade apenas dos operadores marcados AC; multiplicidades preservadas |
| match_pattern(P,E) | somente metavariáveis de P são substituíveis; E é rígida no universo de metavariáveis |
| unify(T1,T2) | metavariáveis explícitas dos dois lados são substituíveis; símbolos rígidos não |
| unify_expressions(E1,E2) | confirmar se lift cria apenas termos rígidos; se sim, testar igualdade estrutural/AC, não afirmar que testa substituições |
| instantiate(P,B) | substituição com tipos e identidade preservados; regras de escopo explícitas |
| unify_canonical(E1,E2) | unificação após transformação canonicalizante documentada |
| rewrite_first(P,R,E) | localizar uma ocorrência válida de P, instanciar R e reconstruir E no local determinado pelo contrato |
| equivalent(E1,E2) | equivalência semântica ou heurística, conforme contrato existente; não usar como oráculo universal |

Exemplo: symbol("u") é um símbolo rígido, enquanto TermPattern::var("u")
é metavariável. Mesmo nome exibido não implica mesma categoria.
Usar IDs estáveis e categorias distintas no formato de fixtures.

Unificação comum: procurar uma substituição finita S tal que
apply(S,T1) = apply(S,T2) sob a igualdade escolhida. A substituição deve
ser aplicada transitivamente (u->v, v->x implica u->x) e não conter
ciclos, exceto identidades triviais que não representam bindings
efetivamente cíclicos. Não exigir que toda saída seja uma MGU se a API
só promete uma solução. Para unificação sintática de primeira ordem,
se promete MGU, testar generalidade; em AC pode haver múltiplas
soluções ou unificadores não comparáveis por generalidade.

### 2.2 Modos de matching AC

Esta decisão muda drasticamente o conjunto de resultados esperados.
Configurar explicitamente por operação e operador.

| Modo | Semântica |
|---|---|
| ordered | filhos posicionais; sem permutação ou achatamento |
| C | permutar filhos de operador comutativo; manter níveis de associação |
| AC-atom | achatar/permuta Add/Mul, mas cada filho do padrão consome exatamente um operando achatado |
| AC-group | metavariável imediatamente sob operador AC pode consumir multiconjunto não vazio de operandos |
| ACU-group | AC-group mais unidade: conjunto vazio permitido para metavariável; Add->0, Mul->1, quando contrato autorizar |
| partial AC | permite match de subconjunto do multiconjunto do sujeito; retorna também consumo/contexto restante |
| associative-only | associação sem comutatividade (ex. concatenação/matrizes ordenadas) |

Não assumir suporte a todos os modos. Começar pelo que o matcher
realmente promete. Para AC-group, a captura agrupada precisa ser
recombinada pelo operador do nó: [a,b] em Add vira Add(a,b), não
uma lista genérica. Para ACU, unidades e colapso de nós precisam de
um modelo separado (completude pode depender desse modelo).

Exemplo:

```text
P = Add(u,v)
E = Add(a,b,c)
AC-atom: NO_MATCH (se exige match completo)
AC-group: MATCH, p.ex. u=a, v=Add(b,c)
partial AC-atom: MATCH, mas deve preservar operando não consumido
```

Operadores como Pow, função customizada comum, Lambda e multiplicação
não comutativa não devem herdar AC por padrão. Para matrizes, confirmar
se o CAS é capaz de distinguir o domínio antes de aplicar regras de
comutatividade a Mul.

### 2.3 Matriz de capacidades

Cada execução deve declarar capacidades, não inferi-las de um falso.

```json
{
  "structural": true,
  "ac_atom": true,
  "ac_group": false,
  "ac_unit": false,
  "partial_ac": false,
  "custom_function_identity": true,
  "alpha_equivalence": false,
  "unify_first_order": true,
  "unify_general_ac": false,
  "rewrite_under_binder": false,
  "max_pattern_arity": 4,
  "max_ac_arity": 8
}
```

Os valores são exemplo (os tetos vieram dos comentários do harness,
e não foram verificados). Uma ampliação de capacidade é melhoria;
não deve obrigar a manter falsos negativos de antigos tetos.
Registrar versão e configuração. Testes fora da capacidade não podem
contar como PASS matemático.

### 2.4 Status

```text
MATCH / UNIFIED       # sucesso; requer testemunho válido
NO_MATCH / NO_UNIFIER # insucesso conclusivo dentro do modo suportado
UNSUPPORTED          # estrutura ou semântica não implementada
RESOURCE_LIMIT       # orçamento interno ultrapassado
INVALID_INPUT        # estrutura impossível/entrada inválida
CANCELLED            # interrupção deliberada
INTERNAL_ERROR       # bug inesperado
```

Se a API pública retorna bool, manter adaptador compatível. Para o
runner, false só pode ser interpretado como NO_MATCH conclusivo quando
o teste está dentro dos limites e da capacidade certificada, ou quando
há código de diagnóstico interno. Não confundir NO_MATCH com timeout.
Nunca retornar sucesso parcial como se fosse solução completa.

## 3. Oráculos independentes

Uma expressão numericamente igual em alguns pontos não é prova de
equivalência, e a própria implementação testada não pode servir de
oráculo exclusivo.

### 3.1 AST de referência e serialização

Criar representação simples independente das classes de produção:

```text
Number(numerator, denominator)  # racional normalizado, denom > 0
Symbol(identity, display_name)
Constant(identity)
Variable(identity, namespace)   # metavariável, não símbolo comum
Add(children)
Mul(children)
Pow(base, exponent)
BuiltinFunction(kind, ordered_args)
CustomFunction(identity, ordered_args)
Lambda(bound_identities, body)
```

Não serializar somente format(expr), porque nomes exibidos podem
colidir, parenteses podem desaparecer e identidades internas podem
não ser representadas. Usar AST JSON com tags, IDs estáveis da fixture,
racionais como strings exatas, lista de argumentos e escopo. O
adaptador da produção converte entre ambos. Se construtores do CAS
simplificam automaticamente, registrar a AST realmente materializada
e não exigir comportamento sobre uma AST que não foi construída.
Para testar ordem/associação sem canonicalização, usar um construtor
raw de teste quando disponível; senão marcar cobertura indisponível.

### 3.2 Comparador estrutural AC de referência

- Identificar tag de cada nó; comparar valor racional normalizado,
  identidades de constantes/símbolos/funções e aridade.
- Para Add/Mul **marcados AC**, achatar filhos com o mesmo operador.
- Canonicalizar cada filho independentemente e ordenar suas chaves
  estruturais totais. Preservar multiplicidade (multiset, não set).
- Para demais operadores, preservar argumentos e direção.
- Para Lambda, escolher modo nominal (IDs) ou alfa (índices de
  de Bruijn / posição lexical do binder), sem converter símbolo livre
  em ligado. Comparar aridade dos parâmetros.
- Não fazer distribuição, cancelamento, trigonometria, avaliação
  numérica, simplificação de potência ou remoção de unidades, salvo
  propriedades explicitamente adicionadas ao modelo.
- Não chamar unify, match_pattern, rewrite, equivalent ou simplify
  de produção. Comparar estrutura, não hash único: hashes podem colidir.
- Testar o oráculo com casos negativos conhecidos, incluindo tags
  iguais com payload distinto, free/bound, duplicatas, expoente e
  ordem de argumentos.

Em modo sintático, Add(a,0) pode ser diferente de a. Em modo ACU,
unidade é outra propriedade. Não deslocar silenciosamente o oráculo
entre os modos.

### 3.3 Oráculo exaustivo de matching AC pequeno

Não é necessário implementar um matcher rápido de referência.
Para poucos operandos, enumerar todos os alinhamentos ou partições
possíveis e fazer backtracking. É mais simples e deliberadamente
diferente da produção.

```text
reference_match(P,E,B):
    if P is Var:
        if P in B: return AC_equal(B[P],E)
        return B plus binding P=E
    if P and E have different incompatible tags: fail
    if P is rigid leaf: compare exact identity/value
    if P is ordered node:
        require equal identity and arity
        recursively match each child, propagating alternatives
    if P is AC:
        flatten both nodes
        enumerate all choices of remaining subject operands
        for each pattern child:
            AC-atom: choose exactly 1 remaining operand
            AC-group: Var child may choose every nonempty subset
            validate recursively against the chosen operand/group
            use copy/immutable bindings for each branch
        accept only if all operands consumed (full match)
```

Não eliminar duplicatas do sujeito. É possível deduplicar escolhas
semanticamente equivalentes para economizar tempo, mas não cortar
alternativas arbitrariamente. Para um orçamento de busca ultrapassado,
retornar UNKNOWN no oráculo e não NO_MATCH. Para aridade pequena,
enumerar os bindings válidos e comparar com a saída de produção.
Não exigir a mesma primeira solução salvo ordem documentada.

Para ACU e partial AC, implementar modos de referência separados,
com testemunho de unidade/operandos consumidos. Quando o modo de
referência não suporta a feature, não fazer alegação de completude.

### 3.4 Oráculo sintático de unificação

Para termos de primeira ordem sem AC, implementar algoritmo de
equações pendentes, sem depender de tipos de produção:

```text
S = {}
pending = [(T1,T2)]
while pending not empty:
    a,b = resolve_through_substitution(pending.pop(),S)
    if structural_equal(a,b): continue
    if b is Var and a is not Var: swap(a,b)
    if a is Var:
        if occurs(a,b,S): NO_UNIFIER
        add binding a->b
        compose binding into the old substitution (or resolve lazily)
    else if a and b have same rigid head and arity:
        append pairs of corresponding children
    else:
        NO_UNIFIER
return S
```

Teste independente: aplicar S transitivamente aos dois termos e
verificar igualdade estrutural; detectar ciclos e variáveis do
namespace errado. Para uma implementação que promete MGU, verificar
que a substituição retornada é tão geral quanto a do oráculo, modulo
renomeação de metavariáveis livres — não exigir mesma orientação
u->v versus v->u. Teste mais forte de generalidade pode verificar
fatoração por matching unilateral entre as tuplas de imagens de
todas as variáveis originais. Isso deve ser feito no oráculo, não no
unificador de produção.

**Unificação AC geral NÃO é igual a matching AC.** Um oráculo que
enumera apenas partições de um sujeito rígido não é completo para
dois termos que possuem metavariáveis. Para AC geral:

- testar soundness de todo sucesso;
- testar casos positivos construídos por uma substituição testemunha
  finita e conhecida;
- testar negativos cujo conflito rígido seja demonstrável;
- usar busca limitada por substituições para descobrir testemunhas,
  nunca para proclamar ausência global de unificador;
- não declarar completude de AC geral se apenas foram testados
  fragmentos limitados ou dimensões pequenas.

### 3.5 Oráculo de reescrita

Para regra P -> R e entrada E, enumerar ocorrências válidas (no nó,
em subárvores e, se suportado, subconjuntos AC), calcular bindings
com o oráculo independente e reconstruir um resultado esperado pela
substituição de R. Se "first" tem ordem de visita documentada,
comparar com a primeira ocorrência; caso contrário, verificar que
o resultado pertence ao conjunto de reescritas válidas e modifica
somente o contexto autorizado.

Não afirmar equivalência matemática de regras arbitrárias:
f(u)->g(u) serve para testar o mecanismo de substituição e localização,
não é uma identidade matemática. Para regra identidade P->P, exigir
igualdade estrutural/AC conforme modo e contexto. Para regras
matemáticas conhecidas, usar resultados esperados explícitos,
pré-condições de domínio e avaliação independente como teste
adicional (nunca como prova).

### 3.6 Validação dos próprios oráculos

Antes de confiar nos resultados de fuzzing, executar negativos:

```text
AC_equal(Add(a,a,b), Add(a,b,b))     -> false
AC_equal(Add(a,b), Add(b,a))         -> true no modo AC
AC_equal(f(a,b), f(b,a))             -> false
AC_equal(f(a), g(a))                -> false
AC_equal(Pow(a,2), Pow(a,3))         -> false
match(f(u), f(10)) com binding u=20 -> rejeitar testemunho
unify(u,f(u))                       -> false (termos finitos)
```

Injetar mutações nos próprios adaptadores (dropar um filho, converter
símbolo em Var, colidir uma identidade, trocar um racional) e verificar
se a suíte identifica o erro. Um oráculo independente ainda pode ter
bugs; usar exemplos manuais, enumeração pequena e comparação de
propriedades entre implementações simples.

## 4. Propriedades necessárias do matcher

### P01 — Soundness de matching (prioridade máxima)

```cpp
PatternBindings bindings;
if (match_pattern(pat, expr, bindings)) {
    // Usar instanciação independente no teste da produção:
    auto ref = reference_instantiate(serialize(pat), serialize(bindings));
    assert(ref.has_value());
    assert(reference_ac_equal(*ref, serialize(expr)));
}
```

A chamada à produção instantiate pode ser testada separadamente:
comparar sua AST com reference_instantiate usando os MESMOS bindings.
Nunca provar correção re-casando somente o padrão com o resultado
instanciado; isso aprovava u=20 para f(u) vs f(10).

Em matching parcial, validar o subconjunto consumido e reconstruir
toda a expressão por multiconjunto/contexto. Em ACU, comparar
normalização de unidade conforme contrato.

### P02 — Completude no fragmento prometido

Para cada caso POSITIVO construído com testemunho independente:
match deve retornar MATCH. Para cada caso pequeno consultável pelo
oráculo: resultado conclusivo de produção concorda com o oráculo.

Não deduzir NO_MATCH de uma busca do oráculo interrompida.
Se existem múltiplas soluções, qualquer binding válido pode ser
aceitável; apenas comparar bindings exatos quando a solução é única
ou quando a ordem é parte do contrato.

### P03 — Consistência de bindings repetidos

Todas as ocorrências de Var(u) no mesmo escopo precisam representar
a mesma instância sob a igualdade prometida. Namespaces e tipos devem
ser preservados. Testar repetição entre operadores, funções, potências,
argumentos e subárvores não adjacentes.

### P04 — Soundness de unificação

```text
success = unify(T1,T2,U)
if success:
    assert all binding keys are permitted Vars
    assert no cycles in U
    L = independent_apply_transitive(T1,U)
    R = independent_apply_transitive(T2,U)
    assert reference_equal(L,R,mode)
```

Não chamar unify_expressions novamente para verificar L e R. Testar
unificação em Term explicitamente com metavariáveis dos dois lados;
lift(expr) com todos os símbolos rígidos não exercita bindings.

### P05 — Identidade e simetria

unify(t,t) deve ter sucesso (sem ciclos). Para unificação bilateral,
existência de solução é simétrica dentro do fragmento e do orçamento
conclusivo; não exigir substituição idêntica e não comparar falha de
recurso como se fosse NO_UNIFIER. Matching unilateral NÃO é simétrico.

### P06 — Occurs-check e substituição composta

u=u é sucesso trivial; u=f(u) é falha. Verificar ciclo indireto após
u->v e v->f(u), referências profundas, função customizada, potência
e combinações com bindings existentes. Aplicar substituição
transitivamente, normalizar aliases e rejeitar ciclo não trivial.
Não usar o mesmo teste fixo a cada iteração como se fosse nova cobertura.

### P07 — Rollback e isolamento

Testar backtracking que obriga desfazer binding. Caso a API aceite
bindings iniciais, verificar que uma falha deixa a entrada consistente,
de acordo com seu contrato (transação atômica ou estado explicitamente
descartável). Reexecutar positivo conhecido após falha, timeout e
múltiplas tentativas. Comparar com execução em objeto novo.

Se a API não promete rollback após falha pública, preservar segurança
interna dos ramos continua obrigatório: o matcher não pode deixar um
binding residual influenciar outra alternativa.

### P08 — Invariância por permutação/associação

Somente operadores AC. Gerar diferentes permutações e parentizações
do mesmo multiconjunto; resposta booleana idêntica e bindings válidos.
Testar que permutar argumentos de função ordenada não é AC.
Para ordenação já normalizada nos construtores, testar também o
matcher de baixo nível quando possível, sem confundir sucesso da
canonicalização com cobertura do backtracking.

### P09 — Equivalência alfa e escopo

Se suportado, renomeação consistente de binder preserva equivalência;
renomeação de variável livre não é alfa-equivalência. Testar sombra,
binders múltiplos e substituição evitando captura. Se matcher trata
Lambda nominalmente, testar esse modo, manter alfa como feature
opcional. Não normalizar identificadores livres somente pelo nome.

### P10 — Canonicalização explícita

Testar unify_canonical contra igualdade de formas canonicalizadas
usando reference_equal independente. Registrar canonicalizações
intermediárias antes e depois, em vez de chamar equivalent como
rede para um falso negativo do unificador. Se simplify/expand
normaliza identidades matemáticas, isso exige testes semânticos
separados com resultados conhecidos e hipóteses de domínio.
Uma falha de canonical_unify pode ser do canonicalizador, do matcher
ou da combinação; registrar a fase.

### P11 — Rewrite

- Para positivos conhecidos, verificar que a regra se aplica, não
  apenas o que acontece SE aplicar.
- Para negativos conhecidos, não reescrever.
- Para P->P, preservar árvore/AC e o restante do contexto.
- Para regra não identidade, comparar construção esperada exata.
- Para primeira ocorrência, verificar posição de visita, se prometida.
- Testar regras com metavariáveis não ligadas na RHS: rejeitar ou seguir
  contrato explícito; nunca inventar valor.
- Testar repetição de variável na RHS e duplicação de nó/subárvore.
- Para regras matemáticas, conferir precondições e exemplos exatos.

### P12 — Determinismo, memória e integridade

Mesma fixture + mesma configuração -> mesmo status e testemunho
válido. Se o contrato promete seleção determinística, comparar
bindings/posição também. Testar diferentes builds e compiladores,
reutilização de estado, ausência de mutação das expressões originais
e estabilidade de IDs. Usar sanitizers de host e testes por
orçamento; uma falha de alocação nunca deve produzir MATCH incorreto.

## 5. Casos determinísticos de regressão

Notação das tabelas: u,v,w são metavariáveis explícitas (Var); a,b,c,x,y
são símbolos rígidos distintos, f,g,h funções customizadas de
identidades distintas. A "mesma variável" significa mesma identidade
de metavariável, não apenas nome. Add/Mul/Pow indicam AST bruta.
Os resultados são para o modo especificado, não para aritmética
simplificadora. Usar construtor raw ou registrar canonicalização.

A expectativa MATCH/U significa que existe testemunho válido, e não
necessariamente único. NM significa NO_MATCH conclusivo no fragmento
prometido. NU significa NO_UNIFIER. Casos opcionais não são requisitos
para um matcher que explicitamente não oferece a modalidade.

### 5.1 Identidade, estruturas, constantes e funções

| ID | Operação/entrada | Esperado |
|---|---|---|
| M01 | match(u,x) | MATCH; u=x |
| M02 | match(x,x) | MATCH; nenhum binding |
| M03 | match(x,y) | NM |
| M04 | match(Number(1),Number(2)) | NM |
| M05 | match(Rational(1,2),Rational(2,4)) | MATCH após normalização racional |
| M06 | match(pi,e) | NM |
| M07 | match(Const(pi),Symbol("pi")) | NM; se categorias são distintas |
| M08 | match(sin(u),sin(x)) | MATCH; u=x |
| M09 | match(sin(u),cos(x)) | NM |
| M10 | match(f(u),g(x)) | NM |
| M11 | match(f(u),f(x)) | MATCH |
| M12 | match(f(u,v),f(x)) | NM; aridade |
| M13 | match(f(x,y),f(y,x)) | NM; ordem |
| M14 | match(f(u,v),f(y,x)) | MATCH; u=y,v=x |
| M15 | match(Pow(u,2),Pow(x,3)) | NM |
| M16 | match(Pow(2,u),Pow(u_rigid,2)) | NM, se u_rigid != Number(2) |
| M17 | match(Pow(u,v),Pow(x,2)) | MATCH; u=x,v=2 |
| M18 | match(f(u),f(Symbol("u"))) | MATCH; Var distinta de Symbol |
| M19 | match(f_id1(u),f_id2(x)) com mesmo nome exibido | NM se identidades realmente distintas |
| M20 | match(ArcSin(u),Sin(x)) | NM |
| M21 | match(Exp(u),Log(x)) | NM |
| M22 | match(f(),f()) | MATCH se aridade zero suportada |
| M23 | match(f(),g()) | NM se aridade zero suportada |

Outros casos de tipo: Number exato vs Float (se o CAS materializa
ambos); identidade de constante i vs símbolo "i"; número negativo vs
Mul(-1,Number(...)) raw; números grandes e denominadores normalizados.
Não presumir que uma AST normalizada distinta continue disponível após
construtores de produção. A versão do teste 1/2 contra 1*2^(-1)
deve ser decidida pela AST observada e pelo modo, não por impressão.

### 5.2 Metavariáveis repetidas e AC

| ID | Entrada P / E | Modo | Esperado |
|---|---|---|---|
| A01 | Add(u,v) / Add(a,b) | AC-atom | MATCH; dois bindings possíveis |
| A02 | Add(u,u) / Add(a,a) | AC-atom | MATCH; u=a |
| A03 | Add(u,u) / Add(a,b) | AC-atom | NM |
| A04 | Add(a,b) / Add(b,a) | AC | MATCH |
| A05 | Add(a,a,b) / Add(a,b,b) | AC | NM |
| A06 | Mul(a,Mul(b,c)) / Mul(c,b,a) | AC | MATCH |
| A07 | f(u,u) / f(a,b) | ordenado | NM |
| A08 | f(u,u) / f(a,a) | ordenado | MATCH; u=a |
| A09 | f(u,u) / f(Add(a,b),Add(b,a)) | AC para Add | MATCH |
| A10 | f(u,u) / f(Add(a,a,b),Add(a,b,b)) | AC | NM |
| A11 | Add(f(u),g(u)) / Add(f(a),g(a)) | AC-atom | MATCH; u=a |
| A12 | Add(f(u),g(u)) / Add(f(a),g(b)) | AC-atom | NM |
| A13 | Add(f(u),f(v),g(u)) / Add(f(a),f(b),g(b)) | AC-atom | MATCH; u=b,v=a |
| A14 | Add(f(u),f(v),g(u)) / Add(f(a),f(b),g(c)) | AC-atom | NM |
| A15 | Mul(f(u),f(v),g(u)) / Mul(f(b),f(a),g(a)) | AC-atom | MATCH; u=a,v=b |
| A16 | Add(u,b) / Add(a,b,c) | AC-atom completo | NM |
| A17 | Add(u,b) / Add(a,b,c) | AC-group | MATCH; u=Add(a,c) |
| A18 | Add(u,u) / Add(a,a,b,b) | AC-group | MATCH; u=Add(a,b) |
| A19 | Add(u,u) / Add(a,a,b) | AC-group | NM; multiplicidades ímpares |
| A20 | Mul(u,u) / Mul(a,a,b,b) | AC-group | MATCH; u=Mul(a,b) |
| A21 | Add(f(u),u) / Add(f(Add(a,b)),a,b) | AC-group | MATCH; u=Add(a,b) |
| A22 | Add(f(u),u) / Add(f(Add(a,b)),a,c) | AC-group | NM |
| A23 | Add(u,v) / Add(a,b,c) | AC-group | MATCH; múltiplas partições |
| A24 | Add(u,b) / Add(a,b,c) | partial AC-atom | MATCH; resto preservado |
| A25 | Add(a,u) / a | ACU-group | MATCH; u=0, se colapso de unidade suportado |
| A26 | Mul(a,u) / a | ACU-group | MATCH; u=1, se colapso de unidade suportado |
| A27 | Add(u,0) / u_rigid | AC sem unidade | NM na AST bruta |
| A28 | Pow(u,u) / Pow(a,b) | ordenado | NM |
| A29 | Add(f(u),Mul(u,b)) / Add(f(a),Mul(b,a)) | AC-atom | MATCH; u=a |
| A30 | Add(f(u),Mul(u,b)) / Add(f(a),Mul(b,c)) | AC-atom | NM |
| A31 | Add(u,u,u) / Add(a,a,a) | AC-atom | MATCH |
| A32 | Add(u,u,u) / Add(a,a,b) | AC-atom | NM |

A13 é um teste de existência de backtracking; para obrigar a busca
a visitar a alternativa ruim, a ordenação real de produção importa.
Executar permutações, instrumentar branches ou escolher nomes que
levem a primeira tentativa falha. Não alegar cobertura de rollback
se nenhum rollback foi observado.

### 5.3 Unificação sintática com Variáveis verdadeiras

Testar via unify(Term,Term,Unifier), não apenas unify_expressions.

| ID | Termos/estado inicial | Esperado |
|---|---|---|
| U01 | u vs x | sucesso; u=x |
| U02 | u vs u | sucesso trivial; sem ciclo |
| U03 | u vs v | sucesso; alias permitido |
| U04 | f(u) vs f(x) | sucesso; u=x |
| U05 | f(u,u) vs f(x,y) | NU |
| U06 | f(u,u) vs f(x,x) | sucesso |
| U07 | f(u,v) vs f(v,x) | sucesso; ambas resolvem x |
| U08 | f(u,g(v)) vs f(g(x),g(x)) | sucesso; u=g(x),v=x |
| U09 | f(u) vs g(u) | NU; cabeças rígidas distintas |
| U10 | f(u,v) vs f(u) | NU; aridade |
| U11 | u vs f(u) | NU |
| U12 | u vs Add(u,1) | NU, como termos sintáticos finitos |
| U13 | u vs Pow(u,2) | NU |
| U14 | u vs sin(g(u)) | NU |
| U15 | estado u=v; tentar v=f(u) | NU; ciclo indireto |
| U16 | estado u=f(v); tentar v=g(u) | NU |
| U17 | estado u=f(v); tentar v=x | sucesso; apply(u)=f(x) |
| U18 | estado u=v,v=w; tentar w=u | sucesso trivial; sem ciclo |
| U19 | estado u=v,v=w; tentar w=f(u) | NU |
| U20 | f(u,u) vs f(v,x) | sucesso; u e v resolvem x |
| U21 | f(u,u) vs f(v,g(v)) | NU |
| U22 | f(u,v) vs f(v,u) | sucesso; um alias, sem ciclo |
| U23 | f(u,v) vs f(x,y), x,y rígidos | sucesso; dois bindings |
| U24 | u_lado1 vs f(u_lado2), namespaces distintos | sucesso se são realmente Vars distintas |
| U25 | u_lado1 vs f(u_lado1), mesma identidade | NU |
| U26 | f(a,u) vs f(b,u) | NU |
| U27 | f(u,f(v)) vs f(f(v),u) | sucesso; u=f(v) |
| U28 | f(u,v) vs f(f(v),f(u)) | NU; ciclo composto |

Esses exemplos se referem à unificação sintática de termos finitos,
sem teorias algébricas adicionais. Por exemplo u+1=u pode ter outra
interpretação sob certos anéis ou regras, mas o occurs-check
sintático não resolve equações de álgebra.

Teste sym: para cada U01–U28, inverter os termos em uma nova execução
com estado inicial equivalente. Comparar status conclusivo e
validade das substituições, não texto idêntico de bindings.

### 5.4 Lambda, identidades e escopo

| ID | Entrada | Esperado no modo alfa |
|---|---|---|
| L01 | lambda(x,x) vs lambda(y,y) | igual |
| L02 | lambda(x,x) vs lambda(x,y_livre) | diferente |
| L03 | lambda(x,lambda(y,x)) vs lambda(a,lambda(b,a)) | igual |
| L04 | lambda(x,lambda(y,x)) vs lambda(a,lambda(b,b)) | diferente |
| L05 | lambda(x,lambda(x,x)) vs lambda(a,lambda(b,b)) | igual |
| L06 | lambda(x,z_livre) vs lambda(y,z_livre) | igual |
| L07 | lambda(x,z_livre) vs lambda(y,w_livre) | diferente |
| L08 | lambda(x,y_livre) vs lambda(y,y) | diferente |
| L09 | lambda(x,y; x) vs lambda(z; z) | diferente; aridade |
| L10 | aplicar lambda(x,lambda(y,x)) a y_livre | lambda(y_novo,y_livre), sem captura |
| L11 | substituir x livre por y dentro de lambda(y,f(x,y)) | renomear binder y; y inserido permanece livre |
| L12 | lambda(x,f(x)) vs lambda(x,g(x)) | diferente |

L10/L11 são opcionais se aplicação/substituição sob binder não é
responsabilidade dessa API. Testar também o modo estritamente
nominal quando alfa-equivalência não é suportada. Para padrões
com Vars sob Lambda, documentar se um binding pode depender do
binder, se escapa do escopo e como é representado; não assumir
matching de ordem superior completo. Lambda e matching de primeira
ordem sobre AST com binder são coisas distintas.

### 5.5 Rewrite e canonicalização

Regra R1 = Add(Pow(sin(u),2),Pow(cos(u),2)) -> 1.
Não usar a implementação de R1 para validar R1.

| ID | Entrada | Esperado |
|---|---|---|
| R01 | sin(x)^2+cos(x)^2 | 1 |
| R02 | cos(x)^2+sin(x)^2 | 1 em AC |
| R03 | f(sin(x)^2+cos(x)^2) | f(1), se busca em subárvores |
| R04 | 3+(sin(x)^2+cos(x)^2) | Add(3,1) raw ou 4 se canonicalizado |
| R05 | sin(x)^2+cos(y)^2 | sem reescrita |
| R06 | sin(x)^2+cos(x)^3 | sem reescrita |
| R07 | sin(x)^2-cos(x)^2 | sem reescrita por R1 |
| R08 | sin(x^2+1)^2+cos(x^2+1)^2 | 1 |
| R09 | f(u)->g(u), sujeito f(a) | g(a), não alegar equivalência semântica |
| R10 | f(u)->g(u), sujeito h(f(a),f(b)) | h(g(a),f(b)) se pre-order esquerda primeiro |
| R11 | f(u)->h(u,u), sujeito f(Add(a,b)) | h(Add(a,b),Add(a,b)) |
| R12 | f(u)->f(u), sujeito h(f(a),b) | mesmo termo; distinguir no-op de NO_MATCH |
| R13 | f(u)->g(v), v não ligada | INVALID_INPUT/sem aplicação conforme contrato |
| R14 | f(u)->g(u), sujeito g(a) | sem aplicação |
| R15 | Add(f(u),g(u))->h(u), sujeito Add(f(a),g(a),b) | h(a)+b se partial AC suportado |
| R16 | mesma regra, sujeito Add(f(a),g(b),c) | sem aplicação |
| R17 | rewrite após tentativa falha em ramo AC | mesmo resultado de chamada limpa |
| R18 | regra em Lambda, terminal livre versus ligado | alteração somente no escopo permitido |
| R19 | identidade de padrão com função customizada de mesmo display, IDs diferentes | preservar IDs ou rejeitar match |
| R20 | duas ocorrências idênticas do padrão | modificar só uma se rewrite_first promete uma |

R04: se Add é achatado pelo construtor, a subexpressão binária de R1
pode não existir; exigir partial AC ou manter a versão explicitamente
aninhada raw. Não reprovar matcher de expressão inteira por não casar
um subconjunto se não oferece essa feature.

Canonicalização: C01 1/2 versus 1*2^(-1), C02 Add(x,0) versus x,
C03 Mul(x,1) versus x, C04 expansão (x+1)^2 versus
x^2+2*x+1 (em domínio comutativo apropriado), C05 sin(x) versus
cos(x) deve continuar distinto na comparação estrutural sem
hipóteses adicionais. O resultado canonicalizado deve estar de
acordo com o contrato de simplify/expand real; registrar as duas
ASTs e não usar equivalent como fallback que possa mascarar erro.

### 5.6 Integridade de estado, limites e erros

| ID | Situação | Esperado |
|---|---|---|
| T01 | match com bindings iniciais u=a, padrão f(u), sujeito f(a) | sucesso, binding preservado |
| T02 | mesmos bindings, sujeito f(b) | NM; não sobrescrever u |
| T03 | tentativa falha inserindo binding antes de conflito | nenhum vazamento para próximo ramo |
| T04 | A13 após A14 no mesmo objeto reutilizável | mesmo resultado da execução isolada |
| T05 | repetir caso determinístico muitas vezes | estabilidade e ausência de crescimento não esperado |
| T06 | aridade cap-1, cap, cap+1 | dentro: verificar; fora: capacidade/limite explícito |
| T07 | profundidade cap-1, cap, cap+1 | idem |
| T08 | orçamento de busca quase zero | RESOURCE_LIMIT ou decisão já demonstrada |
| T09 | cancelar durante busca AC | CANCELLED, integridade preservada |
| T10 | alocação deliberadamente negada via alocador de teste | falha controlada, nunca falso MATCH |
| T11 | seed 0 e seed inválida | rejeitar/remapear documentado |
| T12 | contagem de casos negativa, não numérica, overflow | INVALID_INPUT no runner |
| T13 | AST malformada/arity inválida no adaptador | rejeição sem acessar memória fora de limites |
| T14 | ciclo de substituição recebido por instantiate | detectar/recusar, sem loop infinito |
| T15 | subject e pattern conservados antes/depois | igualdade de snapshot estrutural |
| T16 | mesmo caso em builds com e sem otimização | status/testemunho matematicamente concordantes |
| T17 | custom function com IDs diferentes e hash de teste igual | não confundir colisão com igualdade |
| T18 | DAG com subárvore compartilhada vs cópias independentes | mesmo resultado se sharing não é semântico |
| T19 | memória reaproveitada e novos símbolos | sem confusão de IDs ou ponteiros antigos |
| T20 | tentativa de rewrite substituindo trecho compartilhado | não alterar outras ocorrências inesperadamente |

T17, T18, T19 exigem suporte para injeção de hash/testes internos e
representação compartilhada; caso indisponível, não fingir cobertura.

## 6. Estratégia híbrida de fuzzing

### 6.1 Distribuição inicial

Percentuais ajustáveis e não medidos (depois usar feedback de cobertura):

| Família | Fração inicial | Finalidade |
|---|---:|---|
| positivos por construção | 35% | não permitir matcher "sempre falso" |
| negativos por mutação de positivo | 30% | casos muito parecidos, detectar falso positivo |
| aleatórios independentes | 20% | diversidade inesperada de ASTs |
| adversariais/limites | 15% | backtracking, alocação, escopo, aridade |

Testes determinísticos fixos ficam fora desses percentuais e rodam
sempre. Não repetir a mesma invariante fixa 2.000 vezes e apresentar
isso como 2.000 casos distintos.

### 6.2 Gerador gramatical (structure-aware)

Em vez de bytes aleatórios como teste principal, gerar AST válida
com orçamento por nós, profundidade, aridade, metavariáveis e escopo.

```text
gen_term(fuel, depth, scope, features):
    if fuel <= 1 or depth <= 0: return gen_atomic(scope)
    choose constructor with weights (coverage-driven later)
    reserve 1 node for root
    partition remaining fuel across children
    generate children with explicit order
    if Lambda: push binder identity to scope before body, pop after
    return node
```

Reservar combustível para cada filho; limitar soma dos nós, não
apenas profundidade, para evitar explosão exponencial. Um gerador
com profundidade 3 e aridade 4 ainda pode criar muitos filhos
achatados em AC. Gerar casos de aridade real após canonicalização.

A folha gen_atomic nunca deve chamar gen_expr(n) nem produzir
Lambda recursivamente. Colocar Lambda como nó que consome depth/fuel.

Termos de folha:
- racionais pequenos, negativos, zero, um, inteiros grandes, frações
  redutíveis e limites de bit configuráveis;
- símbolos distintos, nomes iguais com IDs distintos quando possível;
- constantes i, pi, e, e seus nomes rígidos de símbolo;
- Var com namespaces explícitos;
- variável ligada escolhida com alta probabilidade dentro de Lambda;
- variável livre mesmo dentro de binder.

Funções:
- builtins de diferentes aridades, casos nulos se suportados;
- funções customizadas com identidade, não só nome;
- Add/Mul achatados e aninhados, ordem permutada;
- Pow com base/expoente diferenciados; testar expoente metavariável;
- funções com argumentos repetidos, iguais e quase iguais;
- Lambda com diferentes escopos e aridade.

Manter:
- modo structural_raw, permite representar termos não simplificados;
- modo canonical_ast, usa apenas estruturas representáveis pelo CAS;
- modo valid_numeric, restringe domínios quando avaliação é testada;
- modo edge_domain, exercita singularidades/indefinições e retorno
  controlado, sem interpretar NaN ou exceção como match correto.

### 6.3 Positivos por construção

Gerar pattern P com Vars; construir mapa B de expressões rígidas
independentemente; instanciar pela AST de referência (e não por
instantiate da produção); aplicar permutações/associação AC válidas.
Enviar P e E ao matcher. Qualquer resultado MATCH deve ser testemunho
válido. Se a solução não é única, não exigir mapa B idêntico.

```text
P = Add(f(u),g(u),h(v))
B = {u: Add(Pow(x,2),1), v: sin(x)}
E = reference_instantiate(P,B)
E2 = permute_ac(E)
expected = MATCH
```

Para unificação bilateral, gerar dois termos com uma substituição
testemunha comum; por exemplo partir de uma árvore rígida e abstrair
subárvores em metavariáveis, mantendo consistência em cada lado.
Evitar gerar variáveis que contenham a própria imagem de modo cíclico,
ou classificar como caso adversarial de occurs-check.

Gerar várias classes: um único binding, repetição, múltiplas
soluções, solução única, ligações entre Vars de ambos os lados,
substituição composta, agrupamento AC e escopo permitido.

### 6.4 Negativos por mutação da entrada

Partir de positivo pequeno e alterar uma propriedade de região
rígida. A alteração nem sempre torna o caso negativo: pode haver
outro binding válido. **Rotular com oráculo exaustivo ou prova
local; jamais rotular toda mutação como NO_MATCH automaticamente.**

| Mutação de entrada | Exemplo / propriedade |
|---|---|
| trocar função rígida | f -> g |
| trocar identidade mas manter display | f_id1 -> f_id2 |
| variar aridade | f(a,b) -> f(a) |
| trocar argumentos posicionais | f(a,b) -> f(b,a) |
| alterar expoente | a^2 -> a^3 |
| alterar racional | 1/2 -> 2/3 |
| trocar constante e símbolo | Const(pi) -> Symbol("pi") |
| quebrar repetição | f(a)+g(a) -> f(a)+g(b) |
| alterar multiplicidades | Add(a,a,b) -> Add(a,b,b) |
| alterar tipo do operador | Add(...) -> Mul(...) |
| inserir/remover filho rígido | testar aridade/contexto |
| trocar uma Var repetida por outra | pode tornar negativo positivo; consultar oráculo |
| trocar free por bound | conflito de escopo |
| renomear binder e não referências | pode introduzir captura ou variável livre |
| inserir ciclo indireto em bindings | occurs-check |

Preservar AST válida quando a categoria for matemática. Testes de
AST malformada vão para segurança de parser/adaptador.

### 6.5 Metamorphic testing: gerar mais cobertura por caso

Uma propriedade metamórfica transforma uma entrada mantendo ou
alterando de maneira conhecida a expectativa.

- permutar/parentizar operadores AC sem mudar multiconjunto;
- renomear todas as metavariáveis consistentemente, inclusive bindings
  esperados, sem colidir com outras;
- renomear símbolos rígidos bijetivamente nos dois lados;
- renomear função rígida nos dois lados preservando identidade relativa;
- inserir os dois termos sob a mesma função ordenada nova (unificação
  sintática preserva existência de solução);
- para matching de expressão inteira, envolver P e E no mesmo
  contexto rígido sem outras ocorrências de Var;
- inverter lados de unificação (não de matching);
- aplicar substituição testemunha, comparar resultado estrutural;
- reexecutar com bindings já satisfeitos quando API suporta;
- copiar profundamente AST ou compartilhar subárvores intencionalmente;
- permutar ordem de teste, incluir negativos entre positivos;
- alterar serialização textual não semântica (espaços/parenteses) em
  testes separados do parser;
- variar ordem de argumentos rigidamente ordenados: usar entrada em
  que as posições distintas continuem observáveis e o negativo seja certo.

Não exigir invariância semântica de transformações além do contrato,
como distribuição a*(b+c) -> a*b+a*c no matcher apenas AC.

### 6.6 Enumeração exaustiva pequena

Antes de fuzzing extenso, enumerar ASTs com gramática pequena:
símbolos a,b, Var u,v, constantes 0,1, f de aridade 1, Add binário,
Mul binário e Pow com expoentes 1,2. Limitar nós (ex. 1..4) e
profundidade. Gerar termos e padrões sem ficar restrito à forma do
gerador pseudoaleatório. Para AC, deduplicar por chave exata
canônica de referência se objetivo for classes semânticas; manter
também permutações raw se objetivo for algoritmo de busca.

Estratificar cruzamentos:
- todos pequenos para pares idênticos e uma mutação;
- produto cartesiano para subconjunto menor;
- comparação com oráculo sob orçamento e amostragem estratificada
  nos demais. Registrar o que efetivamente enumerou.

É especialmente útil para descobrir negativos por combinações
não previstas na gramática e validar o próprio oráculo.

### 6.7 Corpus guiado por cobertura

Guardar casos novos que aumentam cobertura de:
- tipos de nó e operadores;
- profundidade, aridade e número de Vars únicas/repetidas;
- modo de matching, número de bindings, classes de conflito;
- resolução transitiva, ocorre-check direto/indireto;
- ramos AC visitados, backtracks, alternativas descartadas;
- presença de unidades, grupos e restos AC (features opcionais);
- escopo de Lambda, free/bound e shadowing;
- sucesso/falha em cada estágio de rewrite;
- limites atingidos, falhas de alocação e recuperação.

Não guardar milhões de duplicatas que executam os mesmos ramos.
Corpus inicial: casos fixos, regressões reais, positivos estruturais
pequenos. Preferir casos menores que cobrem a mesma assinatura.
Manter corpus de falhas separado e nunca perder a seed original.

## 7. Reprodutibilidade do fuzzing

### 7.1 PRNG

Xorshift64 do harness é compacto e aceitável para fuzzing
determinístico, desde que se trate seed zero e ordem de avaliação.
A chamada

```cpp
return make_pow(gen_expr(depth-1), number(pick(5)-2));
```

tem argumentos com efeitos sobre estado global não sequenciados na
ordem textual (em C++ moderno, a ordem de avaliação é especificadamente
não fixada entre argumentos). Escrever:

```cpp
auto base = gen_expr(depth - 1);
auto exp = number(pick(5) - 2);
return make_pow(base, exp);
```

Fazer isso para make_fn, custom_function, TermPattern::pow e chamadas
similares. Evitar depender da sequência de avaliação de expressões
que fazem múltiplos draws dentro de argumentos; preferir statements.

Usar moeda inteira, exemplo pick(1000)<350, em vez de double; reduzir
dependência de ponto flutuante. pick(n) exige n>0. Módulo tem viés
pequeno para n que não divide 2^64, geralmente dispensável em fuzzing;
se a distribuição exata importa, usar rejeição limitada com segurança.
Não depender de ordem de iteração de um unordered_map, endereço de
ponteiro, locale ou clock. IDs serializados devem ser estáveis.

### 7.2 Seed por caso, não única sequência global

Derivar seed de (seed_base, case_index, campaign_version) com
misturador uint64 definido, por exemplo:

```cpp
uint64_t mix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

uint64_t case_seed(uint64_t base, uint64_t index) {
    const uint64_t s = mix64(base ^ mix64(index));
    return s == 0 ? 1 : s;
}
```

Aritmética uint64 usa wrap definido. Associar versão do gerador ao
replay. Para reproduzir sem depender da versão, salvar AST completa.
Rodar em paralelo por intervalos de índices; cada caso possui
PRNG local. O mesmo case_index não deve depender de quantos casos
anteriores foram ignorados ou de scheduling.

### 7.3 CLI e logs

Validar seed/cases/limits; rejeitar conversão parcial, ERANGE,
contagem negativa, número de threads impossível. Não permitir
execução vazia passando como campanha bem-sucedida. Exemplo de
interface desejada (não é comando já existente):

```text
matcher_harness --seed 1337 --from 0 --cases 10000 --profile normal
matcher_harness --seed 1337 --case 214 --profile normal
matcher_harness --replay failures/case_214.json
matcher_harness --corpus tests/matcher/corpus --shuffle-seed 7
```

Antes de executar caso potencialmente fatal, registrar ID/seed e
fixture (ou snapshot em buffer persistente no host). Se crash
derrubar processo, não perder o caso.

## 8. Oráculo executável mínimo (Python, exclusivamente host)

O trecho abaixo é um oráculo independente, deliberadamente simples,
para ASTs de referência. Pode ser extraído para
reference_match_oracle.py. Não depende de SymMath, SymPy ou de
simplificação da implementação de produção.

Escopo: igualdade estrutural, Add/Mul AC, matching completo com
AC-atom e AC-group (sem unidade), unificação sintática de primeira
ordem e aplicação transitiva. Não implementa Lambda, matching parcial,
ACU, unificação geral AC, parser, tipos ou identidades semânticas
de funções. Esses casos exigem extensão explícita do oráculo ou
fixtures testemunhadas. Não usar este programa para declarar
NO_MATCH fora desse fragmento.

A AST usa tuplas imutáveis, com variáveis e símbolos em tags
distintas. O nome de função é uma identidade estável da fixture.
Em produção, o adaptador deve preservar todas as informações.

```python
from fractions import Fraction
from itertools import combinations
import random

ADD = ("builtin", "Add")
MUL = ("builtin", "Mul")
POW = ("builtin", "Pow")
AC = {ADD, MUL}

def N(n, d=1):
    q = Fraction(n, d)
    return ("num", q.numerator, q.denominator)

def S(identity):
    return ("symbol", str(identity))

def V(identity, namespace="default"):
    return ("var", str(namespace), str(identity))

def C(identity):
    return ("constant", str(identity))

def O(head, *args):
    return ("op", head, tuple(args))

def A(*args):
    return O(ADD, *args)

def M(*args):
    return O(MUL, *args)

def P(base, exp):
    return O(POW, base, exp)

def F(identity, *args):
    return O(("custom", str(identity)), *args)

def B(identity, *args):
    return O(("builtin", str(identity)), *args)

def is_var(t):
    return t[0] == "var"

def has_var(t):
    return is_var(t) or (
        t[0] == "op" and any(has_var(c) for c in t[2])
    )

def norm(t, ac=True):
    if t[0] == "num":
        return N(t[1], t[2])
    if t[0] != "op":
        return t
    head = t[1]
    kids = [norm(c, ac) for c in t[2]]
    if ac and head in AC:
        flat = []
        for c in kids:
            if c[0] == "op" and c[1] == head:
                flat.extend(c[2])
            else:
                flat.append(c)
        kids = sorted(flat)  # preserva multiplicidade
    return O(head, *kids)

def equal(a, b, ac=True):
    return norm(a, ac) == norm(b, ac)

class Cycle(Exception):
    pass

def apply(t, env, path=frozenset()):
    if is_var(t) and t in env:
        z = env[t]
        if z == t:  # identidade trivial, não binding cíclico efetivo
            return t
        if t in path:
            raise Cycle("cyclic substitution")
        return apply(z, env, path | {t})
    if t[0] == "op":
        return O(t[1], *(apply(c, env, path) for c in t[2]))
    return t

def occurs(v, t):
    if v == t:
        return True
    return t[0] == "op" and any(occurs(v, c) for c in t[2])

class Limit(Exception):
    pass

def ref_match(pattern, subject, mode="ac_atom", max_steps=50000):
    """Exaustivo no fragmento pequeno. Sujeito rígido (sem Var)."""
    if mode not in {"ordered", "ac_atom", "ac_group"}:
        raise ValueError("unsupported reference mode")
    if has_var(subject):
        raise ValueError("subject must be rigid")
    if max_steps < 1:
        return "UNKNOWN", []
    ac = mode != "ordered"
    pattern = norm(pattern, ac)
    subject = norm(subject, ac)
    steps = 0
    results = []

    def tick():
        nonlocal steps
        steps += 1
        if steps > max_steps:
            raise Limit()

    def ordered(ps, es, env):
        tick()
        if not ps:
            if not es:
                yield env
            return
        if not es:
            return
        for b in solve(ps[0], es[0], env):
            yield from ordered(ps[1:], es[1:], b)

    def partition(head, ps, es, env):
        tick()
        if not ps:
            if not es:
                yield env
            return
        if len(es) < len(ps):
            return
        p = ps[0]
        # Cada filho precisa consumir >=1 operando; sem unidade.
        upper = len(es) - len(ps) + 1
        sizes = range(1, upper+1) if (
            mode == "ac_group" and is_var(p)
        ) else (1,)
        seen = set()
        for k in sizes:
            for inds in combinations(range(len(es)), k):
                tick()
                chosen = tuple(es[i] for i in inds)
                selected = set(inds)
                rest = tuple(e for i,e in enumerate(es) if i not in selected)
                if (chosen, rest) in seen:
                    continue
                seen.add((chosen, rest))
                value = chosen[0] if k == 1 else O(head, *chosen)
                for b in solve(p, value, env):
                    yield from partition(head, ps[1:], rest, b)

    def solve(p, e, env):
        tick()
        if is_var(p):
            if p in env:
                if equal(env[p], e, ac):
                    yield env
            else:
                new_env = dict(env)
                new_env[p] = e
                yield new_env
            return

        if p[0] != "op":
            if p == e:
                yield env
            return

        if e[0] != "op" or p[1] != e[1]:
            return
        if ac and p[1] in AC:
            yield from partition(p[1], p[2], e[2], env)
        elif len(p[2]) == len(e[2]):
            yield from ordered(p[2], e[2], env)

    try:
        seen_env = set()
        for env in solve(pattern, subject, {}):
            # Verifica independentemente cada testemunho.
            assert equal(apply(pattern, env), subject, ac)
            key = tuple(sorted((v, norm(t, ac)) for v,t in env.items()))
            if key not in seen_env:
                seen_env.add(key)
                results.append(env)
        return ("MATCH", results) if results else ("NO_MATCH", [])
    except Limit:
        # Mesmo se encontrou algumas alternativas, conjunto incompleto.
        return "UNKNOWN", []

def ref_unify(left, right, initial=None):
    """Unificação sintática de primeira ordem, NÃO AC geral."""
    env = dict(initial or {})
    pending = [(norm(left, False), norm(right, False))]
    try:
        for key in env:
            if not is_var(key):
                raise ValueError("non-variable binding key")
            apply(key, env)  # validar estado inicial acíclico
        while pending:
            a,b = pending.pop()
            a,b = apply(a,env), apply(b,env)
            if equal(a,b,False):
                continue
            if is_var(b) and not is_var(a):
                a,b = b,a
            if is_var(a):
                if occurs(a,b):
                    return "NO_UNIFIER", None
                env[a] = b
            elif a[0] == "op" and b[0] == "op" and a[1] == b[1]:
                if len(a[2]) != len(b[2]):
                    return "NO_UNIFIER", None
                pending.extend(zip(a[2],b[2]))
            else:
                return "NO_UNIFIER", None
        solved = {key: apply(key,env) for key in env}
        solved = {key: val for key,val in solved.items() if key != val}
        assert equal(apply(left,solved),apply(right,solved),False)
        return "UNIFIED", solved
    except Cycle:
        return "NO_UNIFIER", None

def shuffle_ac(t, rng):
    if t[0] != "op":
        return t
    kids = [shuffle_ac(c,rng) for c in t[2]]
    if t[1] in AC:
        rng.shuffle(kids)
    return O(t[1],*kids)

def self_test():
    a,b,c = S("a"),S("b"),S("c")
    u,v,w = V("u"),V("v"),V("w")
    cases = [
        ("M01", u,a,"ordered","MATCH"),
        ("M03", a,b,"ordered","NO_MATCH"),
        ("M05", N(1,2),N(2,4),"ordered","MATCH"),
        ("M07", C("pi"),S("pi"),"ordered","NO_MATCH"),
        ("M09", B("Sin",u),B("Cos",a),"ordered","NO_MATCH"),
        ("M10", F("f",u),F("g",a),"ordered","NO_MATCH"),
        ("M12", F("f",u,v),F("f",a),"ordered","NO_MATCH"),
        ("M13", F("f",a,b),F("f",b,a),"ordered","NO_MATCH"),
        ("M15", P(u,N(2)),P(a,N(3)),"ordered","NO_MATCH"),
        ("M18", F("f",u),F("f",S("u")),"ordered","MATCH"),
        ("A01", A(u,v),A(a,b),"ac_atom","MATCH"),
        ("A02", A(u,u),A(a,a),"ac_atom","MATCH"),
        ("A03", A(u,u),A(a,b),"ac_atom","NO_MATCH"),
        ("A04", A(a,b),A(b,a),"ac_atom","MATCH"),
        ("A05", A(a,a,b),A(a,b,b),"ac_atom","NO_MATCH"),
        ("A06", M(a,M(b,c)),M(c,b,a),"ac_atom","MATCH"),
        ("A07", F("f",u,u),F("f",a,b),"ordered","NO_MATCH"),
        ("A09", F("f",u,u),F("f",A(a,b),A(b,a)),"ac_atom","MATCH"),
        ("A10", F("f",u,u),F("f",A(a,a,b),A(a,b,b)),"ac_atom","NO_MATCH"),
        ("A11", A(F("f",u),F("g",u)),A(F("f",a),F("g",a)),
         "ac_atom","MATCH"),
        ("A12", A(F("f",u),F("g",u)),A(F("f",a),F("g",b)),
         "ac_atom","NO_MATCH"),
        ("A13", A(F("f",u),F("f",v),F("g",u)),
         A(F("f",a),F("f",b),F("g",b)),"ac_atom","MATCH"),
        ("A14", A(F("f",u),F("f",v),F("g",u)),
         A(F("f",a),F("f",b),F("g",c)),"ac_atom","NO_MATCH"),
        ("A16", A(u,b),A(a,b,c),"ac_atom","NO_MATCH"),
        ("A17", A(u,b),A(a,b,c),"ac_group","MATCH"),
        ("A18", A(u,u),A(a,a,b,b),"ac_group","MATCH"),
        ("A19", A(u,u),A(a,a,b),"ac_group","NO_MATCH"),
        ("A20", M(u,u),M(a,a,b,b),"ac_group","MATCH"),
        ("A21", A(F("f",u),u),A(F("f",A(a,b)),a,b),"ac_group","MATCH"),
        ("A22", A(F("f",u),u),A(F("f",A(a,b)),a,c),"ac_group","NO_MATCH"),
        ("A23", A(u,v),A(a,b,c),"ac_group","MATCH"),
        ("A27", A(a,N(0)),a,"ac_atom","NO_MATCH"),
        ("A28", P(u,u),P(a,b),"ordered","NO_MATCH"),
    ]
    for cid,p,e,mode,expected in cases:
        status, solutions = ref_match(p,e,mode)
        assert status == expected, cid
        if cid == "A13":
            assert solutions == [{u:b,v:a}], solutions
        if cid == "A23":
            assert len(solutions) == 6, solutions

    ucases = [
        (u,a,{},True),
        (u,u,{},True),
        (u,v,{},True),
        (F("f",u,u),F("f",a,b),{},False),
        (F("f",u,v),F("f",v,a),{},True),
        (F("f",u),F("g",u),{},False),
        (u,F("f",u),{},False),
        (u,A(u,N(1)),{},False),
        (v,F("f",u),{u:v},False),
        (v,F("g",u),{u:F("f",v)},False),
        (v,a,{u:F("f",v)},True),
        (w,u,{u:v,v:w},True),
        (w,F("f",u),{u:v,v:w},False),
        (F("f",u,u),F("f",v,F("g",v)),{},False),
        (F("f",u,v),F("f",v,u),{},True),
        (F("f",u,F("f",v)),F("f",F("f",v),u),{},True),
        (F("f",u,v),F("f",F("f",v),F("f",u)),{},False),
    ]
    for i,(left,right,initial,ok) in enumerate(ucases):
        for l,r in [(left,right),(right,left)]:
            status, env = ref_unify(l,r,initial)
            assert (status == "UNIFIED") == ok, i
            if ok:
                assert equal(apply(l,env),apply(r,env),False)

    # Teste negativo do comparador, não do matcher.
    assert not equal(A(a,a,b), A(a,b,b))
    assert not equal(F("f",a,b),F("f",b,a))
    assert not equal(P(a,N(2)),P(a,N(3)))
    assert not equal(apply(F("f",u),{u:N(20)}),F("f",N(10)))
    assert ref_match(A(u,v),A(a,b,c),"ac_group",1)[0] == "UNKNOWN"

    # Positivos construídos + permutações, resposta conhecida.
    rng = random.Random(1337)
    for i in range(64):
        value = F("leaf",S(str(i)),N(rng.randint(-5,5)))
        patt = A(F("f",u),F("g",u),F("h",v))
        subject = shuffle_ac(apply(patt,{u:value,v:B("Sin",a)}),rng)
        status, sols = ref_match(patt,subject)
        assert status == "MATCH" and sols

    print(f"{len(cases)} fixtures de matching, "
          f"{2*len(ucases)} de unificação e 64 positivos gerados: OK")

if __name__ == "__main__":
    self_test()
```

O orçamento do exemplo limita enumeração combinatória, mas não substitui
limite externo de processo, profundidade da AST ou limite de memória.
Para fuzzing arbitrário, validar tags/aridade e impor orçamento de nós
antes de norm/apply; este código assume ASTs pequenas e válidas.
Em comparação com DUT, se ref_match retorna UNKNOWN, validar
testemunhos de sucesso e registrar completude inconclusiva. Nunca
converter UNKNOWN para NO_MATCH.

O teste A23 confirma seis partições ordenadas das três folhas distintas
em dois grupos não vazios e identificados por u/v; serve para conferir
que o oráculo não descarta alternativas. Os testes no oracle não
significam que o matcher de produção passou.

## 9. Mutation testing da implementação, não da entrada

Fuzzing de entradas e mutation testing são complementares.
Mutation testing altera deliberadamente o componente testado para
medir se a suíte detecta a troca. O arquivo tools/mutation_match.py
deve declarar se faz isso de fato ou apenas gera expressões.

### 9.1 Mutantes iniciais de alto valor

| ID | Mutação na implementação | Deve ser detectada por |
|---|---|---|
| X01 | devolver true para todo match | negativos M03/M09/A12 |
| X02 | devolver false para todo match | positivos M01/M08/A13 |
| X03 | devolver true para toda unificação | U05/U09/U11 |
| X04 | devolver false para toda unificação | U01/U03/U04 |
| X05 | ignorar diferença de builtin | M09/M20/M21 |
| X06 | comparar custom somente por tag/arity | M10/M19 |
| X07 | comparar custom por nome display ignorando ID | M19 |
| X08 | ignorar identidade de símbolo | M03/M18 |
| X09 | tratar símbolo como metavariável | M03/U26 |
| X10 | confundir constante pi com símbolo "pi" | M07 |
| X11 | ignorar sinal/denominador racional | M04 + pares racionais direcionados |
| X12 | ignorar expoente ou inverter base/exp | M15/M16/M17 |
| X13 | ignorar aridade/final da lista | M12/M22/M23 |
| X14 | tornar toda função comutativa | M13 |
| X15 | não achatar Add/Mul | A06 |
| X16 | não permutar/equacionar AC | A04/A06 |
| X17 | trocar multiset por set, perder duplicatas | A05/A10/A19 |
| X18 | permitir que Var repetida ganhe novo valor | A03/A12/A32 |
| X19 | remover rollback após tentativa falha | A13/A15/T03/T04, com branch exercitado |
| X20 | remover ocorre-check direto | U11/U12/U13 |
| X21 | ocorre-check sem resolver aliases | U15/U16/U19/U28 |
| X22 | instanciação só resolve uma ligação | U17/U18/U20 |
| X23 | tratar u=u como ciclo obrigatório | U02/U18 |
| X24 | trocar IDs/namespaces de Var | U24/U25 |
| X25 | devolver binding vazio em todo sucesso | P01/P04 |
| X26 | trocar binding por valor errado | exemplo f(10) -> u=20 |
| X27 | devolver primeiro ramo sem explorar alternativas | A13/A15 |
| X28 | compartilhar estado entre chamadas | T04/T19 |
| X29 | todas Lambdas consideradas iguais | L02/L04/L12 |
| X30 | ignorar binder ou nível lexical | L03–L08 |
| X31 | substituir sob Lambda permitindo captura | L10/L11 |
| X32 | rewrite altera trecho errado/ocorrência errada | R10/R15/R20 |
| X33 | rewrite duplica/perde contexto AC | R15/R16 |
| X34 | rewrite instancia RHS sem respeitar bindings | R09/R11/R13 |
| X35 | rewrite não dispara nunca | R01/R03/R09 |
| X36 | sempre declarar canonical_unify sucesso | C05 + negativos canonicalizados |
| X37 | omitir verificação de retorno de alloc/budget | T08/T10 |
| X38 | usar somente hash para igualdade | T17 |
| X39 | ID dependente de ponteiro ou memória reutilizada | T18/T19 |
| X40 | AC-group aceita captura vazia acidentalmente | negativos sem unidade em modo AC-group |
| X41 | group matching perde um operando | A17/A18/A21 e P01 |
| X42 | interromper quando primeiro filho não casa | A13/A15; forçar alternativa posterior |
| X43 | trocar duas posições do mapa de bindings | P01, M14, U23 |
| X44 | converter erro de recurso em sucesso | T08/T10 |
| X45 | simplificar/reescrever expressões originais inplace indevidamente | T15/T20 |

Os mutantes devem ser pequenas alterações compiláveis e isoladas.
Nem toda mutação possível é distinguível no contrato (ex. remover
uma otimização que preserva comportamento). Não declarar "equivalente"
apenas porque sobreviveu.

### 9.2 Runner de mutantes

```text
baseline = build(original)
require baseline passes selected tests

for mutant in configured_mutants:
    create isolated working copy
    apply one semantic mutation
    if build fails:
        record INVALID_MUTANT / COMPILE_ERROR
        continue
    execute deterministic regressions first
    execute focused fuzz campaign if still alive
    if correctness violation reproducible:
        KILLED
    elif reproducible crash/hang caused by valid mutation:
        KILLED_RUNTIME (separate metric)
    elif resource limit or inconclusive run:
        INCONCLUSIVE
    else:
        SURVIVED
    save witness / minimize failure
    discard isolated working copy
```

Nunca aplicar mutantes permanentemente à branch de produção.
Compilar uma vez por mutante/configuração; executar muitos casos no
mesmo processo para detectar estado residual, e repetir isoladamente
quando necessário. Para falha de compilação não contar como teste
que matou um mutant semântico. Para timeout, comparar com baseline
da mesma fixture sob orçamento igual e não assumir que toda diferença
de desempenho é erro matemático.

Relatar:
- mutantes válidos, mortos por correção, mortos por runtime,
  sobreviventes, inconclusivos, inválidos e comprovadamente
  equivalentes (justificativa);
- mutation score = mortos / (mutantes válidos não equivalentes
  com resultado conclusivo). Informar também denominador total e
  inconclusivos para evitar score inflado;
- lista de sobreviventes por feature; criar testes direcionados antes
  de aumentar cegamente o número de seeds.

Gate inicial sugerido: todos os mutantes P0 que representam falhas
graves no contrato suportado devem ser mortos por fixtures
reproduzíveis; nenhum falso positivo conhecido; melhoria incremental,
sem inventar taxa atingida.

## 10. Stress e testes de recursos

Perfil é orçamento de execução, não uma promessa de desempenho.
Os tetos do matcher atual precisam ser configurados; testes maiores
podem ser deliberadamente inconclusivos no alvo.

| Perfil | Casos propostos | Profundidade | Aridade AC | Ambiente |
|---|---:|---:|---:|---|
| smoke | 1.000 | <=3 | <=4 | CI curto / alvo suportado |
| normal | 10.000 | <=5 | <=8 | host, alvo se medido |
| heavy | 100.000 | <=10 | <=16 | host com isolamento |
| extreme | 1.000.000 | <=20 ou mais | <=32 ou mais | opt-in/manual |

A quantidade de nós por caso precisa de teto adicional (exemplo:
32, 128, 512, 2048). Esses números são propostas ajustáveis; os
perfis heavy/extreme podem exceder a capacidade de desktops.
Nem todo caso precisa chegar à aridade máxima. Perfis comparáveis
devem registrar tempo, orçamento de passos e build.

### S01 — Profundidade linear

```text
T(n) = f(f(...f(a)))  # n wrappers
P(n) = f(f(...f(u)))
positive: match(P(n),T(n))
negative: trocar um f rígido por g em posição conhecida
```

n=4,16,64,256,1024 (conforme capacidade), testar limites de stack,
recursão em lift, instantiate, formato, igualdade e destruição.
Criar a AST iterativamente no host; o parser não deve confundir este
teste específico do matcher com falha de parsing.

### S02 — Aridade e permutação AC

```text
P(n) = Add(f0(u0),...,f(n-1)(u(n-1)))
E(n) = permutation(Add(f0(a0),...,f(n-1)(a(n-1))))
```

n=2,4,8,16,32,64; cada fi tem identidade distinta. Teste de alinhamento
sem ambiguidades. Para negativo, trocar cabeça f(n-1) por outra
identidade não presente. Em modo atom, todos devem consumir exatamente
um filho; respeitar limites declarados.

### S03 — Backtracking combinatório com restrições

```text
P(n) = Add(f(u0),...,f(u(n-1)),g0(u0),...,g(n-1)(u(n-1)))
E(n) = Add(f(a0),...,f(a(n-1)),g0(a_perm0),...,g(n-1)(a_perm(n-1)))
```

Todos a_i distintos, perm aleatória conhecida e g_i identidades
distintas. Existe solução única u_i=a_perm_i. Variante negativa:
trocar argumento de uma g_i por b novo não presente nas f.
Se matcher tenta primeiro bloco f, procura permutações potencialmente
caras; uma implementação inteligente pode resolver cedo pelas gi.
Não exigir que toda versão tenha o mesmo número de backtracks.

n=2,3,4,6,8,10 (aridade total 2n). Forçar ordens que exigem rollback
quando a API permite, medir passos e número de ramos.

### S04 — Multiconjuntos e captura de grupos

```text
P = Add(u,u,...,u)   # r repetições
G = Add(a1,...,ak)   # ids distintos
E = Add(flatten(G) repetido r vezes)
```

Modo AC-group, r>=2 e k>=2. Match existe (u=G).
Negativo: remover uma ocorrência de um ai; alguma multiplicidade
deixa de ser múltiplo de r, então não existe binding sob modelo
sem unidade/sem cancelamento e match completo. r=2,3,4,8;
k=2,4,8,16. O oráculo exaustivo só será viável nos menores;
usar testemunho/prova local para casos grandes.

### S05 — Cadeias de substituições e ciclos

```text
u0=u1, u1=u2, ..., u(n-1)=un
positive: un=a
negative: un=f(u0)
```

Aplicar de forma incremental (se API permite estado persistente).
Verificar resolução transitiva de todos os aliases. n=2,8,32,128,512.
Adicionar variante ui=f(u(i+1)) com termos aninhados e verificar
orçamento de profundidade; evitar materializar substituições
exponenciais sem necessidade no harness.

### S06 — Escopo de Lambda

```text
L(n) = lambda(x0,lambda(x1,...lambda(x(n-1),x0)...))
```

Renomear todos os binders com IDs frescos: igual em modo alfa.
Negativo para n>=2: modificar referência do binder externo para o
interno. Variar sombra de nome, variável livre com mesmo display
e quantidade de parâmetros. n=2,8,32,128. Não executar modo alfa
como obrigatório se ainda não implementado.

### S07 — DAG, compartilhamento e alocação

Criar subárvore grande Q; usar Q repetidamente em muitas posições,
comparar representação compartilhada com cópia estrutural. Verificar
que reescrita localizada não modifica outras ocorrências quando a
AST é imutável/uses value semantics. Usar alocador injetado, falhar a
k-ésima alocação (k variável), exigir status controlado e reexecutar
M01/A13. Medir bytes e alocações se plataforma permite.

### S08 — Identidades/hash adversarial

- Muitos símbolos/funções com nomes quase iguais, mesmo comprimento,
  Unicode quando parser/identificadores suportam, IDs distintos;
- mesmo display com identidades realmente distintas, se representável;
- hash de teste deliberadamente constante, se houver interface de
  injeção: exigir comparação exata após colisão;
- chaves racionais grandes, sinal e denominador.
Nunca tratar hash como evidência suficiente de igualdade.

### S09 — Reescrita extensa e localização

Construir árvore profunda/larga com uma ou muitas ocorrências de
P. Variar primeira ocorrência na raiz, último filho, subárvore de
função customizada, grupo AC, dentro de Lambda quando permitido.
Verificar que rewrite_first modifica apenas uma ocorrência conforme
ordem contratada. Repetir com regra identidade, no-op e sem ocorrência.
Separar teste de rewrite_first de reescrita recursiva até ponto fixo.

### S10 — Rewrites que terminam e que ciclam

Se houver API de rewrite_all/repeat (opcional), testar:
- regra que reduz tamanho e deve terminar em contagem conhecida;
- regras f(u)->g(u), g(u)->f(u) que podem ciclar;
- regra f(u)->f(f(u)) que aumenta tamanho;
- regra identidade P->P que pode ser detectada como no-op.
Exigir limite de passos/tamanho/cancelamento; não testar equivalência
matemática dessas regras artificiais. Nunca inferir terminação geral
a partir de poucos casos.

### S11 — Domínios numéricos e estruturas extremas

Para matcher estrutural, termos unevaluated como Log(0) ou Pow(0,-1)
podem ser AST válida; a política de construção pode rejeitá-los.
Para teste semântico do canonicalizador, usar domínio explícito,
separar singularidades e testar falhas controladas. Gerar racionais
grandes e máximos de capacidade; não usar float para validar número
exato. Comparar NaN/Undefined/Infinity apenas segundo contrato
documentado, se tipos existirem.

### S12 — Repetição e longevidade

Executar mistura de positivos, negativos, limites e replays no mesmo
processo durante muitos casos. Medir crescimento de heap (tendência,
não confundir allocator cache com leak), contador de nós vivos/refcount
se instrumentado, estabilidade após reset, e resultados após ordem
de teste embaralhada. Rodar também casos isolados para localizar se
o defeito depende do estado anterior.

## 11. Eficiência da suíte e cobertura real

### 11.1 Não gastar CPU onde não aumenta confiança

- Smoke: regressões fixas + positivos/negativos pequenos com oráculo
  rápido em cada commit. Checks de identidade e ocorre-check fixo
  uma vez por fixture, não repetidos cegamente no laço.
- Gerar e serializar AST antes de cada teste pesado; evitar múltiplas
  chamadas desnecessárias a expand(simplify(a)).
- Pré-computar formas canonicalizadas uma vez por teste, reutilizar
  somente quando imutáveis e contrato permitir, verificar independência.
- Fazer validação de bindings em todo MATCH, mesmo se caro;
  limitar tamanho da campanha ao invés de pular soundness.
- Usar oráculo exaustivo apenas em entradas pequenas; casos maiores
  com testemunho ou prova local continuam úteis sem enumeração.
- Agrupar casos por modo de matcher, evitar reconstruções do parser,
  mas testar repetidas construções em campanha própria.
- Manter um corpus mínimo de casos que cobrem novas propriedades,
  mais regressões obrigatórias; corpus não deve ser só aleatório.
- Fuzz de bytes (libFuzzer/AFL ou equivalente) pode complementar
  parser/adaptador e detectar erros de memória. Para matcher,
  preferir custom mutator/AST gramatical que aproveite cada entrada.
  Testar parser separadamente do matcher e não medir rejeição de
  texto inválido como cobertura algébrica.
- Executar instrumentação/sanitizers no host; alvo ROM restrita usa
  fixtures exportadas, sem necessidade de carregar o gerador.

### 11.2 Métricas por propriedade

Um total global PASS/FAIL é enganoso. Registrar:

```text
property_id
planned
attempted
applicable
activated
passed
failed
skipped_unsupported
unknown_oracle
resource_limited
branches_visited (se disponível)
unique_case_fingerprints
```

Por exemplo, soundness é ativada só quando há MATCH. Se nenhum caso
casou, a propriedade não foi exercitada, embora 10.000 verificações
de simetria possam passar. Exigir cotas de positivos e de negativos
por família. A cobertura mínima deve ser explicitamente avaliada.

Proposta de relatório (ilustrativo, não execução medida):

```text
case generator: 10000 attempts, 9975 valid, 25 invalid-input campaign
MATCH positives constructed:   3500 attempted, 3499 verified, 1 FAIL
MATCH negatives constructed:   3000 attempted, 2998 verified, 2 UNKNOWN
soundness witnesses:           3510 activated, 3510 verified, 0 FAIL
AC rollback:                    800 attempted,  620 backtracks observed
Lambda alpha:                   100 attempted,  100 UNSUPPORTED
stress resource limits:          12 LIMITED (opt-in)
mutation survivors:               3
```

O exemplo ilustra categorias, não soma única de casos, pois uma
fixture ativa várias propriedades.

Cobertura de código (linhas, branches) é complementar, não substitui
cobertura semântica. Uma campanha que visitou todos os ramos ainda
pode deixar um falso positivo não detectado. Quando disponível,
instrumentar contadores no matcher (só build de testes):
- comparações de tipos/identidades/operandos;
- bindings criados, reutilizados, desfeitos;
- escolhas AC, backtracks, grupos, limites;
- occurs-check visitado, profundidade da cadeia;
- match em cada tipo de nó;
- falhas por motivo;
- reescritas encontradas e aplicadas.

### 11.3 Gate de aceitação

- Todos os testes determinísticos aplicáveis em PASS.
- Nenhum sucesso com testemunho inválido ou ciclo não trivial.
- Nenhum falso negativo em positivos construídos dentro da capacidade.
- No subconjunto exaustivamente verificado, resultados conclusivos
  concordam com referência.
- Não aceitar UNKNOWN/UNSUPPORTED como PASS; exigir cobertura de
  features anunciadas e classificar limitações de stress separadamente.
- Mutantes P0 válidos e relevantes mortos por casos reproduzíveis.
- Smoke não esgota orçamento declarado; heavy/extreme podem atingir
  limites, mas não produzir resultado matemático falso.
- Não degradar as métricas de ROM da build de produção ao adicionar
  infraestrutura de testes.

## 12. Reprodução, shrinking e gestão de regressões

Um fuzzer que apenas apresenta "FALHOU" em iteração aleatória gera
trabalho manual. O objetivo é transformar cada descoberta em um caso
pequeno, independente de seed, que permanece na suíte para sempre.

### 12.1 Formato de fixture

Exemplo JSON (tags e IDs explícitos, evita depender de format):

```json
{
  "schema": 1,
  "id": "A13-backtrack-ac",
  "operation": "match",
  "mode": "ac_atom",
  "pattern": ["op", ["builtin", "Add"], [
    ["op", ["custom", "f"], [["var", "P", "u"]]],
    ["op", ["custom", "f"], [["var", "P", "v"]]],
    ["op", ["custom", "g"], [["var", "P", "u"]]]
  ]],
  "subject": ["op", ["builtin", "Add"], [
    ["op", ["custom", "f"], [["symbol", "a"]]],
    ["op", ["custom", "f"], [["symbol", "b"]]],
    ["op", ["custom", "g"], [["symbol", "b"]]]
  ]],
  "required_features": ["ac_atom", "custom_function_identity"],
  "expected_status": "MATCH",
  "expected_unique_bindings": [
    [["var", "P", "u"], ["symbol", "b"]],
    [["var", "P", "v"], ["symbol", "a"]]
  ],
  "limits": {"max_steps": 10000, "max_depth": 16},
  "profile": "smoke"
}
```

Racionais no formato persistido podem usar ["num","123","7"]
(strings decimais exatas); o oráculo mínimo em Python recebe inteiros
após a desserialização. Não aceitar conversão float intermediária.

Para evidência de falha exportar também:
- seed base, case_index, seed do caso, versão do gerador;
- operação, modo, capacidades, opções de canonicalização;
- ASTs originais e efetivamente materializadas pelo CAS;
- bindings iniciais, bindings retornados, ASTs instanciadas;
- propriedade violada, status esperado/observado, fase de falha;
- orçamento, tempo, bytes e contadores disponíveis;
- versão/commit do CAS, compilador, flags, arquitetura;
- se pertinente: ordem de casos anteriores e snapshot do estado
  para falha dependente de sequência;
- trace de busca opcional (limitado em tamanho).

Não usar nome de arquivo como único identificador.
Calcular fingerprint de representação estável (ex. hash de JSON
canônico) e guardar a representação completa. Deduplicar por
propriedade/causa/AST, não apenas por mesma linha de assert.

### 12.2 Shrinking sem perder a propriedade que falhou

O minimizador deve repetir o teste e o oráculo a cada transformação,
mantendo o mesmo fingerprint semântico da falha (por exemplo:
false_positive, soundness, rollback, crash). Não aceitar caso
"menor" que virou outro bug ou ficou inconclusivo.

Ordem sugerida de redução:

1. Remover trechos/contexto que não afetam a falha.
2. Reduzir aridade de Add/Mul removendo filhos em ambos os lados
   quando necessário; preservar multiplicidades relevantes.
3. Substituir subárvore por folha mais simples.
4. Reduzir profundidade de funções e Lambda sem introduzir captura.
5. Reduzir quantidade de Vars e simplificar nomes/IDs conservando
   colisões e distinções necessárias.
6. Reduzir números ao menor caso que reproduz, mantendo sinais,
   denominadores ou limites especiais se forem parte da causa.
7. Remover operações iniciais/bindings da sequência um por vez.
8. Reduzir quantidade de casos anteriores, para falha de estado.
9. Se necessário minimizar também parâmetro de orçamento, sem
   confundir timeout com erro matemático.

A cada candidato: reclassificar com oráculo, preservar capacidades
e precondições, executar DUT, aceitar redução só se reproduz.
Para falhas intermitentes, exigir repetição suficiente e registrar
frequência, não classificar um único evento como prova determinística.

Exemplo de bug encontrado:

```text
Original:
  Add(g(...),f(complex_expr_1),f(complex_expr_2),h(...),g1(u),...)
Minimizado:
  P = Add(f(u),f(v),g(u))
  E = Add(f(a),f(b),g(b))
  esperado: MATCH
  obtido: NO_MATCH
Causa suspeita: rollback/primeiro ramo sem exploração.
```

Não afirmar causa raiz apenas pelo contraexemplo: examinar trace
ou corrigir implementação e reexecutar.

### 12.3 Campanha diferencial do próprio oráculo

Novo teste recomendado: validar o backtracking de referência por
um segundo método muito pequeno e diferente. Em AC-group sem
unidade e com sujeito rígido:

1. Coletar subtermos canônicos de E.
2. Para cada nó AC do sujeito, coletar todas as submultisets não vazias;
   cada subconjunto unitário vira a folha e os demais são agrupados.
3. Para até 2 ou 3 metavariáveis, enumerar mapas de todas as
   combinações de candidatos (orçamento explícito).
4. Aplicar cada mapa de modo independente e verificar se a
   canonicalização AC do padrão instanciado coincide com E.
5. Comparar a existência de testemunho e, onde enumerou tudo,
   comparar o conjunto de mapas com ref_match.

Em AC-atom, limitar candidatos diretos sob um nó AC a um único
operando (não permitir captura de grupo do mesmo operador).
Para padrões e sujeitos brutos bem formados do fragmento acima,
o método fornece um segundo oracle viável em casos minúsculos.
Não extrapolar para ACU, partial AC, AC geral com Vars dos dois lados
ou Lambda. Se produto cartesiano ultrapassar orçamento, é UNKNOWN.
Isso reduz risco de erro comum no oráculo de backtracking.

## 13. Integração com o C++ existente

### 13.1 Refatoração mínima do atual harness

Os nomes de funções e tipos podem ser adaptados ao projeto, sem
supor APIs não verificadas. Esboço de organização:

```cpp
// Pseudocódigo C++: adaptar APIs reais.
int main(int argc, char** argv) {
    Config cfg = parse_and_validate(argc, argv);
    Reporter out(cfg);

    run_fixed_regressions(out, cfg);
    run_oracle_crosschecks(out, cfg); // host

    for (uint64_t i = 0; i < cfg.cases; ++i) {
        const uint64_t seed = case_seed(cfg.seed, i);
        LocalRng rng(seed);

        Case tc = generate_case(rng, cfg, i);
        out.record_before_execution(tc);

        auto materialized = adapt_fixture_to_cas(tc);
        auto result = execute_with_limits(materialized, cfg);
        auto verdict = independently_check(tc, materialized, result);

        out.record(tc, result, verdict);
        if (is_reproducible_failure(verdict)) {
            out.save_reproduction(tc, result, verdict);
        }
    }

    out.summary_by_property_and_feature();
    return out.failed_required_cases() ? 1 : 0;
}
```

Cada Case deve conter operação (match, unify, instantiate,
rewrite...), modo/capacidade, expectativa (witness/exata/oracle/
unknown), tamanho de entrada e budget. Separar gerador, executor,
oráculo, adaptação e relatório.

Não incluir o código de referência no namespace de produção nem
depender do mesmo algoritmo de normalização para comparar estruturas.
Se testes ficam em C++, implementar comparador independente com
árvore neutra. Alternativamente, usar o Python host para gerar
fixtures e avaliar resposta JSON do harness C++, evitando embutir
Python ou estruturas pesadas no executável do alvo.

### 13.2 Verificação de resultado

```text
case.expected = MATCH:
    result = MATCH -> validar bindings + contexto + independência
    result = NO_MATCH -> FAIL_FALSE_NEGATIVE
    result = LIMITED/UNSUPPORTED -> falha de capacidade se obrigatório;
                                   inconclusivo se stress opt-in

case.expected = NO_MATCH:
    result = MATCH -> FAIL_FALSE_POSITIVE
    result = NO_MATCH -> PASS
    result = LIMITED -> não demonstrou negativo, INCONCLUSIVE

case.expected = UNKNOWN:
    result = MATCH -> validar testemunho; se inválido FAIL
    result = NO_MATCH -> não afirmar completude, UNVERIFIED
    result = LIMITED -> INCONCLUSIVE
```

Para unificação, usar UNIFIED/NO_UNIFIER com a mesma política.
Um sucesso com testemunho inválido é sempre erro, mesmo em hardware
fraco. Um caso UNKNOWN pode fornecer teste de soundness aprovado,
sem validação de completude; registrar ambas as propriedades
separadamente. Nunca contar desconhecido como PASS completo.

### 13.3 Correção das verificações originais

- unify(e,e): manter, mas exercitar também termos com Vars, Lambda
  suportada, n-ários e limites conhecidos.
- unify(a,b) vs unify(b,a): tratar status e existência de solução,
  não exigir escolha idêntica de bindings.
- instantiate_term(lift(a),u): comparar via AST independente; se o
  lift não cria Vars, testar unificação verdadeira separadamente.
- canonical_unify: guardar ca/cb; validar contrato pós-canonicalização
  com reference_equal, não recomputar expand(simplify(...)) várias
  vezes para imprimir a mesma falha.
- match_pattern -> instantiate: comparar instância com E original,
  não apenas re-casar.
- template identity: verificar a regra aplicável e o contexto; se
  rewrite_first informa no-op separadamente, aceitar conforme
  contrato, não marcar automaticamente NO_MATCH.
- pythagorean: construir entradas positivas intencionalmente e
  comparar R01–R08. Evitar equivalente como único oráculo.
- test_negatives: mover teto de aridade para capability/stress;
  mover teste de 1/2 para canonicalização; manter regressivos reais.
- occurs-check: substituir repetição idêntica por família U11–U19,
  com estado inicial e estrutura variando de modo independente.

### 13.4 Testar o adaptador C++/referência

A diferença de serialização pode causar falsos bugs. Fazer roundtrip
de ASTs:
- referência -> CAS -> referência;
- verificar tags/identidades/ordem/racionais;
- registrar normalização de construtores explicitamente;
- marcar fixture como não materializável no modo raw quando não
  há API correspondente; não forçar teste enganoso.

Para comparar bindings, converter chaves de Var e valores de termos
preservando namespace/identidade. Não depender da ordem de iteração
de mapas. Se o matcher usa representação interna diferente (por
ex. agrupamento AC como sequência), adaptar semanticamente e testar
reconstrução do sujeito/contexto.

## 14. Infraestrutura e orçamento de ROM/RAM

Separar CI de correção, campanha de descoberta e benchmark.

### Host/CI

- Smoke determinístico em cada commit.
- Campanha normal com seeds fixas e corpus de regressões.
- Campanhas rotativas com seeds distintas em execução noturna,
  mantendo seed + AST de cada falha.
- Sanitizers de memória/UB no host; rodar também uma build otimizada
  para detectar divergências dependentes de otimização.
- Compilar e executar com toolchains representativas quando
  disponíveis. Não presumir paridade entre GCC/Clang/arquiteturas.
- Coverage instrumentado e mutation testing fora da build release.
- Isolar casos pesados (subprocesso com timeout, memória e log).
  Um timeout externo pode ser inconclusivo; um crash reproduzível
  em entrada válida é falha de runtime, não simples NO_MATCH.
- Limitar bytes de logs/corpus/minimização para campanhas longas.
- Separar teste de consumo de ROM: construir release com mesma
  toolchain, flags, features e seções; comparar .text, .rodata,
  dados inicializados relevantes e tamanho final.

### Alvo embarcado

- Executar regressões compactas exportadas (sem Python).
- Configurar orçamento de passos, profundidade, nós e memória
  compatível com hardware; ter watchdog para recuperar de
  execução inconclusiva.
- Não realizar benchmark heavy/extreme automaticamente no alvo.
- Falta de RAM/time budget deve ser status distinguível de ausência
  de match, sempre que o contrato/diagnóstico permitir.
- Para resets de watchdog sem causa observável, registrar
  ABORTED_UNCLASSIFIED; repetir pequeno caso depois de recuperar.
- Se falha de alocação é simulada, verificar integridade do alocador,
  bindings e ASTs; reexecutar M01, A13 e U17 quando suportados.
- Manter oráculos de alta memória no host; o alvo retorna ASTs/bindings
  compactos ou hashes + dumps de falha para validação externa.
  Hash sozinho não prova igualdade; comparar AST quando necessário.

Não adicionar tabelas gigantes, dependências externas ou diagnósticos
à ROM de produção só para rodar fuzzing. Pode existir uma build
instrumentada de testes. O código release precisa manter checagens
essenciais de integridade e limites, ainda que diagnóstico detalhado
esteja desativado.

### Distinção de falhas

| Resultado do runner | Interpretação |
|---|---|
| PASS | propriedade demonstrada no caso aplicável |
| FAIL_FALSE_POSITIVE | match/unificação incorreta ou testemunho inválido |
| FAIL_FALSE_NEGATIVE | caso positivo suportado rejeitado |
| FAIL_STATE | bindings/contexto corrompidos ou vazamento entre chamadas |
| FAIL_RUNTIME | crash, UB, corrupção, stack overflow não previsto |
| FAIL_CAPABILITY | feature/limite obrigatório não atendido |
| LIMITED | orçamento interno em stress opt-in |
| LIMITED_EXTERNAL | processo interrompido por budget externo confirmado |
| ABORTED_UNCLASSIFIED | reset/encerramento sem causa confirmada |
| UNVERIFIED | oráculo inconclusivo para a propriedade (ex. completude) |
| SKIP_UNSUPPORTED | feature não anunciada e não requerida |

Nunca suprimir um erro matemático porque a campanha é heavy.
Se o motor retornou MATCH/UNIFIED, o testemunho precisa ser válido.
Explicitar diferença entre testes incompletos e regressões de
correção; acompanhar contagem de casos não classificados.

## 15. Roadmap para implementar a suíte antes do matcher

| Fase | Entrega | Critério de saída |
|---|---|---|
| 0 | contrato/matriz de capacidades | modos, identidade e limites explícitos |
| 1 | AST neutra + adaptador + regressões P0 | roundtrip validado e negativos do oráculo |
| 2 | comparador estrutural/AC + oráculo sintático | testemunhos verificados sem chamar produção |
| 3 | positivos construídos, negativos rotulados e AC-atom | falsos positivos e negativos detectáveis |
| 4 | oracle AC-group pequeno + backtracking/rollback | A13/A15 e casos de multiplicidade passam ou feature marcada |
| 5 | occurs-check indireto e unificação bilateral | U01–U28 conforme capacidade |
| 6 | escopo/Lambda e rewrite | fixtures L/R e regras de contexto |
| 7 | fuzz reproduzível, metamorfismo, shrinking | falha vira fixture mínima automaticamente |
| 8 | mutation testing isolado | mutantes P0 relevantes mortos |
| 9 | stress, telemetria, sanitizers, CI | limites distinguíveis de bugs e relatórios de cobertura |
| 10 | medir e otimizar produção visando ROM | mesma suíte, build comparável, sem regressões |

O algoritmo de produção pode usar backtracking, unificação,
hashes estruturais, índices, DAGs ou outras estratégias. A suíte
não deve ser acoplada a uma delas. Otimizar após os contratos e
casos fundamentais serem estáveis.

### Definition of Done

- [ ] Matriz de capacidades versionada, incluindo política AC/ACU,
      função customizada, escopo, aridade e limites.
- [ ] Oráculo estrutural independente, testado com negativos próprios.
- [ ] Oráculo de matching pequeno e unificação sintática operacional.
- [ ] Soundness de cada MATCH/UNIFIED verificada por reconstrução
      independente, sem circularidade.
- [ ] Positivos conhecidos e negativos classificados por prova/oráculo.
- [ ] Regressões determinísticas M/A/U/L/R/T aplicáveis executadas.
- [ ] Backtracking observado, rollback e ciclos indiretos exercitados.
- [ ] Determinismo entre replay/builds testado.
- [ ] Canonicalização e funções semânticas validadas em camada distinta.
- [ ] Logs suficientes para replay sem seed e minimização automática.
- [ ] Mutation testing real com relatório de sobreviventes e inconclusivos.
- [ ] Smoke/normal/heavy/extreme rotulados, limites não contam como PASS.
- [ ] Testes/geradores externos não aumentam ROM da build release.
- [ ] Métricas de sucesso por propriedade, não apenas total agregado.

## 16. Orientação para a IA que vai implementar

Começar lendo os contratos e APIs reais de pattern_match.hpp,
Expression/Term/TermPattern, lift, instantiate, unify e rewrite_first.
Inspecionar também ferramentas e layout de testes existentes. Se a
API divergir de alguma proposta deste documento, definir o que é
contrato atual, feature futura e bug real. Não alterar a semântica
do motor apenas para fazer passar um teste mal classificado.

Priorizar as invariantes P01/P02/P04/P06/P07. Criar o oráculo e as
fixtures antes de implementar otimizações, e demonstrar que o
harness mata mutantes deliberados. Primeiro rodar testes básicos em
host; só então aumentar corpus, aridade e profundidade. O teste
que detectou um bug deve persistir como regressão fixa.

### Limites desta entrega

Documento de projeto e especificação, não patch do repositório.
A análise foi realizada sobre o harness enviado, sem compilar
o CAS real ou consultar sua implementação interna. O código Python
de referência foi extraído e executado: 33 fixtures de matching,
34 verificações de unificação (incluindo inversões) e 64 positivos
gerados passaram, além de asserções de teste do oráculo e de
orçamento. Esses resultados validam o exemplo no fragmento descrito,
não o matcher de produção, nem todo o espaço de expressões.
Stress pesado, campaign mutation real e consumo de ROM/RAM do CAS não
foram executados ou medidos. Todos os números de orçamento e perfis
são propostas para calibração no hardware.

