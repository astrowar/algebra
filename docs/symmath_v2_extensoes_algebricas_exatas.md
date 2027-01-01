# symmath v2 — Extensões algébricas exatas e domínios matemáticos

> **Status:** proposta técnica; não é uma descrição de funcionalidades já implementadas.
> **Restrições:** alvo de aproximadamente 1 MB de ROM para o CAS inteiro; priorizar redução de código, aceitar maior CPU/RAM quando necessário; não descomprimir código da ROM para RAM.

## 0. Instruções para a IA implementadora

Antes de editar, inventariar as representações atuais de inteiros, racionais, polinômios, expressões, `rootof`, equivalência e erros; localizar os pontos de reutilização e medir o binário de referência. Não introduzir um segundo BigInt ou um segundo simplificador.

Implementar algoritmos gerais parametrizados por dados. É proibido reconhecer as expressões desta especificação para devolver respostas pré-calculadas. Não adicionar tabelas de polinômios mínimos, listas de raízes, casos de teste ao binário, nem regras específicas para os exemplos, exceto otimizações gerais demonstravelmente corretas (como um caminho para grau 2).

Separar testes de implementação. Os oráculos externos e os geradores de testes não podem ser dependências do produto. Não chamar o próprio `simplify` ou `eq` como único oráculo de uma operação que está sendo testada.

Preservar a compatibilidade pública e a semântica de ramos complexos, assumptions e resultados inconclusivos. Nunca promover uma aproximação para prova exata.

Entregar código, testes, documentação de API, relatório de cobertura, falhas conhecidas e medição de ROM por fase. Uma operação não implementada deve retornar status explícito; não simular suporte.

O presente documento define contratos e nomes propostos. A documentação consultada é do REPL e menciona núcleo C99; ela não documenta a API C++ real. Adaptar tipos e namespaces às interfaces existentes, sem inventar uma ABI paralela. A API C++ pode ser uma fachada fina sobre o núcleo compartilhado.

## 1. Contexto e escopo

A documentação da branch `v2` registra aritmética racional exata, tratamento exato de gaussianos em certas trajetórias e um `rootof(p,k)` que nomeia soluções, mas ainda não é avaliável por outros comandos. A precisão de `numv` é atualmente limitada pela implementação numérica descrita no livro. O objetivo é transformar a representação de raízes em objetos matematicamente operacionais, sem converter todo o expression engine para um sistema de tipos semelhante ao FriCAS.

Referências consultadas em 01/01/2027:

- symmath: índice do livro
- symmath: aritmética, especialmente §§2.9–2.10.
- symmath: equações, especialmente a discussão de `rootof` e `numv`.
- FriCAS: domínios, pacotes, Field.
- SymPy: number fields, domínios polinomiais.
- FLINT: qqbar, referência para números algébricos isolados e aritmética em campos comuns.

Não foi auditado o source do symmath, nem executado seu binário. Verificar os pontos reais de integração antes de implementar. Referências são conceituais, não instrução para importar bibliotecas grandes.

### 1.1. Escopo e fases de aceite

| Fase | Obrigatório | Não confundir com |
|---|---|---|
| A | Aritmética exata em `Q[t]/m`, validação do corpo, elementos, inversão, trace, norm, domínio explícito | Fecho algébrico completo |
| B | Raízes reais isoladas, `rootof`, minpoly de elementos, sinal, igualdade, aproximação certificada, integração com `solve`/`at` | Isolamento complexo completo |
| C | Raízes complexas certificadas, composição de corpos, conversão entre embeddings, operações algébricas automáticas, radicais e igualdade entre corpos | Simplificação por radicais de toda expressão |
| D | Polinômios e matrizes sobre corpos algébricos; fatoração geral, `gcd`, `cancel`, `apart`, trigonometria exata ciclotômica | Algoritmo de fatoração por procura de raízes apenas |
| E | Extensões de `Q(x)` e diferenciação algébrica; arquitetura para corpos finitos | Risch completo, integração algébrica geral ou fecho diferencial |

A/B são a primeira entrega recomendada. C/D completam o suporte a números algébricos gerais. E é extensão posterior. Testes das fases posteriores devem ser identificados como pendentes até a fase correspondente; não contabilizar `Unsupported` como aprovação de uma funcionalidade já prometida.

## 2. Fundamentos matemáticos

Um número algébrico é uma raiz de um polinômio não nulo com coeficientes racionais. Seu polinômio mínimo é o único polinômio mônico irredutível sobre Q que o anula. Para armazenamento integral canônico, pode-se usar o representante primitivo em Z[t] com coeficiente líder positivo, equivalente ao mônico racional.

Se `m(t)` é irredutível de grau `n >= 1`, então `K = Q[t]/(m)` é um corpo; `alpha = t mod m` e cada elemento possui uma representação única `a0 + a1*alpha + ... + a(n-1)*alpha^(n-1)`. O grau do corpo é n, não necessariamente o grau do polinômio mínimo de cada elemento.

Exemplo: em `Q(sqrt(2))`, `alpha^2=2`; `[3,5] * [1,2] = [23,11]`. Em `Q(cbrt(2))`, `alpha^3=2`, e `(alpha-1)^(-1) = 1+alpha+alpha^2`. Gaussianos são o caso `m=t^2+1`.

Se `m` é redutível, o quociente não é um corpo; pode possuir divisores de zero. Mesmo um polinômio square-free não é necessariamente irredutível. O anel `Q[t]/(t^2-1)` é válido como anel quociente, mas não deve ser aceito pelo construtor de corpos. `rootof(t^2-1,k)`, em contraste, pode fatorar e selecionar uma raiz de um fator linear.

### 2.1. Três conceitos que não devem ser confundidos

- **Corpo abstrato:** `Q[t]/m`. É possível fazer aritmética sem saber qual raiz complexa representa t.
- **Corpo com embedding:** corpo e escolha certificada de uma raiz de m em C. Distingue, por exemplo, `+sqrt(2)` de `-sqrt(2)` como valores.
- **Número algébrico absoluto:** polinômio mínimo + raiz isolada. Permite comparação entre representações em corpos diferentes e constitui uma fronteira canônica opcional.

Dois corpos com o mesmo polinômio mínimo podem ter embeddings diferentes; internar apenas pelo polinômio é correto para a estrutura abstrata, não para a identidade do número embutido em C. O fecho algébrico Qbar não é uma única extensão de dimensão finita.

## 3. Arquitetura proposta

```text
Expression engine / parser / REPL / public API
          |                       |
      try_algebraic          algorithms over K[x]
          |                       |
   Algebraic number <-> field element <-> domain context
          |                       |
 root isolation / minpoly    exact polynomial kernel
          |                       |
         rational / integer / memory and work budgets
```

Separar construção do corpo, operação no corpo e interpretação analítica do resultado. Evitar calcular polinômio mínimo e isolamento a cada soma ou multiplicação dentro do mesmo corpo. A forma canônica local já é suficiente.

### 3.1. Representação de dados

Pseudocódigo; usar a infraestrutura existente de handles, arenas e racionais:

```cpp
struct FieldDesc {
    DomainId base;                  // Q na fase A; K genérico posteriormente
    PolyId modulus;                 // normalizado, imutável, grau >= 1
    uint32_t degree;
    // somente construído depois de prova de irredutibilidade
};
struct FieldElement {
    FieldId field;
    CoeffVector coeff;              // ordem crescente, grau < n
};
struct EmbeddedField {
    FieldId abstract_field;
    RootCertificate generator_root;
};
struct AlgebraicNumber {
    EmbeddedFieldId field;
    CoeffVector coeff;
    // representação absoluta opcional e lazy
};
```

Convenções:

- Vetores densos de coeficientes em ordem crescente. Zero = vetor vazio ou `[0]`; escolher um único padrão interno. Nos testes, `[]` significa zero, vetores podem ser completados com zeros para comparação.
- Racionais reduzidos, denominador positivo. Remover zeros finais. Proibir `NaN`, infinidades e float inexato como coeficientes.
- Uma alternativa compacta é `vector<BigInt> numerator; BigInt denominator` com denominador comum positivo e gcd global igual a 1; não manter duas representações canônicas simultâneas sem necessidade. Começar pelo tipo racional existente.
- Contextos imutáveis; ids pertencem ao contexto proprietário; não aceitar handles de outra arena por coincidência numérica. Definir vida útil, limites de cache e política de memória.
- Grau 1: o elemento reduz a um escalar; preservar a identidade do corpo na API tipada quando necessário, mas imprimir racional na expressão.
- Hash estrutural de `FieldElement` usa corpo + coeficientes; não equivale a hash semântico de `AlgebraicNumber` entre corpos. Para hash semântico, usar representação absoluta canônica ou não expor essa garantia.
- Não incluir ponteiros, ids locais ou aproximações no formato persistente. Serializar polinômio, embedding certificado/reconstruível e coeficientes. Versionar formato.

### 3.2. Domínios inspirados no FriCAS, sem reproduzir SPAD

O ganho de arquitetura é implementar algoritmos sobre propriedades matemáticas, não sobre casos `sqrt2`, `sqrt3` etc. Uma interface interna monomórfica com descritores runtime é candidata a menor ROM que templates instanciados para cada domínio; medir, não pressupor.

```cpp
enum class DomainKind { Integer, Rational, Gaussian, Polynomial,
    RationalFunction, AlgebraicField, QuotientRing, PrimeField };
// flags verificadas pelo construtor: Ring, Commutative, IntegralDomain,
// GcdDomain, Field, Ordered, Exact, CharacteristicZero, Finite ...
```

Uma tabela compartilhada de operações ou `switch` pequeno deve fornecer `zero`, `one`, `add`, `neg`, `mul`, `is_zero`, `equal`, `from_int`; `inv` exige Field e `exact_div` tem seu próprio contrato. Não atribuir `Ordered` a corpos complexos; característica positiva não implica `CharacteristicZero`. Em `Q[x]`, divisão euclidiana polinomial é possível, mas não há inverso para todo elemento não nulo. Na fase A, basta reutilizar o kernel racional; generalizar quando houver um segundo consumidor real.

## 4. Algoritmos de implementação

### 4.1. Construção e validação do corpo

- Validar polinômio univariado, coeficientes exatos, grau e orçamento; rejeitar zero e constantes.
- Normalizar para mônico em Q ou primitivo em Z com líder positivo. A redução por um polinômio não mônico deve dividir pelo líder; nunca assumir implicitamente que é 1.
- Verificar irredutibilidade sobre o corpo base. Sobre Q, reaproveitar fatoração exata existente se disponível. Eisenstein, Eisenstein após translação e redução irredutível módulo primo com grau preservado são certificados suficientes em casos específicos, não testes completos. Falha de um critério não implica redutibilidade. Para redução modular, escolher primo que não anule o líder; irredutibilidade modular certificada por testes de Frobenius e gcd.
- Quando a irredução não puder ser demonstrada, retornar `UnknownIrreducibility`/`BudgetExceeded`; não aceitar como Field. Alternativamente expor `QuotientRing` separado. Uma API de produção não deve oferecer flag `assume_irreducible=true` sem contrato de entrada certificado.
- Para `rootof` em polinômio redutível, fatorar, identificar a raiz no fator correto por isolamento e construir a extensão desse fator. Se a entrada possui multiplicidade, guardar a multiplicidade na solução, não no polinômio mínimo.

### 4.2. Aritmética em uma extensão simples

Adição/subtração: operar coeficiente a coeficiente. Multiplicação: convolução seguida de resto por m. Na forma mônica `m=t^n+sum(m_j*t^j)`, para `k` decrescendo de `2n-2` a `n`, subtrair `c[k]*m[j]` em `c[k-n+j]` e eliminar `c[k]`. Reduzir também entradas de grau arbitrário.

```text
mul_mod(a,b,m):
    c = convolution(a,b)
    for k from degree(c) down to degree(m):
        q = c[k] / leading(m)
        for j = 0 .. degree(m)-1:
            c[k-degree(m)+j] -= q*m[j]
        c[k] = 0
    return trim(c)
```

Inversão por Euclides estendido: obter `s*a+t*m=g`. Se `g` é constante não nula, retornar `s/g mod m`; se `a=0`, `DivisionByZero`; se g tem grau positivo em um corpo validado, reportar violação de invariante (ou `NonInvertible` no anel quociente). Testar o certificado de Bézout no harness. Potência inteira por quadrados sucessivos; expoentes negativos usam inverso; evitar overflow ao obter magnitude de `INT64_MIN`. Para `0^0`, preservar política atual explicitamente documentada; nunca confundir com divisão por zero.

Complexidade inicial: O(n²) operações no corpo base para multiplicação densa clássica, excluindo custo de BigInt; Euclides polinomial clássico também depende do crescimento de coeficientes. Não implementar FFT/Karatsuba sem perfil que justifique custo em ROM. Orçamento deve contar operações e crescimento em bits, não apenas grau.

### 4.3. Norm, trace, minpoly

Para `a` em K, construir a matriz M de multiplicação por a, coluna j = coeficientes de `a*alpha^j`. A norma relativa ao corpo base é `det(M)`; o traço é soma da diagonal. Reaproveitar determinante exato, preferir eliminação fraction-free/Bareiss sobre inteiros depois de limpar denominadores quando disponível.

Polinômio mínimo de a: gerar `1,a,a^2,...,a^n`; detectar a primeira dependência linear exata sobre Q. Se `a^d + sum(c_i*a^i)=0` for a primeira dependência, esse polinômio é o mínimo. Não confundir com polinômio característico, que pode ser uma potência do mínimo. Em `Q(2^(1/4))`, `minpoly(alpha^2)=t²-2`, mas o característico é `(t²-2)²`. Opcionalmente obter norma por resultante, com correção do líder para m não mônico, e usar a matriz como oráculo alternativo.

### 4.4. Isolamento real e `rootof`

Contrato: `rootof(p,k)` escolhe a k-ésima raiz distinta de p (k começa em 0). Proposta de convenção pública: reais primeiro, ordem crescente; depois complexas ordenadas por parte real e, em empate, parte imaginária. Para complexos, não usar ordenação por float; comparações exatas das coordenadas ou algoritmo certificado equivalente são necessárias. Até implementar essa ordenação, expor `root_in_box` e marcar índices complexos como não suportados. Antes de fixar a convenção, confirmar se o solver atual já atribui significado a k; se houver incompatibilidade, versionar/migrar e documentar. Nunca alterar silenciosamente o significado de uma raiz serializada.

Raízes distintas por padrão; `solve` deve preservar contrato existente de conjuntos e disponibilizar multiplicidade separadamente se suportada. Zero polinomial tem infinitas raízes e não é uma entrada válida de `rootof`; constante não nula não tem raízes. Índice fora da faixa é erro.

Algoritmo real:

- Obter a parte square-free `p/gcd(p,p')` e limite racional de Cauchy para raízes.
- Construir sequência de Sturm exata: `s0=p`, `s1=p'`, `s(i+1)=-rem(s(i-1),s(i))`. Escalonamentos por constantes positivas são permitidos; inverter sinais arbitrariamente quebra o teorema.
- Isolar intervalos disjuntos via bisseção racional e contagem de variações (ignorar zeros na sequência). Para endpoints que são raízes, tratar separadamente por avaliação exata e adotar convenção de intervalo explícita. Recomenda-se intervalo aberto com endpoints não raízes para irracionais; singleton para racionais.
- Refinar apenas quanto necessário. Certificado: intervalo e contagem de uma raiz para o polinômio relevante; quando p é redutível, identificar fator mínimo por prova.
- Aproximar por intervalos racionais/díadicos; converter para ponto flutuante com arredondamento e cota verificável. Não declarar precisão maior do que a efetiva de `numv`; uma API intervalar exata pode suportar mais bits independentemente da apresentação do REPL.
- Sinal de um número real: zero exato primeiro; depois refinar até separar de zero. Para `a` representado por g(alpha), avaliar intervalarmente g ou converter para representação absoluta. A igualdade dentro de um corpo é comparação de coeficientes; entre corpos, usar conversão certificada ou minpoly + isolamento de raiz. A ordem complexa não existe como ordem de corpo compatível; a ordem usada por índices é apenas uma ordenação de apresentação.

### 4.5. Isolamento complexo (fase C)

Escolher método certificado: contagem pelo princípio do argumento em regiões racionais ou discos/retângulos com certificação rigorosa por aritmética intervalar complexa (por exemplo, testes de Rouché ou métodos de inclusão adequados). Aproximações de Durand–Kerner/Aberth/Newton podem sugerir regiões, mas não provar que uma região contém exatamente uma raiz. Garantir regiões disjuntas, ausência de raízes na fronteira, contagens totais iguais ao grau square-free, refinamento e conjugação. Para raízes de polinômios com coeficientes reais, associar pares conjugados por região certificada. Se falhar, status inconclusivo; não devolver índice supostamente certificado.

### 4.6. Composição de corpos (fase C)

Caso geral: `alpha` e `beta` podem ser dependentes, pertencer a subcorpos ou ser diferentes raízes do mesmo polinômio. Não supor `[Q(alpha,beta):Q]=deg(alpha)*deg(beta)`.

Estratégia inicial, baseada em elemento primitivo e resultantes:

- Para elementos embutidos, procurar `theta=alpha+c*beta`, com c inteiro não nulo, selecionado por busca determinística e orçamento. Construir `R(z)=Res_t(f(t), c^deg(g)*g((z-t)/c))`. R pode ser redutível ou ter multiplicidades; fatorar sobre Q, selecionar o fator irredutível contendo a soma escolhida por regiões certificadas. Não selecionar apenas pelo valor aproximado mais próximo.
- Em `L=Q(theta)`, calcular gcd em L[t] de `f(t)` e `c^deg(g)*g((theta-t)/c)`. Quando o gcd mônico tem grau 1, recuperar `alpha` pelo termo constante e `beta=(theta-alpha)/c`. Se não for linear, tentar outro c ou usar algoritmo de embedding de subcorpo. Confirmar que os embeddings recuperados correspondem às raízes originais (não apenas a raízes quaisquer).
- Validar por substituição `f(alpha_image)=g(beta_image)=0`, a relação de theta e isolamento. Mapear os elementos por Horner. Guardar mapas certificados em cache limitado. Para casos de campo comum, evitar toda a composição.
- Esta estratégia requer fatoração racional e gcd sobre extensão. Uma alternativa inicial para operações absolutas é usar resultantes para soma/produto e selecionar o fator e a raiz do resultado. Útil para igualdade e fallback, porém mais caro em operações sucessivas.
- Para `a+b`: resultant de f(t) e g(z-t). Para `a*b`: resultant de f(t) e `t^deg(g)*g(z/t)` com cuidado para zero (tratar previamente). Para `1/a`: inverter coeficientes de minpoly, selecionando a raiz recíproca correta; zero é erro. Polinômios resultantes são candidatos, não necessariamente mínimos. O método nunca depende de uma tabela de radicais.
- Torres `K[t]/m` são outra representação possível, mas a irredutibilidade deve ser sobre K, não Q. Exemplo: `t²-2` é irredutível sobre Q mas redutível sobre `Q(sqrt(2))`. Não implementar torres ingênuas de radicais como se fossem independentes.

### 4.7. Conversão de expressões e ramos

`try_algebraic(expr)` percorre a expressão, aceita racionais exatos, I, números algébricos existentes e operações de corpo. Para potência racional p/q reduzida, construir a raiz selecionada de `t^q - a` sobre o corpo que contém a; para a constante racional pode-se começar com `t^q-a` sobre Q. Usar a semântica de potência principal complexa atualmente descrita no livro. Não substituir `(-8)^(1/3)` por -2 se a operação significa potência principal complexa; ela vale `1+i*sqrt(3)`. Uma função `real_root` explícita pode retornar -2. Para `sqrt` de real não negativo selecionar raiz não negativa, zero incluído. Para complexo geral selecionar ramo por argumento certificado; não inferir por `pow(double)`.

Para raiz de elemento algébrico a, `minpoly(a)(t^q)` fornece candidatos; selecionar raiz correspondente ao ramo de a e validar por potência exata. Não assumir que o polinômio composto é irredutível. Exponentes negativos exigem base não nula.

Não converter `pi`, `e` ou símbolos livres em algébricos por aproximação. Ângulos racionais de pi podem ser reconhecidos estruturalmente como família ciclotômica (fase D). Uma raiz simbólica dependente de x não é um número algébrico sobre Q; pode pertencer a uma extensão de Q(x). Manter `sqrt(x²)` como está, ou `abs(x)` sob hipótese real, ou x se não negativo; respeitar assumptions e evitar perda de condições.

### 4.8. Simplificação, comparação e integração com o motor

Converter subexpressões constantes algébricas maximalmente em uma passagem limitada; se custo excedido, preservar expressão ou retornar status na API explícita. Não expandir o DAG inteiro de modo repetitivo.

Racionalizar por inversão do corpo, não por lista de padrões. `denest` é estratégia de apresentação/conversão, não requisito para exatidão; uma forma `rootof` correta é aceitável quando não houver radical simples.

Igualdade pública ternária `True/False/Unknown`. `Unknown` não é `False`; provas algébricas exatas prevalecem sobre heurística numérica. Desigualdades reais usam sinal da diferença; complexas retornam `Unordered`.

`solve` pode continuar retornando radicais quando existentes, mas `rootof` deve ser operacional: `at(p(x),solutions)` produz zeros exatos. Não validar somente por resíduos aproximados. Soluções condicionais devem preservar domínio e denominadores excluídos.

`numv` recebe objeto algébrico e usa refinamento certificado; preservar o comportamento e os status já documentados para racionais/gaussianos. Distinguir exato de aproximação. Impressão de `rootof` e representação interna não precisam ser iguais.

`cancel`, `apart` e simplificação racional preservam condições de denominador da expressão original quando a API expressa igualdade pontual. `gcd` retorna mônico, salvo convenção documentada.

### 4.9. Polinômios, matrizes e fatoração (fase D)

Generalizar o kernel para coeficientes em K. Implementar `divrem`, `gcd`, `xgcd`, `powmod`, avaliação, derivada, resultante. `factor` em K[x] precisa de algoritmo completo: por exemplo, método de Trager em característica zero (square-free, translação por múltiplo do gerador, norma/resultante para Q[x], fatoração sobre Q, recuperação por gcd em K[x], inversão da translação, verificação e multiplicidades). Uma decomposição encontrada não é necessariamente fatoração completa; distinguir `Partial` de `Complete`. O algoritmo para Q é dependência; medir custo antes de incluir fatoração geral.

Em álgebra linear, reutilizar eliminação sobre corpo, usando `is_zero` exato no pivoteamento; não usar tolerância numérica. Testar determinant, rank, solve e inverse, incluindo elementos que se reduzem exatamente a zero e matrizes singulares. Autovalores exigem raízes de polinômios com coeficientes algébricos e composição adicional; implementar separadamente.

### 4.10. Ciclotômicos e corpos de funções (D/E)

Construir `Phi_n` pela relação `t^n-1 = product_{d|n} Phi_d(t)` com divisão polinomial exata e limites de grau. `zeta_n` é raiz primitiva escolhida como `exp(2*pi*I/n)` por isolamento certificado. `cos(2*pi*k/n)=(zeta^k+zeta^-k)/2`; `sin=(zeta^k-zeta^-k)/(2I)`. Normalizar k,n pelo gcd; lidar com n=1 e n=2. Não usar tabela de ângulos. Identificar quando I requer corpo composto. Valores de funções transcendentes gerais não pertencem automaticamente a Qbar.

Para `K=Q(x)` e `L=K[y]/m(x,y)`, com m irredutível em K[y], estender derivação por `dy/dx=-m_x/m_y` em característica zero. Derivar coeficientes e potências de y; reduzir. A identidade é válida no corpo, e avaliações em pontos singulares ou polos exigem condições e análise separada. Exemplo: `y^3+x*y+1=0` implica `y'=-y/(3*y²+x)`. Não prometer algoritmo de Risch completo: diferenciação, redução e aritmética de funções algébricas são pré-requisitos, não a integração geral.

## 5. API pública C++ proposta

Os tipos abaixo são nomes de contrato; mapear `Result`, `Expr`, `Rational`, `Polynomial`, `Context`, `Span` aos tipos do projeto. Não é header diretamente compilável; não introduzir STL pesada em núcleo C99. A fachada C++ deve traduzir os erros do núcleo sem duplicar algoritmos. Todos os métodos podem receber contexto/orçamento implícito se essa for a convenção atual.

```cpp
namespace symmath::algebraic {

enum class Error : uint8_t {
    InvalidPolynomial, InvalidIndex, InvalidCertificate,
    ReducibleModulus, UnknownIrreducibility, DomainMismatch,
    DivisionByZero, NonInvertible, NotAlgebraic, NotInField,
    NotReal, Unordered, Unsupported, BudgetExceeded, OutOfMemory,
    InternalInvariant
};
enum class Truth : uint8_t { False, True, Unknown };
enum class Ordering : uint8_t { Less, Equal, Greater, Unordered, Unknown };
struct Limits {
    uint32_t max_degree, max_coeff_bits, max_refine_steps;
    uint64_t max_work, max_temp_bytes;
};
struct RationalInterval { Rational lo, hi; };
struct ComplexBox { RationalInterval re, im; };
// FieldId, EmbeddedFieldId, Element, Number e certificados: handles opacos.

// A: domínio abstrato e elementos
Result<FieldId> make_field(Context&, const QPoly& modulus);
Result<QPoly> modulus(Context&, FieldId);
Result<uint32_t> degree(Context&, FieldId);
Result<Element> zero(Context&, FieldId);
Result<Element> one(Context&, FieldId);
Result<Element> generator(Context&, FieldId);
Result<Element> from_rational(Context&, FieldId, const Rational&);
Result<Element> from_coefficients(Context&, FieldId, Span<const Rational>);
Result<CoeffVector> coefficients(Context&, const Element&);
Result<Element> add(Context&, const Element&, const Element&);
Result<Element> sub(Context&, const Element&, const Element&);
Result<Element> neg(Context&, const Element&);
Result<Element> mul(Context&, const Element&, const Element&);
Result<Element> inv(Context&, const Element&);
Result<Element> div(Context&, const Element&, const Element&);
Result<Element> pow(Context&, const Element&, int64_t);
Result<bool> is_zero(Context&, const Element&);
Result<bool> equal_same_field(Context&, const Element&, const Element&);
Result<Rational> norm(Context&, const Element&);
Result<Rational> trace(Context&, const Element&);
Result<QPoly> minpoly(Context&, const Element&);
Result<Element> eval(Context&, const QPoly&, const Element&);
Result<Optional<Rational>> as_rational(Context&, const Element&);

// B/C: números algébricos embutidos em C
Result<Number> rootof(Context&, const QPoly&, uint32_t distinct_index);
Result<Number> root_in_interval(Context&, const QPoly&, RationalInterval);
Result<Number> root_in_box(Context&, const QPoly&, ComplexBox); // C
Result<EmbeddedFieldId> embed_field(Context&, FieldId, const RootCertificate&);
Result<Number> embed(Context&, EmbeddedFieldId, const Element&);
Result<Number> from_rational(Context&, const Rational&);
Result<Number> try_algebraic(Context&, const Expr&, const Assumptions&);
Result<Expr> to_expr(Context&, const Number&, FormatPolicy);
Result<QPoly> minpoly(Context&, const Number&);
Result<Number> add(Context&, const Number&, const Number&);
Result<Number> sub(Context&, const Number&, const Number&);
Result<Number> mul(Context&, const Number&, const Number&);
Result<Number> div(Context&, const Number&, const Number&);
Result<Number> inv(Context&, const Number&);
Result<Number> pow(Context&, const Number&, int64_t);
Result<Number> pow_rational(Context&, const Number&, const Rational&, Branch);
Result<Truth> equal(Context&, const Number&, const Number&);
Result<Truth> is_real(Context&, const Number&);
Result<Ordering> compare_real(Context&, const Number&, const Number&);
Result<Number> conjugate(Context&, const Number&);
Result<RationalInterval> isolate_real(Context&, const Number&, uint32_t bits);
Result<ComplexBox> isolate_complex(Context&, const Number&, uint32_t bits);
Result<ComplexBox> approximate(Context&, const Number&, uint32_t bits);
Result<RootList> roots(Context&, const QPoly&, RootOptions); // multiplicidades opcionais

// C: mapas de corpos e compositum
Result<EmbeddingMap> find_embedding(Context&, EmbeddedFieldId src,
                                    EmbeddedFieldId dst);
Result<Compositum> compose(Context&, EmbeddedFieldId a, EmbeddedFieldId b);
Result<Number> coerce(Context&, const Number&, const EmbeddingMap&);
// Compositum = destino + mapas de ambos os corpos (certificados).

// D: polinômios e matrizes; preferir overloads do kernel existente
Result<DivRem> divrem(Context&, const KPoly&, const KPoly&);
Result<KPoly> gcd(Context&, const KPoly&, const KPoly&);
Result<Xgcd> xgcd(Context&, const KPoly&, const KPoly&);
Result<Factorization> factor(Context&, const KPoly&);
Result<Element> determinant(Context&, const KMatrix&);
Result<uint32_t> rank(Context&, const KMatrix&);
Result<KMatrix> inverse(Context&, const KMatrix&);
Result<Number> root_of_unity(Context&, uint32_t n, int64_t k);
Result<QPoly> cyclotomic(Context&, uint32_t n);

} // namespace symmath::algebraic
```

Contratos adicionais:

- `make_field` rejeita módulo redutível, não reduz silenciosamente a um fator. `rootof` escolhe um fator/raiz porque sua intenção é diferente.
- `Element` operações binárias exigem mesmo corpo ou coerção explicitamente solicitada. `Number` operações podem compor corpos. Erro de domínio não deve virar zero.
- `find_embedding` para corpos embutidos preserva o embedding complexo, não apenas isomorfismo abstrato. `NotInField` exige prova; falta de algoritmo é `Unsupported`/`Unknown`.
- `minpoly` retorna mônico racional. API opcional `primitive_integer_minpoly` retorna representante inteiro primitivo. Comparar testes após normalização documentada.
- `norm`/`trace` são relativos ao contexto do elemento; não retornar norma do corpo mínimo se o elemento pertence a extensão maior. Para torres futuras, separar `norm_to(base)`/`trace_to(base)`.
- `isolate_*` e `approximate` retornam caixas que contêm o número, largura <= 2^-bits em cada coordenada solicitada, ou status de orçamento. Singleton permitido para racional exato. `root_in_interval` exige exatamente uma raiz distinta e trata endpoints conforme a convenção.
- `compare_real` retorna `Unordered` se ao menos um operando é provadamente não real; se não puder decidir, `Unknown`.
- `roots` só declara completude se certificados cobrem todas as raízes distintas; multiplicidades somam grau quando solicitadas. `Factorization` carrega unidade, fatores, multiplicidades, status.
- Definir atomicidade: em falha não publicar handles parciais, corromper cache, ou alterar argumentos. Testar vida útil após destruição/movimentação de contextos conforme contrato.

### 5.1. API de domínio genérico futura (E)

`make_quotient_ring(base,m)`, `make_extension(base,m)`, `make_rational_function_field(base,variables)`, `make_prime_field(p)` (p primo certificado), `make_finite_extension(base,m)`; `derive(element,variable)`, `norm_to(element,base)`, `trace_to(element,base)`. `make_extension` exige base Field e m irredutível sobre base. Implementar apenas ao existir caso real; não incluir toda a infraestrutura futura na ROM inicial.

### 5.2. REPL proposto (não são comandos já existentes)

```text
K = field(sqrt(2),sqrt(3))
alg(expr)                   # converter número algébrico
alg(expr,K)                 # coerção explícita
minpoly(expr,x)
rootof(p,k)                 # operacional; k zero-based, ordem documentada
rootof(p,[lo,hi])            # variante proposta: seletor real
isolate(expr,bits)
degree(K)
basis(K)
trace(expr,K)
norm(expr,K)
factor(p,K)
gcd(p,q,K)
apart(f,x,K)
```

A sintaxe exata de `field`, `isolate` e opções deve seguir o parser já existente. Não reservar nomes de variáveis desnecessariamente. `minpoly` trata a variável de saída como indeterminada local; `rootof` deve capturar a indeterminada do polinômio e não confundi-la com variáveis livres da sessão. Casos paramétricos requerem extensão de funções, não coerção automática para Qbar.

## 6. Estratégia de ROM, desempenho e segurança de exatidão

Medir `.text`, `.rodata`, `.data` carregada e tamanho de imagem final com mesma toolchain/flags/linker/script do alvo, incluindo dependências puxadas pelo link. Separar build host de alvo. Não afirmar que 1 MB é viável sem medição.

Centralizar aritmética de coeficientes e kernel de polinômios; avaliar custo de dispatch runtime vs templates instanciados. Manter gaussiano rápido apenas se medida justificar e testes diferenciais confirmarem semântica idêntica.

Representação densa clássica, sem lookup tables extensas, sem JIT, sem geração de código por expressão, sem descompressão de código ROM->RAM. Cache bounded de dados em RAM é permitido.

Reutilizar alocador/arena e workspaces; evitar alocações a cada coeficiente. Limitar recursão, grau, bits por coeficiente, memória temporária, passos de refinamento e trabalho total. Checar overflow de `n*m`, comprimento de vetor, `degree*bits`, magnitude de expoentes e conversões.

Não introduzir solver numérico completo apenas para fase A. Isolamento real e depois complexo são módulos separáveis. Feature gates de link/build devem remover código não usado, não só ocultar funções no REPL.

Benchmark fixo e casos de crescimento: graus 2,3,4,5,8,12,16; coeficientes 32,128,512,2048 bits quando permitido; operações repetidas, conversões, composição com grau produto, campos dependentes, raízes próximas. Reportar mediana/p95, pico de RAM, contagem de alocações, tamanho por fase, custo de primeira construção vs reutilização.

Em falta de orçamento, devolver `BudgetExceeded` ou expressão original no modo simbólico. Nada de respostas aproximadas rotuladas como exatas ou de loop sem limite.

## 7. Plano de testes: princípios e critérios anti-hardcoding

A suíte deve testar propriedades, resultados exatos independentes, casos negativos, metamorfismos, integração e limites. Uma expressão impressa de forma diferente não é falha matemática. Comparar vetores racionais, polinômios normalizados, certificados e intervalos; testar formato apenas nos testes de parser/printer.

### 7.1. Camadas de validação

| Camada | Oráculo | O que detecta |
|---|---|---|
| Unitário do corpo | Vetores exatos pré-computados e aritmética de referência | Erro de redução, convolução, inversão, normalização |
| Propriedades do corpo | Identidades universais e certificados | Erros em casos não enumerados e inconsistências internas |
| Independente diferencial | SymPy no host; opcionalmente FLINT/qqbar em CI | Erros correlacionados entre módulos do CAS |
| Metamórfico | Transformações algébricas que preservam valor | Matching superficial de sintaxe e casos fixos |
| Raízes | Contagem independente, intervalos e substituição exata | Raiz errada, multiplicidade, ordenação, erro de ramo |
| End-to-end | Resultados do REPL/API e status | Falhas de integração ou perda de condições |
| Stress/fuzz | PRNG determinístico e budgets | Overflow, corrupção, loops e explosão combinatória |

Importante: `a*inv(a)==1` sozinho é insuficiente. Uma engine que devolve 1 indevidamente em toda multiplicação pode passar nesse teste. Exigir também resultados exatos dos coeficientes, operações assimétricas, casos não iguais e certificados verificados por código independente. Similarmente, `p(rootof(p,k))==0` não distingue raízes conjugadas: testar isolamento, unicidade e ordenação.

Separar corpus fixo de corpus gerado. Executar em CI com seeds fixas para reprodutibilidade e com seed externa não conhecida pelo implementador no momento da implementação (registrar seed depois). O mesmo binário deve processar novos casos sem recompilação. A suíte não pode ser embutida no código de produção, nem criar caminhos especiais ativados apenas em testes. Controles de instrumentação não alteram resultado matemático.

## 8. Casos exatos fixos — núcleo A

Notação: `K(m)` é `make_field(m)`; `a` é gerador formal. Vetores em ordem crescente; zero `[]`. Polinômios mínimos mônicos. Cada linha é um teste independente, salvo indicação. Não exigir radical como formato de retorno.

### 8.1. Construção, coerção e invariantes

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| A01 | `K(t²-2)` | sucesso, grau 2 | Quadrático genérico |
| A02 | `K(t³-2)` | sucesso, grau 3 | Grau diferente de 2 |
| A03 | `K(t^5-t-1)` | sucesso, grau 5 | Polinômio não binomial |
| A04 | `K(t^6+2*t+2)` | sucesso, grau 6 | Eisenstein, grau par |
| A05 | `K(2*t²-1)` | módulo mônico `t²-1/2` | Não mônico |
| A06 | `K(-6*t²+12)` | módulo `t²-2` | Sinal e conteúdo |
| A07 | `K(t-7/3)` | grau 1, a = `7/3` | Extensão trivial |
| A08 | `K(t²-1)` | `ReducibleModulus` | Divisores de zero |
| A09 | `K((t²-2)^2)` | `ReducibleModulus` | Multiplicidades |
| A10 | `K((t²-2)*(t²-3))` | `ReducibleModulus` | Square-free não significa irredutível |
| A11 | `K(t^4+4)` | `ReducibleModulus` | Redutível sem raízes racionais |
| A12 | `K(0)`, `K(1)`, `K(7/3)` | `InvalidPolynomial` | Entradas degeneradas |
| A13 | `K(t²+x)` como polinômio sobre Q | recusa de coeficiente | Sem símbolo livre em Q |
| A14 | `K(t^4+1)` | sucesso, grau 4 | Irredutível sem certificado Eisenstein direto |
| A15 | `K(t^4+1)` com prova desabilitada e sem outro certificado | `UnknownIrreducibility` ou limite | Inconclusivo não vira irredutível |
| A16 | `from_coefficients(K(t²-2),[0,0,1])` | `[2]` | Redução de entrada longa |
| A17 | `from_coefficients(K(t³-2),[1,0,0,2,0,3])` | `[5,0,6]` | Redução em mais de um grau |
| A18 | `from_coefficients(K(t²-2),[2/4,-3/-6,0,0])` | `[1/2,1/2]` | Normalização de racionais |
| A19 | `from_coefficients(K(t²-2),[0,0,0])` | `[]` | Zero canônico |
| A20 | `add(Element(Q(a)),Element(Q(b)))` com módulos `t²-2` e `t²-3` | `DomainMismatch` | Sem misturar vetores |
| A21 | usar id de outro contexto | recusa controlada | Isolamento de arenas |
| A22 | coeficiente inexato float/NaN | recusa controlada | Não confundir máquina e Q |

### 8.2. Aritmética e inversão

| ID | Corpo | Expressão | Esperado | O que testa |
|---|---|---|---|---|
| A23 | `t²-2` | `(3+5*a)+(1+2*a)` | `[4,7]` | Soma |
| A24 | `t²-2` | `(3+5*a)-(1+2*a)` | `[2,3]` | Subtração |
| A25 | `t²-2` | `(3+5*a)*(1+2*a)` | `[23,11]` | Convolução e redução |
| A26 | `t²-2` | `(1+a)^3` | `[7,5]` | Potências |
| A27 | `t²-2` | `1/(1+a)` | `[-1,1]` | Inversão |
| A28 | `t²-2` | `1/(3+5*a)` | `[-3/41,5/41]` | Inversão não trivial |
| A29 | `t²-2` | `(3+5*a)/(1+2*a)` | `[17/7,1/7]` | Divisão |
| A30 | `t²-2` | `a^-5` | `[0,1/8]` | Expoente negativo ímpar |
| A31 | `t²-2` | `(a-1)^-3` | `[7,5]` | Inversão seguida de potência |
| A32 | `t²+1` | `(2+3*a)*(4-5*a)` | `[23,2]` | Gaussiano genérico |
| A33 | `t²+1` | `1/(2+3*a)` | `[2/13,-3/13]` | Compatibilidade Q(i) |
| A34 | `t²+1` | `(1+a)^8` | `[16]` | Potência complexa |
| A35 | `t³-2` | `a^7` | `[0,4]` | Redução iterativa |
| A36 | `t³-2` | `1/(a-1)` | `[1,1,1]` | Euclides grau 3 |
| A37 | `t³-2` | `(a+a²)^3` | `[6,6,6]` | Produtos cruzados |
| A38 | `t³-2` | `(1+a+a²)^2` | `[5,4,3]` | Convolução densa |
| A39 | `t³-t-1` | `a^6` | `[1,2,1]` | Módulo não binomial |
| A40 | `t³-t-1` | `1/a` | `[-1,0,1]` | Relação não binomial |
| A41 | `t³-t-1` | `1/(1+a)` | `[0,-1,1]` | Euclides com resto |
| A42 | `t^4-2` | `a^10` | `[0,0,4]` | Grau 4 |
| A43 | `t^4-2` | `1/(a²-1)` | `[1,0,1]` | Elemento em subcorpo |
| A44 | `t^4+1` | `a^7` | `[0,0,0,-1]` | Raiz da unidade |
| A45 | `t^5-t-1` | `a^9` | `[1,1,0,0,1]` | Módulo geral |
| A46 | `t^5-t-1` | `1/a` | `[-1,0,0,0,1]` | Grau 5 |
| A47 | `t^6+2*t+2` | `1/a` | `[-1,0,0,0,0,-1/2]` | Inversão com fração |
| A48 | `2*t²-1` | `a^4` | `[1/4]` | Líder não unitário |
| A49 | `t²-2` | `(a²-2)/(1+a)` | `[]` | Zero algébrico |
| A50 | `t²-2` | `1/(a²-2)` | `DivisionByZero` | Zero após redução |
| A51 | `t²-2` | `0^-1` | `DivisionByZero` | Expoente negativo de zero |
| A52 | `t²-2` | `a^0` | `[1]` | Identidade multiplicativa |
| A53 | `t²-2` | `a-a` | `[]` | Identidade aditiva |
| A54 | `t²-2` | `a²-2 == 0` | verdadeiro | Igualdade local |
| A55 | `t²-2` | `a == -a` | falso | Não confundir sinais |
| A56 | `t²+1` | `a^INT64_MIN` | `[1]` | Magnitude do menor int64 |
| A57 | `t²-2` | `a^INT64_MIN`, orçamento pequeno | `BudgetExceeded` | Estouro de tamanho, não do expoente |
| A58 | `t²-2` | `(N+a)*(N-a)`, `N=2^100` | `[2^200-2]` | BigInt e cancelamento |
| A59 | `t²-2` | `(a/3+1/7)+(2*a/9-1/7)` | `[0,5/9]` | Denominadores e cancelamento |
| A60 | `t²-2` | `(a/3+1/7)*(a/3-1/7)` | `[89/441]` | Frações não inteiras |

### 8.3. Norma, traço e polinômio mínimo

| ID | Corpo / elemento | Esperado `(trace, norm, minpoly)` | O que testa |
|---|---|---|---|
| A61 | `t²-2`, `a` | `(0,-2,t²-2)` | Sinal da norma |
| A62 | `t²-2`, `1+a` | `(2,-1,t²-2*t-1)` | Translação |
| A63 | `t²-2`, `3` | `(6,9,t-3)` | Grau de elemento vs corpo |
| A64 | `t³-2`, `a` | `(0,2,t³-2)` | Grau ímpar |
| A65 | `t³-2`, `a+1` | `(3,3,t³-3*t²+3*t-3)` | Translação cúbica |
| A66 | `t³-t-1`, `a` | `(0,1,t³-t-1)` | Módulo não binomial |
| A67 | `t^4-2`, `a²` | `(0,4,t²-2)` | Subcorpo próprio |
| A68 | `t^4-2`, `1+a²` | `(4,1,t²-2*t-1)` | Norma relativa ao campo maior |
| A69 | `t^4+1`, `a²` | `(0,1,t²+1)` | Subcorpo gaussiano |
| A70 | `t^5-t-1`, `a` | `(0,1,t^5-t-1)` | Grau 5 |
| A71 | `2*t²-1`, `a` | `(0,-1/2,t²-1/2)` | Mínimo racional mônico |
| A72 | `t³-2`, `0` | `(0,0,t)` | Zero |
| A73 | `t³-2`, `1` | `(3,1,t-1)` | Unidade |
| A74 | `t³-2`, `-2/3` | `(-2,-8/27,t+2/3)` | Escalar racional |

## 9. Casos exatos fixos — raízes reais, embeddings e integração B

`r(p,l,h)` denota `root_in_interval` (não o comando atual do REPL). Intervalos abaixo são abertos, com endpoints não raízes, salvo singleton explicitamente racional. `rootof` nos casos reais assume a convenção proposta; testar também compatibilidade/migração do índice existente.

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| B01 | `rootof(t²-2,0)` | `-sqrt(2)`, intervalo `(-2,-1)` | Ordem e sinal |
| B02 | `rootof(t²-2,1)` | `sqrt(2)`, intervalo `(1,2)` | Raiz distinta |
| B03 | `r(t³-2,1,2)^3` | 2 | RootOf operacional |
| B04 | `r(t^5-t-1,1,2)^5-r(t^5-t-1,1,2)` | 1 | Quintica sem radical necessário |
| B05 | `r(t^5-t-1,1,2)^6-r(t^5-t-1,1,2)^2` | a | Redução geral |
| B06 | `r(t³-t-1,1,2)` | entre 1.3247 e 1.3248 | Aproximação de referência |
| B07 | `r(t^4-t-1,-1,0)` | entre -0.7245 e -0.7244 | Isolamento negativo |
| B08 | `r(t^4-t-1,1,2)` | entre 1.2207 e 1.2208 | Duas raízes reais |
| B09 | `roots(t³-3*t+1, real_only)` | 3, em `(-2,-1),(0,1),(1,2)` | Três raízes reais |
| B10 | `roots(t^6+2*t+2, real_only)` | 0, completude real | Ausência de raízes reais |
| B11 | `rootof((t-1)^3*(t+2)^2,0)` | -2, multiplicidade 2 em roots | Repetição e índice distinto |
| B12 | `rootof((t-1)^3*(t+2)^2,1)` | 1, multiplicidade 3 | Repetição |
| B13 | `rootof((t-1)^3*(t+2)^2,2)` | `InvalidIndex` | Não contar repetições como raízes distintas |
| B14 | `r((t²-2)*(t²-3),7/5,3/2)` | sqrt(2), mínimo `t²-2` | Seleção do fator mínimo |
| B15 | `r(t²-2,-2,2)` | `InvalidCertificate` | Intervalo com duas raízes |
| B16 | `r(t²-2,2,3)` | `InvalidCertificate` | Intervalo vazio de raízes |
| B17 | `r(t-1,1,1)` | 1 (singleton racional) | Endpoint exato |
| B18 | `rootof(0,0)` | `InvalidPolynomial` | Infinitas raízes |
| B19 | `rootof(1,0)` | erro sem raiz | Constante |
| B20 | `rootof(t²-2,2)` | `InvalidIndex` | Limite |
| B21 | `equal(r(t²-2,1,2),r(t²-2,-2,-1))` | falso | Mesmo mínimo, diferentes embeddings |
| B22 | `equal(r(t²-2,1,2),r(6*t²-12,1,2))` | verdadeiro | Escala do polinômio |
| B23 | `compare_real(r(t²-2,-2,-1),0)` | Less | Sinal certificado |
| B24 | `compare_real(r(t²-2,1,2),7/5)` | Greater | Comparação com racional |
| B25 | `compare_real(r(t²-2,1,2),3/2)` | Less | Comparação reversa |
| B26 | `isolate_real(r(t²-2,1,2),200)` | largura <= 2^-200 e contém raiz (ou orçamento explicitamente insuficiente fora do perfil de teste) | Independência de double |
| B27 | `roots((2^100*t-2^100)*(2^100*t-2^100-1),real_only)` | `[1,1+2^-100]`, distintas | Raízes que arredondam ao mesmo double |
| B28 | `roots((t²-2)*((2^80*t-1)^2-2*(2^80)^2),real_only)` | `-sqrt(2), -sqrt(2)+2^-80, sqrt(2), sqrt(2)+2^-80`, ordem certificada | Raízes irracionais extremamente próximas |
| B29 | `compare_real(sqrt(2),p/q)` com `p=886731088897`, `q=627013566048` | Less (p²-2q²=1) | Sinal além da precisão de máquina |
| B30 | `minpoly(r(t²-2,1,2)^2)` | `t-2` | Redução a racional |
| B31 | `at(x^5-x-1,solve(x^5-x-1==0,x))` | zeros exatos para raízes reais suportadas; cinco zeros com fase C | Integração; não declarar completude complexa na B |
| B32 | `numv(rootof(x^3-2,0))` | aproximação positiva de `1.259921...`, com cota coerente | Integração numérica |
| B33 | `minpoly` de `rootof(p,k)` com x ligado no REPL | mesmo polinômio, se x é indeterminada local | Captura de variável |
| B34 | serializar e desserializar raiz negativa de `t²-2` | raiz negativa, não positiva | Persistência de embedding |
| B35 | `roots(p)` com fronteira contendo raiz racional | contagem correta sem duplicação | Sturm em endpoints |

B27/B28: usar orçamento suficiente para isolamento em alta precisão. Incluir casos variantes sem fatores conhecidos na entrada expandida, para evitar que o teste passe apenas por reconhecimento de produto.

## 10. Casos exatos fixos — composição, radicais e complexos C

Comparar valores semanticamente com oráculo independente ou converter ambos para coordenadas de um corpo de referência. Não usar exclusivamente `eq` da engine. `I` é raiz de `t²+1` com parte imaginária positiva.

### 10.1. Composição de corpos e números algébricos

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| C01 | `compose(Q(sqrt(2)),Q(sqrt(3)))` | grau 4; mapas válidos | Extensões independentes |
| C02 | `compose(Q(sqrt(2)),Q(sqrt(8)))` | grau 2 | Dependência disfarçada |
| C03 | `compose(Q(sqrt(2)),Q(2^(1/4)))` | grau 4 | Subcorpo |
| C04 | `compose(Q(sqrt(2)),Q(-sqrt(2)))` | grau 2, imagens opostas | Mesmo módulo, embeddings distintos |
| C05 | `compose(Q(sqrt(2)),Q(I))` | grau 4 | Mistura real e complexa |
| C06 | `compose(Q(cbrt(2)),Q(sqrt(3)))` | grau 6 | Graus coprimos |
| C07 | `compose(Q(sqrt(2)),Q(sqrt(2)+sqrt(3)))` | grau 4 | Elemento primitivo já existente |
| C08 | `compose(Q(cbrt(2)),Q(cbrt(2)*zeta3))` | grau 6 | Conjugados cúbicos; grau não é 9 |
| C09 | `sqrt(2)+sqrt(8)` | `3*sqrt(2)` | Coerção dependente |
| C10 | `sqrt(8)+sqrt(18)-5*sqrt(2)` | 0 | Igualdade entre formas |
| C11 | `(sqrt(2)+sqrt(3))*(sqrt(3)-sqrt(2))` | 1 | Multiplicação e cancelamento |
| C12 | `(sqrt(2)+sqrt(3))^4` | `49+20*sqrt(6)` | Produto de campos |
| C13 | `1/(sqrt(2)+sqrt(3))` | `sqrt(3)-sqrt(2)` | Inversão em grau 4 |
| C14 | `1/(sqrt(2)+sqrt(3)+sqrt(5))` | `(3*sqrt(2)+2*sqrt(3)-sqrt(30))/12` | Inversão em grau até 8 |
| C15 | `minpoly(sqrt(2)+sqrt(3))` | `t^4-10*t²+1` | Resultante + seleção |
| C16 | `minpoly(sqrt(2)+I)` | `t^4-2*t²+9` | Complexo não gaussiano |
| C17 | `minpoly(sqrt(2)*sqrt(8))` | `t-4` | Produto racional |
| C18 | `minpoly(cbrt(2)+sqrt(3))` | `t^6-9*t^4-4*t³+27*t²-36*t-23` | Grau 6 e coeficientes |
| C19 | `minpoly(sqrt(2)+sqrt(3)+sqrt(5))` | `t^8-40*t^6+352*t^4-960*t²+576` | Grau 8 |
| C20 | `find_embedding(Q(sqrt(3)),Q(sqrt(2)))` | `NotInField` | Não coerção (prova) |
| C21 | `find_embedding(Q(sqrt(8)),Q(sqrt(2)))` | imagem do gerador `2*sqrt(2)` | Coerção não trivial |
| C22 | `equal(sqrt(2)+sqrt(3),sqrt(3)+sqrt(2))` | verdadeiro | Ordem de composição |
| C23 | `equal(sqrt(2)+sqrt(3),sqrt(2)-sqrt(3))` | falso | Mesmos mínimos não bastam |
| C24 | `equal(rootof(t²-2,1),sqrt(2))` | verdadeiro | Representações distintas |
| C25 | `minpoly(1/(sqrt(2)+sqrt(3)))` | `t^4-10*t²+1` | Recíproco e raiz selecionada |
| C26 | `compose(K,K)` | grau original; mapas identidade semântica | Não duplicar corpo |
| C27 | `compose(K1,K2)` e `compose(K2,K1)` | mesmo grau e valores mapeados iguais, não exigir mesmo id/gerador | Comutatividade matemática |

### 10.2. Radicais e ramos

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| C28 | `sqrt(3+2*sqrt(2))` | `1+sqrt(2)` | Raiz principal aninhada |
| C29 | `sqrt(3-2*sqrt(2))` | `sqrt(2)-1` | Seleção do sinal |
| C30 | `sqrt(5+2*sqrt(6))` | `sqrt(2)+sqrt(3)` | Denesting |
| C31 | `sqrt(5-2*sqrt(6))` | `sqrt(3)-sqrt(2)` | Raiz positiva |
| C32 | `sqrt((1-sqrt(2))²)` | `sqrt(2)-1` | Não devolver base negativa |
| C33 | `sqrt(-2)*sqrt(-8)` | -4 | Regra inválida sqrt(a*b) |
| C34 | `sqrt(-2)*sqrt(8)` | `4*I` | Ramo misto |
| C35 | `sqrt(-1)` | I | Ramo principal |
| C36 | `(-8)^(1/3)` (potência principal) | `1+I*sqrt(3)` | Não usar raiz cúbica real |
| C37 | `real_root(-8,3)` (se exposta) | -2 | Operação real distinta |
| C38 | `(-8)^(2/3)` (principal) | `-2+2*I*sqrt(3)` | Ramo após potência |
| C39 | `(-1)^(-1/2)` | `-I` | Recíproco e ramo |
| C40 | `sqrt(I)` | `(1+I)/sqrt(2)` | Ramo complexo |
| C41 | `sqrt(-I)` | `(1-I)/sqrt(2)` | Ramo complexo conjugado |
| C42 | `sqrt((1+I)^2)` | `1+I` | Seleção correta |
| C43 | `sqrt((-1+I)^2)` | `1-I` | Evitar sqrt(z²)=z universal |
| C44 | `sqrt(0)` | 0 | Raiz zero |
| C45 | `0^(-1/3)` | erro de divisão por zero | Expoente racional negativo |
| C46 | `try_algebraic(pi)`, `try_algebraic(e)` | `NotAlgebraic` | Transcendentes conhecidos |
| C47 | `try_algebraic(x)` sem binding | não conversível/inconclusivo; preservar expressão | Símbolo livre não é prova de transcendência |
| C48 | `sqrt(x²)` com x real | `abs(x)` ou equivalente | Assumptions |
| C49 | `sqrt(x²)` sem assumptions | preservar ramo; não devolver x universalmente | Sem hipóteses indevidas |
| C50 | `sqrt(x²)` com x real não positivo | `-x` ou equivalente | Assumptions negativas |
| C51 | `try_algebraic(sqrt(x²+1))` sobre Q | não conversível para Qbar | Função algébrica não constante |

### 10.3. Raízes complexas certificadas

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| C52 | `roots(t²+1)` | `-I,+I` pela ordem proposta | Mesmo Re, desempate Im |
| C53 | `root_in_box(t²+1, Re=(-1/4,1/4), Im=(3/4,5/4))` | I | Seletor de raiz |
| C54 | `root_in_box(t²+1, Re=(-2,2), Im=(-2,2))` | `InvalidCertificate` | Duas raízes |
| C55 | `roots(t³-2)` | 1 real positiva e 2 complexas conjugadas, três valores distintos | Contagem e embeddings |
| C56 | `roots(t^5-t-1)` | 1 real e 4 não reais; 5 distintos | Quintica |
| C57 | `conjugate(conjugate(z))` para cada raiz de `t^5-t-1` | z | Involução |
| C58 | `conjugate(sqrt(2)+I)` | `sqrt(2)-I` | Conjugação em compositum |
| C59 | `(sqrt(2)+I)*conjugate(sqrt(2)+I)` | 3 | Norma complexa, distinta da norma de corpo |
| C60 | `compare_real(I,0)` | Unordered | C não ordenado |
| C61 | `roots((t²+1)^3)` | 2 distintos, multiplicidades 3 e 3 | Multiplicidades complexas |
| C62 | `roots(t^4+1)` | 4 raízes, 0 reais, todas satisfazem `z^4=-1` | Raízes da unidade |
| C63 | `roots((t²+1)*((t-2^-80)^2+1))` | `±I` e `2^-80±I`, ordem correta | Próximas em parte real |
| C64 | `roots((t²+1)*(t²+(1+2^-80)^2))` | quatro imaginárias puras distintas, ordenadas por Im | Próximas em parte imaginária |
| C65 | `at(x^3-2,solve(x^3-2==0,x))` | três zeros exatos | Solver e substituição |
| C66 | `at(x^5-x-1,solve(x^5-x-1==0,x))` | cinco zeros exatos | Solver genérico |
| C67 | `roots(t^3-2)` e produto `Π(t-r_i)` | `t³-2` exatamente, ou coeficientes certificados | Vieta e completude |
| C68 | `roots(t^5-t-1)` e soma das raízes | 0 | Vieta e cancelamento |

C67/C68 podem exigir compositum caro; aumentar o orçamento do harness ou verificar por algoritmo exato independente que não force construção de campo excessivo. Não substituir por tolerância e chamar de teste exato.

## 11. Casos exatos fixos — algoritmos sobre domínios D/E

### 11.1. Polinômios, cancelamento e matrizes

`a=sqrt(2)`, `b=sqrt(3)`, `K=Q(a)` salvo indicação. Comparar fatores mônicos como multiconjunto + unidade + multiplicidades; exigir prova de completude quando status for `Complete`.

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| D01 | `factor(x²-2,Q)` | irredutível | Domínio base |
| D02 | `factor(x²-2,K)` | `(x-a)*(x+a)` | Fatoração em extensão |
| D03 | `factor(x^4-2,K)` | `(x²-a)*(x²+a)` | Fatores não lineares |
| D04 | `factor(x^4+1,K)` | `(x²+a*x+1)*(x²-a*x+1)` | Fatoração não apenas raízes |
| D05 | `factor(x^4+1,Q(I))` | `(x²-I)*(x²+I)` | Domínio complexo |
| D06 | `factor(3*(x-a)^3*(x+a)^2,K)` | unidade 3, multiplicidades 3 e 2 | Square-free + unidade |
| D07 | `factor(x²-3,K)` | irredutível | Não promover a extensão maior implicitamente |
| D08 | `factor(x²-3,Q(a,b))` | `(x-b)*(x+b)` | Campo composto |
| D09 | `gcd(x²-2,x-a,K)` | `x-a` | Gcd mônico |
| D10 | `gcd((x-a)^3*(x+1),(x-a)^2*(x+2),K)` | `(x-a)^2` | Multiplicidades |
| D11 | `gcd(0,2*x-2*a,K)` | `x-a` | Normalização |
| D12 | `gcd(x-a,x+a,K)` | 1 | Não confundir conjugados |
| D13 | `divrem(x³-2*x+1,x-a,K)` | quociente `x²+a*x`, resto 1 | Divisão exata de polinômios |
| D14 | `divrem(x²+1,a*x+1,K)` | quociente `a*x/2-1/2`, resto `3/2` | Inversão do coeficiente líder |
| D15 | `divrem(p,0,K)` | `DivisionByZero` | Polinômio zero |
| D16 | `xgcd(x²-2,x-a,K)` | gcd `x-a`, Bézout certificado | Euclides não coprimo |
| D17 | `xgcd(x-a,x+a,K)` | gcd 1, Bézout certificado | Euclides coprimo |
| D18 | `cancel((x²-2)/(x-a),K)` | `x+a`, com exclusão original x=a quando aplicável | Preservar domínio |
| D19 | `apart(1/(x²-2),x,K)` | `(1/(x-a)-1/(x+a))/(2*a)` | Frações parciais |
| D20 | `apart(1/(x-a)^2/(x+a),x,K)` | `1/(2*a*(x-a)^2)-1/(8*(x-a))+1/(8*(x+a))` | Polo repetido |
| D21 | `det([[a,1],[2,a]])` | 0 | Cancelamento algébrico |
| D22 | `rank([[a,1],[2,a]])` | 1 | Pivô exatamente zero |
| D23 | `inverse([[a,1],[2,a]])` | singular | Não usar tolerância |
| D24 | `det([[a,1],[1,a]])` | 1 | Determinante |
| D25 | `inverse([[a,1],[1,a]])` | `[[a,-1],[-1,a]]` | Inversa exata |
| D26 | `solve([[a,1],[1,a]], [1,0])` | `[a,-1]` | Solução linear |
| D27 | `rank([[a²-2,1],[1,0]])` | 2 | Troca de pivô |
| D28 | `det([[1,a,b],[a,2,1],[b,1,3]])` sobre Q(a,b) | `2*a*b-7` | Determinante em corpo composto |

### 11.2. Ciclotômicos e trigonometria exata

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| D29 | `cyclotomic(1)` | `t-1` | Base |
| D30 | `cyclotomic(2)` | `t+1` | Base |
| D31 | `cyclotomic(8)` | `t^4+1` | Potência de primo |
| D32 | `cyclotomic(12)` | `t^4-t²+1` | Composto |
| D33 | `cyclotomic(15)` | `t^8-t^7+t^5-t^4+t³-t+1` | Coeficientes mistos |
| D34 | `cyclotomic(105)` | grau 48, coeficiente de t^7 = -2 | Não assumir coeficientes em {-1,0,1} |
| D35 | `root_of_unity(12,4)` | ordem 3, mínimo `t²+t+1` | Redução por gcd |
| D36 | `root_of_unity(7,0)` | 1 | Expoente zero |
| D37 | `root_of_unity(7,-1)` | conjugado de `root_of_unity(7,1)` | k negativo |
| D38 | `root_of_unity(0,1)` | erro de argumento | n inválido |
| D39 | `sin(pi/12)` | `(sqrt(6)-sqrt(2))/4` | Valor algébrico |
| D40 | `cos(pi/5)` | `(1+sqrt(5))/4` | Valor e ramo |
| D41 | `minpoly(2*cos(2*pi/7))` | `t³+t²-2*t-1` | Não tabelar ângulo |
| D42 | `cos(2*pi/7)+cos(4*pi/7)+cos(6*pi/7)` | `-1/2` | Soma de conjugados |
| D43 | `sin(pi/7)^2+cos(pi/7)^2` | 1 | Trigonometria em corpo algébrico |
| D44 | `exp(2*pi*I/17)^17` | 1 | Reconhecimento ciclotômico |
| D45 | `minpoly(exp(2*pi*I/17))` | `sum(t^j,j=0..16)` | Grau 16 |
| D46 | `cos(-2*pi/11)-cos(2*pi/11)` | 0 | Normalização de ângulo |
| D47 | `sin(2*pi/11)+sin(-2*pi/11)` | 0 | Sinal |
| D48 | `try_algebraic(sin(pi*x))` sem binding | não conversível para Qbar | Sem inferência indevida |

Para D34 e D45 configurar limites de grau adequados; o perfil mínimo embarcado pode recusar grau elevado explicitamente, mas o build de teste de funcionalidade deve conseguir executá-los.

### 11.3. Fase E — corpos de funções e extensões finitas

| ID | Entrada | Esperado | O que testa |
|---|---|---|---|
| E01 | `K=Q(x), L=K[y]/(y²-x²-1)`; `derive(y,x)` | `x/y` | Derivação implícita |
| E02 | mesmo L; `derive(y²-x²-1,x)` | 0 | Derivação respeita relação |
| E03 | mesmo L; `derive(1/y,x)` | `-x/y³` | Regra do inverso |
| E04 | `L=Q(x)[y]/(y³+x*y+1)`; `derive(y,x)` | `-y/(3*y²+x)` | Relação não binomial |
| E05 | mesmo L; `derive(y³+x*y+1,x)` | 0 | Redução exata |
| E06 | `make_extension(Q(sqrt(2)),t²-2)` | `ReducibleModulus` | Irredutibilidade relativa |
| E07 | `make_extension(Q(x),y²-x²)` | `ReducibleModulus` | Fatores no corpo de funções |
| E08 | `make_prime_field(7)`; `inv(3)` | 5 | Inversão modular |
| E09 | `make_prime_field(9)` | recusa de módulo composto | Campo vs anel |
| E10 | `GF(2)[t]/(t³+t+1)`; `a^7` | 1 | Extensão finita |
| E11 | mesmo corpo; `1/(a+1)` | `a²+a` | Euclides em característica 2 |
| E12 | `GF(2)[t]/(t²+1)` | `ReducibleModulus` | Derivada zero / inseparabilidade |
| E13 | `GF(3)[t]/(t²+1)`; `(a+1)^2` | `2*a` | Aritmética módulo 3 |
| E14 | avaliar E04 em ponto onde denominador zera | condição de singularidade ou recusa | Diferenciação formal vs avaliação pontual |

## 12. Testes gerados e metamórficos (obrigatórios)

As tabelas fixas anteriores são regressões, não prova de generalidade. O corpus deve conter polinômios novos e valores de coeficientes nunca vistos na implementação. Separar os oráculos do código de produção.

### 12.1. Geração de corpos irredutíveis com prova conhecida

Escolher primo p e grau n em 2..12. Gerar módulo mônico com todos os coeficientes abaixo do líder múltiplos de p e termo constante múltiplo de p, mas não de p². Pelo critério de Eisenstein, é irredutível. Variar todos os coeficientes, inclusive sinais, zeros intermediários e densidade. Não limitar a `t^n-p`.

Gerar também:

- Polinômios irredutíveis aleatórios aprovados por fatoração independente, incluindo os não-Eisenstein, recíprocos, translações e escalas racionais.
- Módulos redutíveis `f*g`, `f²`, `f*g*h`, com fatores de grau >=2 e sem raízes racionais. Certificado negativo: fatores conhecidos. Variar escala não unitária e expandir produto antes de enviar.
- Módulos de grau 1, racionais, esparsos/densos e com coeficientes BigInt.
- Aritmética em campos de mesmo módulo com representações escaladas e em contextos distintos.

Para fase A não é necessário isolar raízes: a aritmética do corpo abstrato independe do embedding.

### 12.2. Matriz de propriedades e oráculos

| ID | Propriedade gerada | Resultado esperado | Falha que procura |
|---|---|---|---|
| P01 | `a+b` vs referência | mesmos coeficientes | Soma incorreta |
| P02 | `a*b` vs referência | mesmos coeficientes | Redução/multiplicação incorreta |
| P03 | `inv(a)` vs Euclides externo, a != 0 | mesmos coeficientes | Inverso errado |
| P04 | `pow(a,k)` vs referência, k positivo/negativo/zero | mesmos coeficientes | Expoentes e inverso |
| P05 | `a+b=b+a`, `a*b=b*a` | igualdade exata | Ordem de operandos |
| P06 | `(a+b)+c=a+(b+c)`; idem produto | igualdade exata | Associatividade |
| P07 | `a*(b+c)=a*b+a*c` | igualdade exata | Distributividade |
| P08 | `a+0=a`, `a*1=a`, `a*0=0`, `a-a=0` | igualdade exata | Identidades |
| P09 | `(a*b)/b=a` para b != 0 | igualdade exata | Divisão e coerção |
| P10 | `inv(inv(a))=a` | igualdade exata | Inversão |
| P11 | `a^(k+l)=a^k*a^l` para a != 0 | igualdade exata | Potências |
| P12 | `reduce(a+m*q)=reduce(a)` com q aleatório | mesmos vetores | Redução geral, não casos conhecidos |
| P13 | `degree(reduce(a)) < n`, reduzir duas vezes | mesmo vetor | Normalização e idempotência |
| P14 | `norm(a*b)=norm(a)*norm(b)` | racional exato | Determinante/norma |
| P15 | `trace(a+b)=trace(a)+trace(b)` | racional exato | Traço |
| P16 | `norm(inv(a))*norm(a)=1` | 1 | Norma de inverso |
| P17 | `trace(r)=n*r`, `norm(r)=r^n` | racional exato | Escalares e grau |
| P18 | `minpoly(a)(a)=0` | vetor zero verificado externamente | Anulação |
| P19 | minpoly(a) vs dependência linear externa | mesmo polinômio mônico | Minimalidade, não só anulação |
| P20 | `deg(minpoly(a))` divide n | verdadeiro | Subcorpos |
| P21 | `charpoly(M_a)=minpoly(a)^(n/d)` | igualdade de polinômios | Grau correto |
| P22 | `a != b` quando vetores distintos | falso para igualdade | Engine que responde sempre true |
| P23 | `a+0` vs `a+1` | distintos | Engine constante |
| P24 | mudar um coeficiente de módulo mantendo grau | resultado externo alterado quando aplicável | Cache indexado só pelo grau |
| P25 | mudar um coeficiente de operando | resultado externo alterado quando aplicável | Lookup por forma |
| P26 | módulo `m` vs `r*m` com racional não zero | mesmos resultados | Normalização |
| P27 | `a` vs `-a` em embeddings distintos de m | distinção se valores distintos | Cache de raiz incorreto |
| P28 | `q*g+r=p`, `deg(r)<deg(g)` | certificado independente | Divisão polinomial sobre K |
| P29 | `s*p+t*q=gcd(p,q)` e g divide p,q | certificado independente | Gcd máximo e Bézout |
| P30 | reconstrução de fatoração e multiplicidades | p exato; fatores irredutíveis externamente | Fatoração parcial marcada completa |
| P31 | `M*inverse(M)=I`, referência independente | matriz identidade | Matriz sobre K |
| P32 | produto de matrizes invertíveis geradas com determinante conhecido | determinante esperado | Determinante não trivial |
| P33 | `rank(U*D*V)=rank(D)` com U,V invertíveis | rank conhecido | Pivoteamento e singularidade |
| P34 | `serialize/deserialize` | valor e embedding iguais | Persistência |
| P35 | `refine(I,bits+delta)` | caixa contida na anterior ou interseção não vazia, ambas certificadas | Refinamento e consistência |
| P36 | `compose` e mapas: `map(u*v)=map(u)*map(v)` | igualdade exata | Homomorfismo |
| P37 | composição de corpos dependentes vs referência | grau correto e mapas | Produto de graus indevido |
| P38 | conjugação preserva soma/produto e é involutiva | igualdade exata | Embeddings complexos |
| P39 | `zeta_n^n=1` e `zeta_n^(n/p)!=1` para cada primo p | n | verdadeiro |
| P40 | `prod_{d    n} Phi_d=t^n-1`, grau `phi(n)` | igualdade exata |  |
| P41 | mutar ramo de entrada mantendo polinômio | raiz selecionada diferente quando aplicável | Seleção por minpoly apenas |
| P42 | `D(a*b)=D(a)*b+a*D(b)` | igualdade exata | Derivação em extensão funcional |
| P43 | `D(m(x,y))=0` em função algébrica | zero exato | Derivação bem definida no quociente |
| P44 | `inv(0)` e divisão por zero gerado por relação | erro | Zero escondido |

### 12.3. Metamorfismos para impedir soluções específicas

- **Mudança de gerador afim:** dado a raiz de m e r != 0, s racionais, definir b=r*a+s. O módulo de b é `r^n*m((t-s)/r)` para m mônico. Transformar coeficientes por substituição `a=(b-s)/r`. Comparar resultados de operações em ambos os corpos após mapear de volta. Variar r,s incluindo negativos e frações. Testa que o algoritmo não reconhece apenas `sqrt(2)` e polinômios binomiais.
- **Representações redundantes:** adicionar múltiplo aleatório de m aos vetores de entrada, permutar termos e fatorar/expandir expressão. O resultado não muda. Em teste de parser, renomear a variável local e usar diferentes grafias exatas de racionais.
- **Parâmetros não enumerados:** usar primos e radicandos sorteados; em `Q(sqrt(d))` para d square-free positivo, comparar `(r+s*a)^-1=(r-s*a)/(r²-d*s²)` para r,s racionais com denominador não zero. A expressão da direita é calculada no harness, não na engine.
- **Dependência controlada:** gerar d,e square-free positivos distintos, de classes quadradas independentes; `Q(sqrt(d),sqrt(e))` tem grau 4. Gerar múltiplos quadrados de d para exigir grau 2 e corpos de grau 4 para incluir subcorpos. Usar representação independente de quatro coordenadas com `a²=d,b²=e`.
- **Polinômio transformado e raiz:** se `p(a)=0`, a raiz de `q(t)=r^n*p((t-s)/r)` é `r*a+s`. Para r negativo a ordem real inverte; validar seleção por intervalo e índice. Para complexos, transformar caixa e reordenar pela convenção.
- **Conjugados:** gerar múltiplas raízes de mesmo módulo, usar a mesma sequência de operações e verificar diferenças de embedding, não só a relação m(a)=0.
- **Pares quase iguais:** gerar `a` e `a+2^-k` com k em 54..512. A comparação precisa devolver `Less`, ou `Unknown/BudgetExceeded` somente quando orçamento artificialmente baixo. Nunca `Equal` por arredondamento. Gerar racionais por convergentes de frações contínuas de sqrt(d) para sinais difíceis.
- **Fatoração construída:** gerar produtos de fatores lineares e quadráticos comprovadamente irredutíveis sobre K (validar com oráculo externo). Expandir e embaralhar. Requer recuperação do multiconjunto, multiplicidades e unidade. Para polinômios aleatórios não construídos, usar fatoração externa.
- **Anti-cache:** intercalar casos com mesmo formato, diferentes módulos/embeddings/contextos; repetir um caso após falha por orçamento e após reset. Resultados não dependem da ordem de execução.
- **Controles negativos:** para toda igualdade positiva, gerar ao menos uma variante falsa verificável, por exemplo acrescentar racional não nulo ou trocar raiz. Para cada certificado, mutar um coeficiente/intervalo de modo que ele se torne inválido e exigir recusa.

## 13. Gerador executável de oráculos independentes (host Python)

Salvar o bloco abaixo como `tools/gen_algebraic_cases.py`, em ambiente host com Python 3 e SymPy 1.14. O script não chama symmath e não é ligado ao binário embarcado. Gera JSON Lines com números racionais em strings, coeficientes em ordem crescente e resultados esperados. Cada linha representa um corpo e vários operandos. O harness C++ deve consumir o arquivo em runtime, construir o corpo, calcular cada operação e comparar vetores/polinômios racionalmente. Não gerar código C++ especializado para cada linha.

O oráculo utiliza SymPy para restos polinomiais e inversão; norma/traço via matriz de multiplicação, mínimo via primeira dependência linear. Para reduzir risco de bugs correlacionados, acrescentar os testes metamórficos da seção 12 e uma segunda referência baseada em resultantes/FLINT para subconjuntos. Este gerador é de fase A; não certifica isolamento complexo nem executa o CAS.

```python
import argparse
import json
import random
import sympy as S

T = S.Symbol('t')
Q = S.QQ


def poly(xs):
    return S.Poly(sum(S.Rational(c)*T**i for i, c in enumerate(xs)), T, domain=Q)


def vec(p):
    if p.is_zero:
        return []
    return [str(p.nth(i)) for i in range(int(p.degree())+1)]


def rand_q(rng, bits=5):
    return S.Rational(rng.randint(-(1 << bits), 1 << bits),
                      rng.randint(1, 1 << min(bits, 8)))


def eisenstein(rng, n):
    p = rng.choice([2, 3, 5, 7, 11, 13, 17, 19])
    v = [p*rng.randint(-8, 8) for _ in range(n)] + [1]
    c = rng.choice([i for i in range(-12, 13) if i % p])
    v[0] = p*c
    return poly(v)


def affine_modulus(m, r, s):
    return S.Poly(S.expand(r**m.degree()*m.as_expr().subs(T, (T-s)/r)),
                  T, domain=Q).monic()


def pow_mod(a, k, m):
    if k < 0:
        a = a.invert(m)
        k = -k
    result = poly([1])
    while k:
        if k & 1:
            result = (result*a).rem(m)
        k >>= 1
        if k:
            a = (a*a).rem(m)
    return result


def coord(p, n):
    return S.Matrix([p.nth(i) for i in range(n)])


def matrix_invariants(a, m):
    n = int(m.degree())
    columns = [coord((a*poly([0]*j+[1])).rem(m), n) for j in range(n)]
    M = S.Matrix.hstack(*columns)
    # charpoly + gcd with derivative gives its square-free part.
    # For multiplication by an element of a number field the charpoly
    # is a power of its irreducible minimal polynomial.
    cp = S.Poly(M.charpoly(T).as_expr(), T, domain=Q)
    mp = cp.exquo(cp.gcd(cp.diff())).monic()
    # Independent check using first exact linear dependence of powers.
    powers = [coord(poly([1]), n)]
    p = poly([1])
    for d in range(1, n+1):
        p = (p*a).rem(m)
        v = coord(p, n)
        U = S.Matrix.hstack(*powers)
        if U.row_join(v).rank() == d:
            c, params = U.gauss_jordan_solve(-v)
            assert params.rows == 0
            independent_mp = poly(list(c)+[1])
            assert independent_mp == mp
            break
        powers.append(v)
    else:
        raise AssertionError('no dependence by degree n')
    return str(M.trace()), str(M.det()), vec(mp)


def generate(seed, count):
    rng = random.Random(seed)
    for i in range(count):
        n = 2 + i % 11   # 2..12
        m = eisenstein(rng, n)
        family = 'eisenstein'
        if i % 4 == 1:
            r = rng.choice([S.Rational(-3, 2), S.Rational(2, 3), S.Integer(3)])
            m = affine_modulus(m, r, rand_q(rng))
            family = 'affine'
        elif i % 4 == 2:
            # Reciprocal of irreducible nonzero-constant polynomial.
            m = poly(list(reversed(vec(m)))).monic()
            family = 'reciprocal'
        elif i % 4 == 3:
            # General random monic polynomial; independent irreducibility oracle.
            for _ in range(40):
                candidate = poly([rng.randint(-9, 9) for _ in range(n)]+[1])
                if candidate.is_irreducible:
                    m = candidate
                    family = 'random_irreducible'
                    break
        assert m.is_irreducible
        bits = 80 if i % 13 == 0 else 5
        A = poly([rand_q(rng, bits) for _ in range(n+3)])
        B = poly([rand_q(rng) for _ in range(n+1)])
        C = poly([rand_q(rng) for _ in range(n)])
        a, b, c = [v.rem(m) for v in (A, B, C)]
        if a.is_zero:
            A = a = poly([1])
        if b.is_zero:
            B = b = poly([2])
        k = rng.choice([-7, -3, -1, 0, 1, 2, 5, 9])
        q = poly([rand_q(rng) for _ in range(n+2)])
        scale = rng.choice([S.Rational(-3, 7), S.Integer(2), S.Integer(-5)])
        # Keep expensive invariants in a deterministic subset.
        invariants = {}
        if i % 5 == 0 and n <= 7 and bits <= 5:
            tr, norm, mp = matrix_invariants(a, m)
            invariants = {'trace_a': tr, 'norm_a': norm, 'minpoly_a': mp}
        expected = {
            'reduce_a': vec(a), 'reduce_b': vec(b), 'reduce_c': vec(c),
            'add': vec((a+b).rem(m)), 'sub': vec((a-b).rem(m)),
            'mul': vec((a*b).rem(m)), 'neg_a': vec(-a),
            'inv_a': vec(a.invert(m)), 'div_ab': vec((a*b.invert(m)).rem(m)),
            'pow_a_k': vec(pow_mod(a, k, m)),
            'distribute': vec((a*(b+c)).rem(m)),
            'zero_from_modulus': [], 'one_from_inverse': ['1'],
            'equal_a_a_plus_one': False,
        }
        expected.update(invariants)
        yield {
            'id': f'{seed}:{i}', 'family': family,
            'modulus': vec(m), 'scaled_modulus': vec(m.mul_ground(scale)),
            'degree': n, 'a': vec(A), 'b': vec(B), 'c': vec(C), 'k': k,
            'redundant_a': vec(A+m*q), 'expected': expected,
        }
        if i % 5 == 0:
            # Negative fixture: both factors have degree >= 2, with no
            # rational roots; rejecting only rational roots is insufficient.
            bad = m*eisenstein(rng, 2+(i % 3))
            yield {'id': f'{seed}:{i}:red', 'modulus': vec(bad),
                   'expected_error': 'ReducibleModulus'}


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--seed', type=lambda s: int(s, 0), default=0xA19EB4)
    ap.add_argument('--count', type=int, default=100)
    args = ap.parse_args()
    for case in generate(args.seed, args.count):
        print(json.dumps(case, separators=(',', ':')))
```

Exemplo de execução:

```sh
python tools/gen_algebraic_cases.py --seed 0xA19EB4 --count 100 > /tmp/alg_cases.jsonl
# nome de binário ilustrativo, implementar harness ligado à API pública:
./build/tests/algebraic_harness --input /tmp/alg_cases.jsonl
```

### 13.1. Pseudocódigo do harness C++ (adaptar ao framework existente)

```cpp
for (const auto& tc : read_jsonl(input)) {
    Context ctx = make_test_context(limits);
    auto F = make_field(ctx, parse_qpoly(tc.modulus));
    if (tc.expected_error) {
        REQUIRE_ERROR(F, tc.expected_error);
        continue;
    }
    REQUIRE_OK(F);
    REQUIRE_EQ(degree(ctx, *F), tc.degree);
    auto a = require_ok(from_coefficients(ctx, *F, parse_qvec(tc.a)));
    auto b = require_ok(from_coefficients(ctx, *F, parse_qvec(tc.b)));
    auto c = require_ok(from_coefficients(ctx, *F, parse_qvec(tc.c)));
    // compare_qvec usa racional exato, NÃO equivalence/simplify do CAS
    check_coeffs(ctx, a, tc.expected.reduce_a);
    check_coeffs(ctx, b, tc.expected.reduce_b);
    check_coeffs(ctx, c, tc.expected.reduce_c);
    check_coeffs(ctx, add(ctx,a,b), tc.expected.add);
    check_coeffs(ctx, sub(ctx,a,b), tc.expected.sub);
    check_coeffs(ctx, mul(ctx,a,b), tc.expected.mul);
    check_coeffs(ctx, neg(ctx,a), tc.expected.neg_a);
    check_coeffs(ctx, inv(ctx,a), tc.expected.inv_a);
    check_coeffs(ctx, div(ctx,a,b), tc.expected.div_ab);
    check_coeffs(ctx, pow(ctx,a,tc.k), tc.expected.pow_a_k);
    check_coeffs(ctx, mul(ctx,a,add(ctx,b,c).value()), tc.expected.distribute);
    check_coeffs(ctx, add(ctx,mul(ctx,a,b).value(),mul(ctx,a,c).value()),
                 tc.expected.distribute);
    check_coeffs(ctx, from_coefficients(ctx,*F,parse_qvec(tc.redundant_a)),
                 tc.expected.reduce_a);
    auto F2 = require_ok(make_field(ctx,parse_qpoly(tc.scaled_modulus)));
    auto a2 = require_ok(from_coefficients(ctx,F2,parse_qvec(tc.a)));
    auto b2 = require_ok(from_coefficients(ctx,F2,parse_qvec(tc.b)));
    check_coeffs(ctx, mul(ctx,a2,b2), tc.expected.mul);
    check_coeffs(ctx, eval(ctx,parse_qpoly(tc.modulus),generator(ctx,*F).value()), {});
    check_coeffs(ctx, mul(ctx,a,inv(ctx,a).value()), {"1"});
    REQUIRE_FALSE(equal_same_field(ctx,a,add(ctx,a,one(ctx,*F).value()).value()).value());
    if (tc.expected.has_minpoly) {
        check_qpoly(minpoly(ctx,a),tc.expected.minpoly_a);
        check_qscalar(trace(ctx,a),tc.expected.trace_a);
        check_qscalar(norm(ctx,a),tc.expected.norm_a);
    }
}
```

O harness deve desembrulhar `Result` com checagem de sucesso antes de acessar `.value()`. Os nomes `REQUIRE_*` e `check_*` são ilustrativos. A infraestrutura JSON/CLI é apenas host; se já houver runner existente, integrar nele. O C++ de produção não deve depender de SymPy, JSON de fixtures ou scripts Python.

### 13.2. Geradores complementares (B–E)

| Família | Construção independente | Resultado esperado |
|---|---|---|
| R1 raízes racionais | produtos de `(q*t-p)^k` com p/q distintos e ordem embaralhada | lista ordenada, multiplicidades conhecidas |
| R2 reais irracionais | `(t-s)^2-d*r²`, d square-free, r>0; produtos com escalas | `s±r*sqrt(d)`, intervalos independentes via bisseção racional de sqrt(d) |
| R3 raízes complexas | `(t-u)^2+v²`, u,v racionais, v>0 | `u±I*v`, caixas exatas, multiplicidades |
| R4 raízes próximas | R1/R2/R3 com deslocamentos 2^-k | contagem, desigualdade e ordem corretas |
| R5 polinômio geral | SymPy `Poly.intervals`/`CRootOf` ou FLINT isolando raízes | mesma contagem; certificados compatíveis com região de referência |
| R6 polinômio sem raízes reais | produtos de quadráticos positivos ou soma `g(t)^2+c`, c>0 | nenhuma raiz real, prova |
| R7 ramo principal | gerar z=r+s*I com r>0 ou r=0,s>=0, comparar sqrt(z²)=z; também z com r<0 | z ou -z segundo ramo, inclusive eixo imaginário |
| R8 campos biquadráticos | base `[1,a,b,ab]`, a²=d,b²=e, calcular convolução de 4 coeficientes externamente | operações e grau 4, ou grau 2 em variantes dependentes |
| R9 minpoly | gerar elemento escalar, de subcorpo e primitivo em extensão; `minimal_polynomial` externo | polinômio mínimo, não apenas anulador |
| R10 compositum | `primitive_element`/`to_number_field` externo; coordenadas verificadas por substituição | grau e mapas embutidos corretos |
| R11 fatoração K[x] | `factor_list(..., extension=...)` externo ou produto construído de fatores certificados | multiconjunto, multiplicidades e unidade |
| R12 matrizes | matrizes triangulares e produtos de matrizes elementares exatas com rank/det conhecido | rank/det/inversa/solução |
| R13 ciclotômicos | `cyclotomic_poly`, `totient`, divisores e ordem por teste de potências | polinômios, grau e ordem corretos |
| R14 funções algébricas | gerador com relação `y^n-g(x)` irredutível (g com valuation coprima a n, por exemplo raiz simples) | `y'=g'(x)/(n*y^(n-1))`, Leibniz e quociente |
| R15 corpos finitos | tabela de aritmética independente de graus pequenos; enumerar elementos não nulos | inversos, ordem divide q-1, `a^q=a`, distributividade |

Para R5, evitar usar apenas `evalf` como oráculo. Comparar intervalos certificados ou reconstruir a prova de contagem por aritmética exata. Para R7, incluir casos de fronteira com r=0 e sinal da parte imaginária. Para R8, tratar a escolha do embedding positivo e testar outros sinais separadamente. Para R10, não comparar ids internos nem gerador primitivo específico; comparar mapas matemáticos e graus. Os testes externos podem ser lentos, portanto distribuir entre smoke, CI e nightly.

## 14. Robustez, fuzz, limites e regressões do motor

| ID | Entrada/ação adversarial | Resultado esperado | O que testa |
|---|---|---|---|
| F01 | polinômio nulo, sem líder, grau declarado inconsistente | erro, sem leitura fora de limites | Validação |
| F02 | racional com denominador zero em entrada serializada | erro | Invariante racional |
| F03 | tamanho de vetor e grau que excedem capacidade configurada | `BudgetExceeded`/erro | Overflow de tamanho |
| F04 | `max_degree=3`, tentar criar grau 5 | recusa de orçamento | Limites de grau |
| F05 | multiplicar campos independentes de graus 5 e 7 com limite 16, quando grau composto comprovadamente 35 | `BudgetExceeded` | Explosão combinatória |
| F06 | grau de módulo alto, coeficientes enormes | resultado exato ou recusa explícita | Crescimento de bits |
| F07 | expoente `INT64_MIN`, `INT64_MAX` | resultado correto para raiz da unidade ou recusa controlada | Overflow de sinal |
| F08 | raiz real com separação abaixo do limite de refinamento | `Unknown`/`BudgetExceeded`, nunca igual por aproximação | Comparação difícil |
| F09 | caixa com raiz na fronteira | erro/ajuste certificado, sem contagem falsa | Certificação |
| F10 | certificado de irredução incompatível com módulo | recusa | Validação de certificado |
| F11 | permutar índices/embeddings em serialização | valor correspondente ou erro se inconsistência | Identidade de raiz |
| F12 | truncar ou corromper representação persistente | erro, sem crash | Parser robusto |
| F13 | falha de alocação injetada em cada etapa | `OutOfMemory`, sem leak ou estado parcial | Atomicidade |
| F14 | executar caso válido após F13/F04/F08 | resultado original | Recuperação |
| F15 | alternar 10 mil contextos e destruir | sem leak/use-after-free | Vida útil |
| F16 | operar objetos com id inválido ou de contexto diferente | erro | Handles |
| F17 | cache saturado com módulos e embeddings distintos | resultados invariantes, memória limitada | Cache |
| F18 | `inv(0)` produzido por expressão longa múltipla de m | `DivisionByZero` | Zero escondido |
| F19 | símbolo que coincide com nome do gerador ou variável de saída | binding correto | Escopo |
| F20 | `sqrt(x²)` com assumptions incompatíveis | preservar política de inconsistência existente, sem concluir arbitrariamente | Hipóteses |
| F21 | `pi`, `e`, float aproximado e racionais muito próximos | não converter aproximação em algébrico exato | Semântica numérica |
| F22 | `cancel` com polo removível | preservar exclusões quando contrato exigir | Equivalência pontual |
| F23 | construir `rootof` com polinômio redutível sem fator selecionável no orçamento | recusa, nunca corpo falso | Integridade |
| F24 | repetir todas as operações com ordem de testes embaralhada | resultados idênticos | Dependência de estado |
| F25 | build sem módulo algébrico | aritmética e REPL antigos funcionam | Feature gating |
| F26 | mesma expressão antes e depois da mudança, sem algébricos | resultado/status compatíveis | Regressão geral |
| F27 | árvore de expressão/DAG muito profundo e repetido | limite controlado, sem stack overflow | Traversal |
| F28 | resultados de operações que reduzem para racional/zero | mesma representação pública racional já existente | Integração com engine |
| F29 | teste de format/parse round-trip de `rootof` | mesmo valor, não só mesmo texto | Persistência via REPL |
| F30 | polinômio redutível sem raízes racionais, variando grau | recusa certificada | Não confundir ausência de raízes com irredução |

Fuzz determinístico: usar PRNG de especificação estável (PCG32/xorshift com estado e largura definidos), nunca `rand()` da libc se a reprodutibilidade entre plataformas for requisito. Gerar sequências de operações com DAGs, limitar complexidade, registrar seed e entrada mínima falha. Incluir fuzz de certificados inválidos, polinômios longos e serialização. Usar sanitizers (ASan/UBSan/LSan) no host e assertivas de invariantes em debug. Release não deve depender de assert para validação de entrada.

### 14.1. Mutation testing — verificar se os testes realmente detectam erros

Criar mutantes temporários da implementação genérica (host, não produção). Cada mutante deve ser eliminado por pelo menos um teste apropriado:

| Mutação | Testes que devem falhar |
|---|---|
| remover redução em multiplicação | A25, A35, P02/P13 |
| inverter sinal da relação m | A25, A39, P02 |
| ignorar coeficiente líder não mônico | A05/A48, P26 |
| inverter só o termo constante | A27/A36/A47, P03 |
| tratar expoente negativo como positivo | A30/A51, P04 |
| aceitar todo square-free como irredutível | A08/A10/A11, F30 |
| comparar apenas polinômio mínimo | B21/C23, P27 |
| usar double para igualdade real | B27/B28/B29, R4 |
| devolver `true` para toda igualdade | A55, C23, P22/P23 |
| retornar sempre zero/um para operações | A23–A47 e P01–P04 |
| retornar característico como mínimo | A63/A67/A68/A69, P19/P21 |
| usar grau produto sempre no compositum | C02/C03/C04/C08, P37 |
| confundir sqrt(z²) com z | C32/C43/C49, R7 |
| perder multiplicidades na fatoração | D06, P30 |
| marcar fatoração parcial como completa | D03/D04, P30 |
| cache indexado por grau, não pelo módulo | P24/F17 |
| cache indexado pelo módulo, não embedding | B21/P27/F17 |
| ignorar orçamento | F04–F08 |
| retornar status numérico como exato | F21 e testes de `numv` |

Mutation score deve considerar apenas mutantes não equivalentes. Se um mutante sobrevive, criar teste que revele a falha, não simplesmente aumentar quantidade de exemplos semelhantes. Mutation testing não prova correção, mas mede sensibilidade do corpus.

## 15. CI e critérios de aceite

### 15.1. Perfis sugeridos

| Perfil | Quantidade / frequência | Objetivo |
|---|---|---|
| Smoke | todos os casos fixos da fase, 100 corpos gerados | feedback rápido |
| PR CI | 500–2.000 corpos/variantes, 10.000 operações, regressão do motor | cobertura geral |
| Nightly | >= 10.000 corpos/variantes, >= 100.000 operações, fuzz e casos adversariais | falhas raras |
| Differential | subconjunto de 100–1.000 casos por família, SymPy/FLINT | oráculo independente |
| Mutation | mutantes selecionados por operação | detectar testes fracos |
| Embedded | corpus compacto representativo + medição de ROM/RAM | alvo real |

Os números são metas propostas, ajustar ao custo observado. Os testes caros de fatoração/isolamento não precisam ter o mesmo volume dos testes de soma/multiplicação. Distribuir seeds, graus, tipos de módulo e complexidade; reportar cobertura por categoria, não apenas total. Em nightly, registrar seed, versão/commit, flags, orçamento, caso mínimo e valores esperado/obtido.

### 15.2. Checklist por fase

- [ ] A: campos validados, vetores canônicos, aritmética exata, Euclides, inversão, trace/norm/minpoly, erros de domínio; A/P/F pertinentes aprovados com oráculo externo.
- [ ] B: `rootof` real operacional; intervalos isolantes, sinal exato, raízes próximas, round-trip e `at`/`numv`; B/R/F pertinentes aprovados.
- [ ] C: isolamento complexo e ordenação certificada; compositum, mapas e dependências; igualdade entre corpos e ramos; C/P/R pertinentes aprovados.
- [ ] D: algoritmos polinomiais e matrizes, fatoração com status de completude, ciclotômicos genéricos; D/P/R pertinentes aprovados.
- [ ] E: extensão de corpos de funções e/ou finitos conforme escopo aprovado; E/P/R pertinentes aprovados.
- [ ] Nenhum erro de sanitizer, leak, crash, overflow indefinido ou timeout sem status controlado.
- [ ] Testes negativos não retornam `true` ou `Complete` por conveniência; nenhum resultado aproximado passa como prova exata.
- [ ] Todos os casos fixos conferidos independentemente; gerador de oráculos separado da produção.
- [ ] Novos seeds são executáveis pelo mesmo binário sem recompilação; não há regras para fixtures no código de produção.
- [ ] Regressão de aritmética racional, complexa gaussiana, funções simbólicas, solver e parser aprovada.
- [ ] Relatório de tamanho ROM antes/depois por fase, seções e custo de RAM/CPU; decisão explícita sobre feature gates e tamanho do build completo.
- [ ] Documentação atualizada: capítulo novo sobre extensões, referências cruzadas em aritmética/equações/polinômios, exemplos reais obtidos do binário, API C++ e status de limitações.

### 15.3. Entregáveis da implementação

Sugestão de divisão lógica, não imposição de layout físico: núcleo `algebraic_field` (A), `algebraic_root` (B/C), `algebraic_compositum` (C), adaptador de domínios para polinômios/matrizes (D), extensão funcional (E), façade C++, testes unitários, harness diferencial, benchmarks e documentação. Consolidar arquivos se isso reduzir duplicação ou facilitar link. Não criar uma hierarquia enorme de classes virtuais apenas por analogia com FriCAS.

Prioridade: implementar primeiro um corpo abstrato genérico, correto e bem testado. Em seguida, tornar `rootof` operacional usando isolamento certificado. Só então estender o simplificador, combinar campos e generalizar os algoritmos. Não começar por dezenas de identidades trigonométricas ou regras especiais de radicais.
