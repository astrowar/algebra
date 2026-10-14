# `algebra` (C++20) — Revisão de fundamentos, plano de refatoração e estratégia de testes

**Tipo:** documento de engenharia / plano de execução e critérios de aceitação  
**Base analisada:** `API Reference` fornecida pelo projeto (`Pasted markdown.md`, 2.078 linhas)  
**Escopo:** fortalecer a **Part I — Basic Algebra** sem perder as garantias da **Part II — Equality & Proof Engine**.  
**Status:** proposta técnica; **não** é diagnóstico de bugs confirmados em arquivos `.hpp`, pois somente a referência da API foi disponibilizada.

> **Princípio diretor:** é melhor recusar uma transformação e conservar a semântica do que retornar uma expressão aparentemente mais simples, porém matematicamente incorreta. `Unknown` é uma resposta legítima e necessária no sistema de provas.

## 0. Resumo executivo

O projeto já oferece parser, árvore de expressões, números inteiros/racionais/reais, `simplify`, `expand`, `replace`, `canonicalize`, `match`, `solve`, `derivative` e um motor sofisticado de igualdade com políticas de domínio, verificações exatas, busca por contraexemplos, limites de recursos, traces e certificados. O principal desequilíbrio é arquitetural: a **Part II** possui infraestruturas matemáticas rigorosas que ainda não são fundações reutilizáveis da **Part I**.

**Prioridades, nesta ordem:**

1. Fixar a semântica matemática e estabelecer uma suíte de regressão da versão atual.
2. Tornar a representação de expressões segura para compartilhamento e fácil de consumir na API pública.
3. Centralizar domínio, hipóteses, exatidão e semântica de funções **antes** de introduzir mais regras de simplificação.
4. Compartilhar o núcleo de polinômios/funções racionais entre álgebra e provas.
5. Distinguir normalização estrutural, simplificação algébrica e reescrita matemática.
6. Completar `expand` (potências inteiras), acrescentar `collect`/`factor` incrementalmente e melhorar `solve`.
7. Migrar a Part II por adaptadores, preservando os contratos de correção, certificados e limites.

**Não fazer inicialmente:** implementar `FullSimplify` global, CAS complexo, integração geral, fatoração multivariada avançada, Gröbner ou e-graphs. Essas etapas dependem das invariantes anteriores.

### 0.1. Fatos da documentação versus propostas

| Aspecto | Descrito pela API existente | Alteração proposta |
|---|---|---|
| `Expr` | Árvore mutável `unique_ptr`, `Add`/`Mul` binários, `Sub` primitivo | Handle de valor + nós internos imutáveis; `Add`/`Mul` n-ários |
| `Rational` | `int64_t`, normalização de `p/q`, comparação por produtos cruzados | Overflow verificado em **todas** as operações; caminho futuro para BigInt |
| `simplify` | Uma passagem bottom-up; coleta termos, identidades, folds | Pipeline em camadas + contratos de domínio e contexto |
| `expand` | Distribui produtos, **não** expande `(x+y)^n` | Expansão polinomial esparsa, com orçamento e expoentes naturais |
| `canonicalize` | Flatten/sort/identidades, sem eliminar singularidades declaradas | Canonicalizador central comum; auditar domínios ocultos em `Apply` |
| `match` | Matching posicional estrito, sem comutatividade | Matching estrutural preservado; regras de reescrita com contexto e estratégia |
| Polinômios | `CoefficientMap` exato em `detail::polynomial`, Part II | Módulo interno compartilhado para Part I e Part II |
| Domínio | Guardas extraídas da árvore **original** na Part II | `MathContext`/`DomainInfo` reutilizáveis por transformações |
| `solve` | `roots: vector<string>` | Soluções simbólicas `Expr`, status separados e condições |
| Provas | `Equal/NotEqual/Unknown`, testemunha exata, certificados, budget | Preservar rigorosamente durante e após a migração |

### 0.2. Restrições e não objetivos

- Preservar **C++20**, estilo **header-only** e `namespace algebra` para a API pública.
- Deixar implementação interna em `algebra::detail` (os nomes das áreas podem mudar).
- Não quebrar sem necessidade `parse`, `simplify`, `check_equality`, `equals`, `verify_result` nem a verificação já existente.
- Real/racional/inteiro: priorizar **matemática real exata** com `int64_t` verificado; o domínio complexo e IEEE-754 permanecem explicitamente reservados/opt-in.
- Testes com base no contrato matemático, evitando comparar texto formatado como único oráculo.
- Na migração, qualquer alteração no formato/semântica de certificados deve atualizar e versionar adequadamente o protocolo matemático.

---

## 1. Diagnóstico detalhado dos fundamentos

### P01 — `Expr` mutável, move-only e exclusivamente arbórea (**crítico / estrutural**)

**Evidência na API:** `Expr` expõe `num`, `name`, `op`, `lhs`, `rhs`, `args` públicos; utiliza `unique_ptr<Expr>` e `clone()`; `Add` e `Mul` são binários; `Apply` recebe vetor de argumentos.

**Problema:** duplicação de subárvores, ergonomia ruim com `std::move`, invariantes mutáveis por consumidores, reordenação custosa, muitas estruturas binárias profundas. O matcher e a canonicalização precisam percorrer e reempacotar nós; a superfície pública permite criar árvores inválidas, por exemplo `Op::Pow` sem `rhs`.

**Solução em duas migrações:**

1. Introduzir `detail::Node` imutável e uma `Expr` pública copiável como *handle* leve (inicialmente `shared_ptr<const Node>`). Representar argumentos por vetor contíguo ou small-vector, sem exigir hash-consing global.
2. Após estabilizar os testes, avaliar `NodeId` + arena, interning, cache de hash/altura/tamanho, utilizando medições reais. Não assumir que shared pointers são sempre mais rápidos.

**Modelo sugerido:**

```cpp
namespace algebra {
class Expr {
public:
    Expr(const Expr&) noexcept = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(const Expr&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;

    // Observadores; nenhuma mutação direta de nó.
    [[nodiscard]] NodeKind kind() const noexcept;
    [[nodiscard]] std::size_t hash() const noexcept;
    [[nodiscard]] std::string str() const;
private:
    std::shared_ptr<const detail::Node> node_;
    explicit Expr(std::shared_ptr<const detail::Node> n);
};
}
```

**Invariantes:** todo nó é válido; filhos imutáveis; `hash(a)==hash(b)` **não** implica igualdade; igualdade estrutural verifica conteúdo. Compartilhar um nó não autoriza sua mutação. Evitar ciclos de referências.

**Compatibilidade:** oferecer sobrecargas/adapter para a API legado com `unique_ptr` durante a transição. Não manter dois motores matemáticos independentes permanentemente.

### P02 — Semântica de domínio não integrada à Part I (**crítico / correção**)

**Evidência:** Part II lê guardas da árvore original (`NonZero`, `Positive`, `NonNegative`) e oferece `SameDomain`/`CommonDomain`; `simplify` e `canonicalize` são operações independentes da Part II. A documentação afirma preservar singularidades e restringe `a-a -> 0` a `a` sem divisões, condição insuficiente para funções parciais.

**Contraexemplos:**

| Entrada | Forma tentadora | Condição que NÃO pode desaparecer |
|---|---|---|
| `x/x` | `1` | `x != 0` |
| `(x^2-1)/(x-1)` | `x+1` | `x != 1` |
| `log(x)-log(x)` | `0` | `x > 0` sobre os reais |
| `sqrt(x)-sqrt(x)` | `0` | `x >= 0` |
| `0*(1/x)` | `0` | `x != 0` |
| `tan(x)*0` | `0` | `cos(x) != 0` |

**Solução recomendada:** escolher **um contrato explícito** antes de expandir o conjunto de regras.

- `simplify(expr)` — modo conservador: retorna `Expr` apenas quando a equivalência **inclui o domínio**. Se não houver forma de representar a restrição, preserva a expressão ou a subexpressão parcial.
- `transform(expr, ctx, policy)` — API ampliada: pode retornar `value` e `conditions`, declarando se a transformação vale somente no domínio comum, ou produzir internamente um nó `Restricted(value, predicate)` cuja semântica faz parte do tipo.
- `check_equality` **sempre** valida guardas do argumento original, mesmo se houver normalização posterior.

```cpp
struct TransformResult {
    Expr value;
    Conditions required_conditions;
    TransformStatus status; // Complete / Conditional / Unsupported / ResourceLimit
};
```

**Não escolher duas representações canônicas concorrentes para domínio**: se `Restricted` existir, especifique propagação e comparação; se usar apenas `TransformResult`, faça `simplify(Expr)` permanecer estrito.

**Importante:** `log(x)-log(x)` não é equivalente a `0` com a política `SameDomain` na base real sem hipótese; com `x>0`, pode ser simplificado com segurança. `sin²+cos² -> 1` é uma identidade segura na matemática real exata. `sqrt(x²) -> abs(x)` é válida em domínio real; `-> x` requer `x>=0`.

### P03 — Canonicalização parcialmente sobreposta à simplificação (**alto**)

**Evidência:** `canonicalize` normaliza associatividade/comutatividade e identidades; `simplify` também faz flatten, combinação e ordenação. A ordem das operações pode levar a representações conflitantes.

**Solução:** uma única rotina `normalize_structure` como responsabilidade dos construtores e canonicalizador, e uma rotina `normalize_algebraic` para coleta de termos/potências. Uma regra nunca deve ficar implicitamente duplicada em ambos. `canonicalize` deve ser *idempotente*, determinística e terminar.

- `Add`/`Mul` n-ários com ordem **total estrutural**, não `print()`-based; `Apply` conserva ordem.
- Tratar `Sub` e `Div` legados como nós sintáticos ou convertê-los para `Add`/`Mul`/`Pow` após congelar a análise do domínio.
- A operação `x^0`, quando `x=0` for possível, depende da convenção adotada para `0^0`; não simplificar sem documentar a política.
- Operadores com efeitos (`FunctionSemantics::pure=false`) não podem ser reordenados ou eliminados como funções matemáticas puras; o contexto deve distinguir expressão matemática de efeitos de avaliação.

### P04 — Aritmética exata limitada a `int64_t` (**crítico / correção**)

**Evidência:** `Rational` usa numerador/denominador `int64_t`, promove tipos em `NumValue` e compara racional por produtos cruzados; Part II já limita a extração polinomial quando ocorreria overflow.

**Riscos:** overflow em `a*d` ou `b*c`, em `INT64_MIN` ao negar, em `lcm/gcd`, na redução do denominador e na conversão de `Rational` para `int`. **A documentação não permite afirmar que esses bugs existem**, apenas que devem ser auditados e testados.

**Solução:** operações exatas devem produzir (i) resultado matematicamente correto ou (ii) erro/limite explícito, **nunca wraparound/UB**. Usar cancelamento cruzado por GCD antes de multiplicar, aritmética checada ou `__int128` onde disponível (com fallback portável). Posteriormente permitir `boost::multiprecision::cpp_int` para valores grandes. Manter um caminho `SmallRational`/`constexpr` quando útil; BigInt pode sacrificar compile-time evaluation.

**Tipos `Real`/`double`:** não promovê-los silenciosamente para provas exatas; `2` e `2.0` podem comparar como valores numéricos na API atual, mas isso **não obriga** que tenham a mesma identidade estrutural. Definir política para `NaN`, `inf`, `-0.0`, domínio e tolerâncias; desabilitar ou isolar prova sob IEEE-754 até haver semântica formal.

### P05 — Parser e representação misturam sintaxe com semântica (**médio/alto**)

**Evidência:** parser recursive descent, `-x^2` interpretado como `-(x^2)`, `^` associativo à direita, multiplicação implícita, `name(` desambiguado por conjunto de variáveis, números decimais como `Real`.

**Riscos:** ambiguidade entre `x(y+1)` e `f(x)`, arredondamento de `0.1`, precedência de `-2^2`, explosão de profundidade em entradas maliciosas. O parser deve preservar a entrada até o núcleo declarar a política de avaliação.

**Solução:** testes de gramática e ida-e-volta `parse(print(e))` **somente** para o subconjunto garantido como parseável; idealmente adicionar `to_source_string(e)` separado da impressão humana. Limitar profundidade/comprimento da entrada. Documentar que `1/3` são dois tokens com divisão, enquanto `0.333` já é inexato na API atual.

### P06 — Polinômios duplicam trabalho conceitual (**alto / arquitetura**)

**Evidência:** `simplify` usa chave de monômio; `detail::solve` extrai vetor de coeficientes; Part II oferece `detail::polynomial::CoefficientMap` multivariável esparso com aritmética exata e proteção de overflow.

**Solução:** promover o núcleo de polinômios para `detail::algebraic` dependido por Part I e Part II (dependências lógicas, sem tornar a Part I dependente do motor de provas). Expor internamente operações `add`, `mul`, `pow_nonnegative`, `derivative`, `degree`, `coefficient`, `divrem`, `gcd` progressivamente. Guardar coeficientes exatos e monômios normalizados; recusar funções não polinomiais e expoentes simbólicos.

**Atenção:** não transformar `sin(x)` em variável formal sem uma política explícita de átomos algébricos. Esse atalho pode produzir afirmações erradas sobre identidades funcionais.

### P07 — `expand` não trata potências inteiras (**alto / função básica**)

**Evidência:** distribui produtos, não expande `(x+y+z)^2`.

**Solução:** converter a expressão para polinômio esparso e usar exponenciação por quadrados para potências `n >= 0` sob limite de grau, monômios e operações. Para casos fora do domínio de conversão, manter a estrutura ou registrar `Unsupported`/`ResourceLimit`. Nunca expandir `pow(sum,n)` se `n` não for inteiro não negativo sem regras adicionais.

### P08 — Matcher sem camada unificada de reescrita (**alto**)

**Evidência:** `match` suporta variáveis de padrão repetidas, matching estritamente posicional; Part II mantém regras elementares condicionais próprias.

**Solução:** conservar `match` como primitivo determinístico; introduzir `Rule`, `RuleSet`, `rewrite_once`, `rewrite_fixed_point`, context guards e registro da regra aplicada. Estratégias `BottomUp`/`TopDown` com limites de passos, tamanho e profundidade. Implementar matching AC apenas quando necessário, com orçamento explícito para evitar busca combinatória. Regras `a(b+c)->ab+ac` e sua inversa não devem competir sem estratégia/custo.

### P09 — `simplify` não possui busca controlada nem função de custo configurável (**alto/médio**)

**Evidência:** uma passagem bottom-up e conjunto fixo de regras. Não é `FullSimplify` e não precisa ser chamado assim.

**Solução:** dois níveis públicos: `simplify` rápido, deterministicamente idempotente, e `full_simplify` **futuro**, com geração limitada de candidatos e `ComplexityFunction` (nós, divisões, custo de avaliar, etc.). Não reverter toda forma para a de menor número de caracteres; custo deve ser configurável. Memoização com chave contendo expressão, contexto, semântica numérica e versão das regras.

### P10 — `solve` armazena raízes em strings (**médio**)

**Evidência:** `SolveResult{bool solved, vector<string> roots, string method}`, método para grau 0/1/2 e raízes racionais de graus superiores.

**Problema:** não é possível compor raízes simbolicamente sem fazer `parse` de texto renderizado; `bool solved` não distingue vazio, total e inconclusivo.

**Solução:** tipo `SolutionStatus{Finite, All, None, Partial, Unknown}`; `vector<Expr> roots`, `Conditions`, `method`. Manter o resultado legado por adaptação temporária, nunca fazer prova sobre strings. Não introduzir automaticamente soluções complexas se o domínio configurado for real.

### P11 — Relação entre provas, simplificador, certificados e serialização (**crítico de regressão**)

**Evidência:** `Equal/NotEqual/Unknown`, `NotEqual` somente por testemunha verificada, `Certificate` versionado, verificador independente, `EvidenceMode` e orçamento global compartilhado. O trace registra snapshots como strings interning para exibição.

**Solução:** a migração não deve mudar o significado de um certificado existente. Re-verificar contra as expressões **originais**, `EqualityContext`, política de domínio e versões; diferenciação clara entre trace explicativo e prova verificável. Se uma nova forma canônica for usada, atualizar schema/versão semântica ou garantir equivalência de interpretação por checker compatível. Nunca usar `hash`, string de impressão, discrepância canônica ou diferença de produtos cruzados como prova isolada de `NotEqual`.

### P12 — API pública pouco ergonômica (**médio**)

**Evidência:** `parse(...)` e `simplify(unique_ptr<Expr>)`, fábricas retornam `unique_ptr`.

**Solução:** `Expr` por valor, operadores sobrecarregados, `symbol("x")`, `expand(const Expr&)`, `derivative(const Expr&,Symbol)`, `solve(...)` e `check_equality(...)`. Header único opcional `<algebra/algebra.hpp>`. Criar adaptadores legados para migração sem duplicar matemática.

---

## 2. Contratos matemáticos obrigatórios (escrever antes do código)

### C1. Universo e interpretação

Escopo inicial: variáveis reais, aritmética exata quando todos os operandos são inteiros/racionais; funções matemáticas com semântica registrada; funções desconhecidas podem ter domínio desconhecido. `IEEE754` não usa teoremas de álgebra real por padrão. Domínios complexos ficam fora de escopo.

### C2. Igualdade de funções parcialmente definidas

`SameDomain`: as duas expressões devem coincidir **em valor e domínio** relativo ao universo de hipóteses. `CommonDomain`: precisam coincidir onde **ambas estão definidas**, e o domínio comum precisa ser não vazio (ou retornar `Unknown` caso isso não possa ser demonstrado). Não confundir os dois contratos.

### C3. Transformação

Cada regra indica `Unconditional`, `RequiresProof(predicate)` ou `CarriesCondition(predicate)`; a aplicação só é válida depois de provar seus requisitos ou conservar explicitamente a restrição. Se houver insuficiência de informação: não reescrever ou retornar status `Unsupported/Unknown` — nunca afirmar uma equivalência irrestrita.

### C4. Canonicalização

Determinística, idempotente, terminante, estável quanto à ordem de átomos e sem alterações ocultas de domínio. A canonização estrutural **não precisa** expandir ou fatorar. Operações não comutativas (`Apply`, chamadas posicionais) nunca são reordenadas.

### C5. Resultado exato

Aritmética exata deve usar tipos exatos e falhar controladamente nos limites. Não provar igualdades exatas usando `double` aproximado. Semântica de `0^0`, divisão por zero, `log`, `sqrt`, `tan`, funções desconhecidas e números não finitos deve estar documentada.

### C6. Correção das provas

`Equal` exige caminho de prova auditável; `NotEqual` exige testemunha exata verificada conforme contexto e política; `Unknown` representa incompletude. Um certificado `Verified` nunca pode depender de heurística sem validador independente. Regras elementares sem checker continuam `Unsupported` na verificação do certificado.

---

## 3. Arquitetura-alvo e dependências

```text
Public API (Expr, Symbol, parse, expand, simplify, solve, check_equality)
       |
       v
Core (Node imutável, hashing, construção, parser, printer)
       |
       +---- Numeric (SmallRational, checked arithmetic, opcional BigInt)
       |
       +---- Semantics (FunctionRegistry, MathContext, DomainInfo, predicates)
       |
       +---- Algebraic (SparsePolynomial, RationalForm, conversores)
       |
       +---- Rewrite (patterns, rules, condições, budgets)
       |
       v
Transforms (canonicalize, collect, expand, factor, simplify, derivative)
       |
       v
Proof engine (tiers, witnesses, certificates, independent verifier)
```

**Direção de dependência:** Core e Semantics **não dependem** de Proof; Algebraic não depende de Equality; Proof depende dos módulos anteriores. As APIs simples não devem incluir cabeçalhos pesados de provas. Mantém a vantagem documentada da Part I independente.

**Separação representação/avaliação:** operações sintáticas `Sub`/`Div` podem sobreviver no parser e na API legado; o núcleo semântico escolhe a forma interna **somente após fixar domínio original**. `print` de apresentação e serialização determinística de AST têm responsabilidades distintas.

---

## 4. Execução incremental, testes e critérios de saída

**Legenda de estados:**

- **BASELINE:** deve compilar/executar sobre a API **documentada hoje**.
- **TARGET:** contrato desejado para uma etapa futura; pode **não compilar ainda** com os headers atuais.
- **PROPERTY:** propriedade verificada com expressão gerada/fuzzing sob domínios controlados.
- **SAFETY:** um resultado `Unknown`, `Unsupported` ou `ResourceLimit` é aceito quando não se pode demonstrar a resposta; **nunca** um resultado errado.

**Oráculos recomendados:** (a) comparação estrutural normalizada; (b) `check_equality`/`verify_result` para prova independente, observando a política de domínio; (c) avaliação exata em valores racionais dentro do domínio; (d) invariantes da AST; (e) não depender exclusivamente da saída de `print`.

### Etapa 0 — Congelamento da versão de referência e instrumentação

**Meta:** estabelecer o comportamento atual e impedir regressões silenciosas.

**Entregáveis:** branch/tag baseline; conjunto de testes `baseline_part1.cpp` e `baseline_part2.cpp`; CTest; ASan/UBSan; benchmark com tempos e memória registrados, sem limites de performance arbitrários.

| ID | Teste | Estímulo | Resultado exigido |
|---|---|---|---|
| E0-01 | Parser, prioridade | `-x^2` | AST `Neg(Pow(x,2))` |
| E0-02 | Parser, associatividade | `x^y^z` | AST `Pow(x,Pow(y,z))` |
| E0-03 | Parser, implicit mul | `x(y+1)` | AST com `Mul`, não `Apply` |
| E0-04 | Parser, chamada | `f(x,y)` | `Apply(f,[x,y])` na sintaxe suportada |
| E0-05 | Exatidão simples | `Rational(2,4)` | `1/2` |
| E0-06 | Simplificação | `2+x+x+x*x` | algebraicamente igual a `x²+2x+2` |
| E0-07 | Expansão atual | `(x+1)*(x+2)` | `x²+3x+2` |
| E0-08 | Derivada | `x^3+2*x` | `3x²+2` |
| E0-09 | Solve atual | `x²-5x+6=0` | 2 e 3 são raízes verificadas |
| E0-10 | Prova polinomial | `(x+1)^2` vs `x²+2x+1` | `Equal`, certificado `Verified` |
| E0-11 | Domínio de divisão | `x/x` vs `1` em `SameDomain` | `NotEqual` **se** for encontrado witness verificável; caso contrário `Unknown`, nunca `Equal` irrestrito |
| E0-12 | Identidade estrutural | `x+1` vs `x+1` | `Equal`, certificação válida |

**Gate:** todos os testes baseline passam; falhas presentes no código atual tornam-se issues identificadas, não ajustes silenciosos de expectativa.

### Etapa 1 — Expression Core, imutabilidade e API simples

**Meta:** preservar semântica enquanto se troca a representação de dados; **não** alterar ao mesmo tempo os algoritmos do `simplify`.

| ID | Teste TARGET / PROPERTY | Resultado exigido |
|---|---|---|
| E1-01 | Criar `a=x+1`, `b=a*a`, `c=a*a`; destruir `a` | `b` e `c` continuam válidas; sem use-after-free |
| E1-02 | `Expr a=x+1; Expr b=a;` | Cópia O(1) do handle; mesma expressão, sem clonagem de subárvore |
| E1-03 | `x+y+z+w` | Um `Add` n-ário em forma normal; altura não cresce linearmente |
| E1-04 | `x*y*z` | Um `Mul` n-ário em forma normal |
| E1-05 | `x+y` / `y+x` | Mesmo formato normal para contexto real exato |
| E1-06 | `f(x,y)` / `f(y,x)` | Diferentes estruturalmente (chamada posicional) |
| E1-07 | Colisão de hash simulada | Hash igual **não** pode tornar árvores distintas iguais |
| E1-08 | Thread-safety: cópias e leitura concorrentes | Sem data races (`TSan` onde possível) |
| E1-09 | AST arbitrariamente aninhada perto do limite | Falha controlada, nunca stack overflow não tratado |
| E1-10 | Comparar legado ↔ novo em corpus fixo | Resultados matemáticos e políticas de domínio iguais |

**Gate:** Part I e Part II compilam pelo adapter; sem alterações no comportamento de provas; ASan/UBSan limpos; snapshots não dependem de ponteiros instáveis.

### Etapa 2 — Numeric Core e política de exatidão

**Meta:** eliminar resultados incorretos decorrentes de overflow e misturas numéricas.

| ID | Caso TARGET | Resultado exigido |
|---|---|---|
| E2-01 | `Rational(2,4)` | Numerador `1`, denominador `2` |
| E2-02 | `Rational(-2,-4)` | `1/2` |
| E2-03 | `Rational(1,-2)` | `-1/2`; denominador sempre positivo |
| E2-04 | `1/2+1/3` | `5/6` exato |
| E2-05 | `1/2*2/3` | `1/3` exato |
| E2-06 | `INT64_MAX/1 + 1` | BigInt correto **ou** erro/limite controlado; jamais wraparound |
| E2-07 | `INT64_MIN` negado | Exato representável em BigInt ou erro controlado; jamais UB |
| E2-08 | Comparação de grandes frações quase iguais | Ordenação exata sem overflow por produto cruzado |
| E2-09 | `1/0` / `Rational(0,0)` | Erro explícito com tipo/documentação definidos |
| E2-10 | `2` versus `2.0` | Semântica numérica definida; provas exatas com `Real` recusadas/conservadoras |
| E2-11 | `NaN`, `inf`, `-0.0` | Resultado documentado (rejeição ou semântica IEEE opt-in); sem provas exatas |
| E2-12 | 1.000 frações aleatórias pequenas | Identidades `(a+b)-b=a` e `a/b*b=a` para `b!=0` |

**Gate:** todas as operações de `Rational` passam com UBSan; o motor de provas nunca usa double como testemunha de desigualdade exata. Atualizar performance baseline antes de introduzir BigInt.

### Etapa 3 — Mathematical Semantics / Domain / Context

**Meta:** uma única fonte para semântica de funções, domínio, hipóteses e pureza.

| ID | Expressão | Política/hipótese | Resultado exigido |
|---|---|---|---|
| E3-01 | `x/x -> 1` | `SameDomain`, sem `x!=0` | Proibir substituição sem guard; ou devolver `1` com `x!=0` explícito |
| E3-02 | `(x²-1)/(x-1) -> x+1` | `SameDomain` | Guard `x!=1` preservado |
| E3-03 | `log(x)-log(x) -> 0` | `SameDomain`, sem hipóteses | Não retornar zero irrestrito |
| E3-04 | `log(x)-log(x) -> 0` | contexto `x>0` | Zero permitido |
| E3-05 | `sqrt(x²) -> abs(x)` | `x` real | Identidade suportada |
| E3-06 | `sqrt(x²) -> x` | `x>=0`, real | Permitido somente sob hipótese |
| E3-07 | `0*(1/x) -> 0` | `SameDomain`, sem hipótese | Impedir perda de `x!=0` |
| E3-08 | `tan(x)*0 -> 0` | `SameDomain` | Impedir perda de `cos(x)!=0` |
| E3-09 | `sin²(x)+cos²(x) -> 1` | `x` real | Transformação segura |
| E3-10 | `f(x)-f(x)` | `f` desconhecida/impura | Não eliminar sem semântica/pureza adequada |
| E3-11 | `x/x` vs `1` | `CommonDomain` | `Equal` se domínio comum comprovadamente não vazio |
| E3-12 | `x/x` vs `1` | `SameDomain` | `NotEqual` via witness, ou `Unknown`; nunca `Equal` irrestrito |
| E3-13 | Assumptions contraditórias | `x>0, x<0` | Contexto inválido ou domínio vazio explicitamente tratado |
| E3-14 | `log(x*y)` | sem hipóteses | Não expandir para `log(x)+log(y)` irrestritamente |
| E3-15 | `log(x*y)` | `x>0,y>0` | Reescrita válida |

**Gate:** o motor de igualdade reaproveita o analisador compartilhado e mantém as invariantes `SameDomain`, `CommonDomain`, witness e `Unknown`.

### Etapa 4 — Canonicalização estrutural e normalização algébrica

**Meta:** forma normal única, sem ciclos de regras nem ambiguidades.

| ID | Teste TARGET / PROPERTY | Resultado exigido |
|---|---|---|
| E4-01 | `canonicalize(canonicalize(e))` | Mesmo AST de `canonicalize(e)` (idempotência) |
| E4-02 | Permutar `x+y+z` | Mesma forma normal para todas as permutações |
| E4-03 | Permutar `x*y*z` | Mesma forma normal |
| E4-04 | `2*x+3*x` | Forma algébrica `5*x` |
| E4-05 | `x*x*x` | Forma `x^3` quando semanticamente segura |
| E4-06 | `x²*x³` | `x^5` para `x` real, expoentes naturais |
| E4-07 | `f(a,b)` | Ordem dos argumentos preservada |
| E4-08 | `a-(b+c)` versus `a-b-c` | Equivalência algébrica, sem depender da associação do parser |
| E4-09 | `log(x)-log(x)` | Conservação de domínio pelo normalizador estrito |
| E4-10 | `0*(1/x)` | Conservação de domínio pelo normalizador estrito |
| E4-11 | Cada transformação reduz métrica de normalização | Sem loop em corpus gerado |
| E4-12 | 10.000 ASTs pequenas geradas | Idempotência, validade e limites de recursos |

**Gate:** `simplify` não deve depender de uma ordenação diferente daquela de `canonicalize`; o checker usa normalização determinística versionada.

### Etapa 5 — Unified Polynomial / Rational Core

**Meta:** retirar duplicação entre `simplify`, `solve` e `check_equality`.

| ID | Caso TARGET | Resultado exigido |
|---|---|---|
| E5-01 | `3*x²+2*x²+4*x+5*x` | Mapa `{x²:5,x:9}` |
| E5-02 | `(x+y)^3` | 4 monômios com coeficientes `1,3,3,1` |
| E5-03 | `x*y+y*x` | Um monômio `xy` com coeficiente 2 |
| E5-04 | Polinômio zero | Mapa vazio ou zero canônico único |
| E5-05 | `sin(x)` | Conversão polinomial falha sem coerção incorreta |
| E5-06 | `x^-1` | Conversão polinomial falha (racional, não polinômio) |
| E5-07 | `x^y` | Falha conservadora |
| E5-08 | Coeficientes overflow | Erro/limite explícito, nunca mapa incorreto |
| E5-09 | Conversão `Expr -> Poly -> Expr` | Identidade polinomial provada |
| E5-10 | `((x+1)/(x-1))` como racional | Numerador/denominador corretos + guard de domínio separado |
| E5-11 | `(P*Q)/Q` | Somente reduz com preservação de `Q!=0` |
| E5-12 | Part II: provas polinomiais pré-existentes | Mesmos veredictos e certificados verificáveis |

**Gate:** somente **uma** implementação de operações polinomiais exatas será mantida, com especializações por finalidade (e.g. vetores densos univariados para `solve`, convertidos a partir do núcleo comum).

### Etapa 6 — Expansão, coleta, fatoração e operações racionais

**Meta:** completar operações algébricas fundamentais sem colocar tudo em `simplify`.

| ID | Função / expressão | Resultado exigido |
|---|---|---|
| E6-01 | `expand((x+1)^3)` | `x³+3x²+3x+1` |
| E6-02 | `expand((x+y)^3)` | `x³+3x²y+3xy²+y³` |
| E6-03 | `expand((x+1)*(x+2))` | `x²+3x+2` |
| E6-04 | `expand((x+1)^0)` | Conforme política explícita para expoente zero/`0^0` |
| E6-05 | `expand((x+1)^(-1))` | Não gerar falsa expansão polinomial |
| E6-06 | `expand((x+1)^100000)` | Limite de recursos explícito; nada de OOM |
| E6-07 | `collect(a*x²+b*x+c*x²+d*x,x)` | `(a+c)x²+(b+d)x` (com variáveis tratadas simbolicamente) |
| E6-08 | `factor(x²+5x+6)` | `(x+2)(x+3)` (ou fatoração equivalente) |
| E6-09 | `expand(factor(P))` | Mesmo polinômio `P` para classe suportada |
| E6-10 | `together(1/(x-1)+1/(x+1))` | `2x/(x²-1)` com guardas preservados |
| E6-11 | `apart(2x/(x²-1),x)` | Frações parciais equivalentes no domínio relevante |
| E6-12 | `cancel((x²-1)/(x-1))` | `x+1` **com** condição ou manter forma estrita |

**Gate:** as novas operações usam o núcleo polinomial compartilhado, budgets e contratos de domínio; não criam provas pela mera igualdade de impressão.

### Etapa 7 — Pattern Matching e Rewrite Engine

**Meta:** regras parametrizadas, com condições, rastreáveis e limitadas.

| ID | Teste TARGET | Resultado exigido |
|---|---|---|
| E7-01 | Matching de `a+a` contra `x+x` | `a=x` |
| E7-02 | Matching de `a+a` contra `x+y` | Falha, salvo igualdade estrutural de `x/y` |
| E7-03 | `f(a,b)` contra `f(x,y)` | Bindings posicionais; sem ordenação |
| E7-04 | `x+0` e `0+x` | Normalização permite identificar regra de identidade |
| E7-05 | Regra `a*(b+c)` | Expansão correta, com binding n-ário/associativo documentado |
| E7-06 | Regra `abs(a)->a` condicionada a `a>=0` | Só dispara com prova da condição |
| E7-07 | Regras inversas expand/factor | Terminação por estratégia/budget, nunca loop ilimitado |
| E7-08 | Regra que aumenta exponencialmente AST | Recusa por `max_ast_nodes` |
| E7-09 | `max_rewrite_steps=0` | Sem passos de reescrita; status consistente |
| E7-10 | Log de regra aplicada | Captura id, condições e instantâneos estáveis |
| E7-11 | Testes de efeitos/função impura | Nenhuma reordenação/remoção indevida |

**Gate:** regras condicionais sem prova não disparam em modo estrito; orçamento compartilhado ou contabilização explicitamente vinculada ao pedido; matcher posicional existente segue funcionando.

### Etapa 8 — Simplificação determinística e busca opcional

**Meta:** um `simplify` rápido e estável; `full_simplify` como funcionalidade separada.

| ID | Teste TARGET / PROPERTY | Resultado exigido |
|---|---|---|
| E8-01 | `simplify(simplify(e))` | Idempotência estrutural da forma normal |
| E8-02 | `sin(x)^2+cos(x)^2` | `1` sobre reais |
| E8-03 | `(x²-1)/(x-1)` | Estrito não perde `x!=1` |
| E8-04 | `sqrt(x²)` | `abs(x)` (sobre reais) |
| E8-05 | `log(exp(x))` | `x`, sob domínio real estabelecido |
| E8-06 | `sin(x)^2+cos(x)^2 + 0` | Mesmo resultado independente da ordem de operações |
| E8-07 | Custos diferentes em `x³`/Horner | Formas candidatas são escolhidas conforme função de custo declarada |
| E8-08 | Cache com contexto `x>0` e sem contexto | Nunca reaproveitar simplificação condicional fora do contexto |
| E8-09 | Duas regras com ciclos potenciais | Não ultrapassar limites; status explícito se não estabilizar |
| E8-10 | Corpus comparado à Part II | Nenhum `Equal`/`NotEqual` errado; `Unknown` permitido |

**Gate:** `simplify` é estável, mensuravelmente eficiente; `full_simplify` não é ativado até ter limites e critérios de extração definidos.

### Etapa 9 — `solve`, derivadas e resultados simbólicos

**Meta:** resultados composicionais e semanticamente corretos.

| ID | Função / caso TARGET | Resultado exigido |
|---|---|---|
| E9-01 | `solve(x²-2,x)` em reais | `+sqrt(2)` e `-sqrt(2)` como `Expr` |
| E9-02 | `solve(x²+1,x)` em reais | `None`; não inventar raízes reais |
| E9-03 | `solve(0,x)` | `All` (quando expressão total) |
| E9-04 | `solve(1,x)` | `None` |
| E9-05 | `solve(log(x)-log(x),x)` | Solução `x>0`, nunca `All(Reals)` |
| E9-06 | `solve(1/x,x)` | `None`, com domínio `x!=0` |
| E9-07 | `verify_root` de expressão com singularidade | Avalia domínio antes da igualdade numérica |
| E9-08 | `derivative(x³+2x,x)` | `3x²+2` |
| E9-09 | `derivative(log(x),x)` | `1/x` com domínio apropriado, sem afirmar identidade de domínios sem contexto |
| E9-10 | `derivative(f(x),x)` com função desconhecida | Status/expressão derivada formal ou erro documentado, jamais tratar derivada como 0 |
| E9-11 | Substituir raiz simbólica no polinômio | Resultado provadamente zero sob domínio correto |

**Gate:** raízes são expressões reutilizáveis, e `Unknown/Partial/None/All` não se confundem. Testes de domínio e transformação das derivadas distinguem identidade de funções de igualdade de derivadas nos domínios relevantes.

### Etapa 10 — Migrar Part II, certificados, benchmarks e release

**Meta:** reaproveitar núcleos novos sem degradar correção, verificação independente ou ergonomia.

| ID | Teste TARGET / SAFETY | Resultado exigido |
|---|---|---|
| E10-01 | Igualdade estrutural | `Equal`, certificado verificável |
| E10-02 | Polinômios expandidos/fatorados | `Equal` com prova/checagem válida |
| E10-03 | Funções racionais iguais no domínio comum | `Equal` sob `CommonDomain` e não vazio |
| E10-04 | `x/x` vs `1`, `SameDomain` | Witness exata em `x=0` ou `Unknown`, **nunca `Equal`** |
| E10-05 | Duas expressões distintas (`x` vs `x+1`) | `NotEqual` só com witness reavaliada |
| E10-06 | Witness adulterada em certificado | `Rejected` |
| E10-07 | Certificado e query diferentes | `Rejected` |
| E10-08 | Schema ou semântica de certificado desconhecida | `Unsupported` |
| E10-09 | Certificado de regra sem checker independente | `Unsupported`, não `Verified` |
| E10-10 | `EvidenceMode::Off/Summary/Detailed` | Veredicto matemático independente do modo |
| E10-11 | Trace truncado | Veredicto inalterado; trace marcado incompleto |
| E10-12 | Budgets compartilhados esgotados | `Unknown(ResourceLimit)` quando a prova não concluiu |
| E10-13 | `max_tier` restrito | Pode diminuir completude, nunca causar prova falsa |
| E10-14 | Reuso de certificados antigos | Compatível/validado ou explicitamente `Unsupported`; nunca aprovação indevida |
| E10-15 | Compilação header-only, 2 TUs distintos | Sem múltipla definição ODR; sem necessidade de linkagem adicional |
| E10-16 | ASan/UBSan/TSan (onde possível) | Sem erros nas suítes e stress |
| E10-17 | Benchmark corpus congelado | Relatório memória, allocations, latência p50/p95, tamanho AST, custo dos includes |

**Gate final:** invariantes C1–C6 implementadas; todos os gates anteriores verdes; comparativo de performance anexado; sem regressão de certificados ou comportamento matemático não versionada.

---

## 5. Suíte de testes: organização e execução

### 5.1. Árvore sugerida

```text
tests/
  baseline/
    baseline_part1.cpp     # compilável com API documentada, sem Part II
    baseline_part2.cpp     # compilável com API documentada, provas
  contract/
    expr_core_test.cpp     # criar na etapa 1
    numeric_exact_test.cpp # criar na etapa 2
    domain_test.cpp        # criar na etapa 3
    canonical_test.cpp     # criar na etapa 4
    polynomial_test.cpp    # criar na etapa 5
    manipulation_test.cpp  # criar na etapa 6
    rewrite_test.cpp       # criar na etapa 7
    simplify_test.cpp      # criar na etapa 8
    solve_test.cpp         # criar na etapa 9
    proof_test.cpp         # criar na etapa 10
  property/
    generators.hpp         # AST válida + hipótese + seed + shrink
  fuzz/
    fuzz_parser.cpp
    fuzz_normalize.cpp
  performance/
    expressions.jsonl      # corpus fixo e seed reproduzível
```

**Atenção:** os arquivos concretos fornecidos no pacote complementar correspondem aos dois **testes baseline** e ao CMake básico; os testes TARGET nesta seção são **especificações de aceitação**, para serem codificados conforme a nova API for estabilizada. Não podem ser declarados como executáveis hoje sem o código-fonte do projeto.

### 5.2. Camadas de teste e oráculos independentes

- **Unitários:** semântica de um construtor, regra ou operação exata. Para `Rational`, comparar numerador e denominador reduzidos.
- **Integração:** parser -> AST -> canonicalizer -> manipulação -> proof engine -> verification.
- **Propriedades:** idempotência, associatividade e comutatividade **somente sob matemática real exata e funções puras**, preservação de domínio, round-trip polinomial, determinação do resultado sob limites de recursos.
- **Diferenciais:** comparar contra SymPy/Wolfram de forma opcional, escolhendo domínio/hipóteses equivalentes; diferenças geram diagnóstico, não verdade automática do oráculo externo.
- **Fuzzing:** bytes arbitrários para o parser, ASTs válidas geradas para transformação; sanitizers e limitação de tamanho/profundidade.
- **Metamórficos:** derivada da soma = soma de derivadas nos domínios relevantes; `expand(factor(P))=P`; simplificar duas vezes; substituição seguida de verificação.
- **Provas:** sempre executar o verificador **independente** dos certificados decisivos suportados; adulterar testemunhas/schema para garantir rejeição.

### 5.3. Exemplo de gerador de ASTs para property-based tests

```cpp
// Pseudocódigo: adapte aos novos construtores da etapa 1.
Expr gen_exact_polynomial(Rng& rng, int depth) {
    if (depth == 0) return rng.bool_() ? symbol("x") : integer(rng.in(-5, 5));
    switch (rng.in(0, 2)) {
        case 0: return gen_exact_polynomial(rng, depth - 1)
                    + gen_exact_polynomial(rng, depth - 1);
        case 1: return gen_exact_polynomial(rng, depth - 1)
                    * gen_exact_polynomial(rng, depth - 1);
        default: return pow(gen_exact_polynomial(rng, depth - 1),
                            integer(rng.in(0, 4)));
    }
}
```

Adicionar seed fixa, shrinking e registro da expressão mínima que falhou. Para casos com divisor/log/sqrt, gerar também **restrições do domínio** e valores válidos/inválidos. Repetir execuções com a mesma seed deve reproduzir o mesmo problema.

### 5.4. Política de assertions

1. Para resultados exatos simples, comparar o objeto matemático (ex.: `Rational`), não o texto.
2. Para representações canônicas, usar igualdade estrutural **depois** de normalizar ambas as expressões.
3. Para identidades não estruturais, usar prova + verificador ou um oráculo polinomial independente.
4. Para segurança de domínio, comparar guardas e testar pontos onde **uma** forma ficaria indefinida.
5. Não transformar `Unknown` em `false`, nem `Unsupported` em `Verified`.
6. Não exigir método exato (`ProofMethod::Polynomial`) quando várias provas corretas são permitidas; exigir `Equal` e certificado válido.
7. Um teste que usa `check_equality` como oráculo não pode ser **o único** teste da camada de provas: testes exatos e witnesses independentes são mandatórios.

### 5.5. Matriz de ferramentas de build

| Ambiente | Obrigatório | Propósito |
|---|---|---|
| GCC/Clang C++20 | Sim | Compilação normal + warnings estritos |
| CTest | Sim | Execução repetível |
| ASan + UBSan | Sim, CI | Corrupção de memória / UB / overflow assinado detectável |
| TSan | Recom., CI Linux | Condições de corrida com cache/arena compartilhados |
| Fuzzer libFuzzer/AFL++ | Recom. | Parser e transformações de AST |
| MSVC C++20 | Recom. | Portabilidade e headers |
| Benchmark fixo | Sim após E0 | Evolução de desempenho documentada |

Evitar thresholds absolutos inventados. Congelar resultados da baseline e investigar regressões relevantes por tamanho de expressão, allocations e tempo; tolerâncias devem considerar variabilidade de CI.

---

## 6. API pública desejada — **contrato de referência, ainda não implementado**

```cpp
#include <algebra/algebra.hpp>
using namespace algebra;

int main() {
    Expr x = symbol("x");
    Expr y = symbol("y");

    Expr f = (x + 1) * (x + 2);
    Expr g = expand(f);               // x^2 + 3*x + 2
    Expr d = derivative(g, x);        // 2*x + 3
    Expr h = substitute(f, x, y + 1);

    auto check = check_equality(d, 2*x + 3);
    // Igualdade somente se domínio, semântica e prova forem suficientes.

    auto cautious = simplify((x*x - 1)/(x - 1));
    // Must preserve x!=1 (strict mode) — no bare x+1 without domain information.

    auto conditional = transform((x*x - 1)/(x - 1),
                                 MathContext{},
                                 TransformPolicy::Conditional);
    // conditional.value = x+1; conditional.conditions include x!=1.
}
```

`Expr` passa a ser um objeto por valor, não uma árvore movida por `unique_ptr`. Manter `expr.print()` ou `str()` como interface legível, com uma forma separada para serialização binária/textual canônica e versionada.

---

## 7. Estratégia de migração compatível

1. **Congele** a branch atual e grave os resultados dos testes E0.
2. **Implemente adapters**, não rewrite geral: novo `Expr` por valor e conversor legado <-> novo; preserve `parse`/impressão e chamadas existentes.
3. **Escolha o contrato de domínio** (estrito + resultado condicionado) antes de trocar `Sub/Div` e as regras `0*e`, `e-e`.
4. **Centralize números** e migrar primeiro os usuários internos de `Rational` sob os mesmos testes.
5. **Centralize polinômios**: o antigo motor de igualdade inicialmente chama o novo conversor e compara certificados da baseline.
6. **Troque simplificação e expansão** por camadas, uma operação de cada vez, com property-based tests e oráculos independentes.
7. **Migre o matcher e motor de reescrita**; mantenha o matcher estrutural legado como subconjunto.
8. **Migre `solve`/derivadas**, acrescentando resultado simbólico e política de domínio explícita.
9. **Migre proofs e certificados**, reexecutando todas as matrizes Same/Common Domain e testes de adulteração.
10. **Só então** retire interfaces internas antigas e prepare release com documentação de mudanças.

Cada passo exige **CI verde antes do merge**. Quando houver falha, manter ambas as implementações temporariamente permite execução lado a lado com testes diferenciais.

### 7.1. Ordem sugerida de PRs

| PR | Modificação isolada | Gate mínimo |
|---|---|---|
| PR-00 | Baseline, CI, sanitizer, benchmarks | E0 |
| PR-01 | `Node` imutável/handles + adapter | E0 + E1 |
| PR-02 | `Rational` checked arithmetic | E0 + E1 + E2 |
| PR-03 | `MathContext`/domínios | E0–E3 |
| PR-04 | `canonicalize`/normal forms | E0–E4 |
| PR-05 | SparsePolynomial/RationalForm compartilhados | E0–E5 |
| PR-06 | `expand`, `collect`, `factor` inicial, `cancel` | E0–E6 |
| PR-07 | Rewrite engine condicionado | E0–E7 |
| PR-08 | Simplify estruturado | E0–E8 |
| PR-09 | SolveResult/derivadas simbólicas | E0–E9 |
| PR-10 | Migração de provas/certificados | E0–E10 |

---

## 8. Critérios de saúde a manter continuamente

| Indicador | Como medir | Reprova build quando... |
|---|---|---|
| Correção matemática | Unitários e propriedades em domínio conhecido | Existe contraexemplo exato para uma igualdade afirmada |
| Segurança de domínio | E3/E4/E6/E8/E9/E10 | Qualquer transformação estrita amplia/restringe domínio sem registro |
| Soundness de `NotEqual` | Contraexemplos verificados | `NotEqual` sem witness verificável |
| Soundness de `Equal` | Certificados independentes suportados | `Verified` após adulteração ou contexto errado |
| Comportamento conservador | Provas com semântica/limite desconhecido | `Unknown` convertido silenciosamente em veredicto |
| Memória e UB | ASan/UBSan (TSan quando possível) | Race, invalid free, signed overflow, UAF |
| Controle de recursos | Fuzz/stress e budgets | OOM, loop não limitado, estouro de pilha evitável |
| Compatibilidade API | Build baseline + testes de integração | Quebra não documentada de calls legadas |
| Determinismo | Corpus, seeds, hashes e traces | Resultado matemático muda sem nova versão de regra/semântica |
| Desempenho | Corpus fixo | Regressão relevante sem justificativa e dados |

## 9. Riscos, trade-offs e perguntas a fechar antes de codificar

- **Header-only e tempo de compilação:** separar interfaces leves de includes internos volumosos; benchmarks de compilação são parte da saúde.
- **`shared_ptr` versus arena:** começar simples; arena pode melhorar cache e overhead, mas acopla lifetime e thread safety. Benchmark primeiro.
- **BigInt versus `constexpr`:** é aceitável manter pequenos racionais `constexpr` e usar BigInt em runtime com upgrade explícito.
- **Funções impuras:** um CAS matemático normalmente assume funções puras; se `FunctionSemantics::pure=false` for suportado, explicitar quais transformações ficam desabilitadas.
- **Parciais e original AST:** não perder guarda quando `simplify` for chamado antes de `check_equality`; se houver metadata, propagar e incluir na serialização/certificado.
- **Forma canônica com contexto:** não misturar sem registrar versão/contexto na chave de cache.
- **Certificados antigos:** versionar qualquer alteração que mude a interpretação de `Expr`/domínio; checker deve rejeitar schemas desconhecidos.
- **Domínio vazio e quantificação:** não interpretar vacuidade como prova de igualdade na política que exige domínio comum não vazio.
- **Extensão futura para complexos:** revisar `sqrt`, `log`, potências e ordem; as regras reais não podem ser reaproveitadas automaticamente.

## 10. Definition of Done global

Uma migração é considerada concluída somente quando: (1) implementa os contratos definidos; (2) possui unitários e propriedades do seu estágio; (3) mantém todos os gates anteriores; (4) possui cenários positivos, negativos e de domínio; (5) preserva ou versiona certificados; (6) passa por sanitizers; (7) gera benchmark comparável; (8) atualiza API Reference/ARCHITECTURE/README; e (9) documenta qualquer operação que ainda responda `Unknown`/`Unsupported`.

---

## 11. Fontes e limites da revisão

**Fonte primária:** arquivo `Pasted markdown.md` enviado na conversa: documentação de `algebra` C++20, Part I e Part II, contendo a API de `Expr`, `Rational`, parser, simplificação, canonicalização, matching, polinômios, funções racionais, políticas de domínio, prova, traces e certificados.

**Referências conceituais citadas na conversa:** tutoriais oficiais da Wolfram Language sobre *Algebraic Manipulation*, *Formula Manipulation*, *Algebraic Calculations* e *Some Notes on Internal Implementation*. O documento atual é uma **proposta de engenharia**, não uma afirmação sobre o código proprietário do Mathematica.

**Limitação essencial:** sem os headers reais, não é possível confirmar se uma inconsistência documentada é um bug na implementação, nem compilar ou medir o projeto. Os testes baseline anexados foram escritos **contra a assinatura documentada** e devem ser executados no repositório real; os testes TARGET são contratos novos, não recursos presumidamente existentes.
