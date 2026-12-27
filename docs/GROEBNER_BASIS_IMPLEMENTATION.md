# Bases de Gröbner — especificação de implementação e testes para um CAS embarcado

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: implementação e V00–V20/E01–E09 no host já pousaram no mesmo commit deste doc; restam hardware/stress (ver DoD marcada abaixo).

**Escopo:** implementar uma infraestrutura exata de bases de Gröbner, redução
polinomial multivariada e eliminação, com prioridade para código pequeno em ROM.
Destina-se a um CAS em que aumentar o trabalho de CPU e/ou RAM é aceitável, mas
o crescimento do binário deve ser controlado. Os testes pesados são opt-in:
não constituem requisito de execução bem-sucedida em todos os dispositivos.

## 1. Contrato matemático e API

Considere um corpo de coeficientes K e polinômios em K[x1,...,xn].
Dados os geradores F = [f1,...,fm], construir G tal que:

- ideal(G) = ideal(F), ou seja, não adicionar soluções espúrias nem perdê-las;
- os monômios líderes de G geram o ideal de monômios líderes de ideal(F);
- após normalização e inter-redução, G é a base de Gröbner **reduzida**:
  cada polinômio é mônico, e nenhum de seus monômios é divisível pelo
  monômio líder de qualquer outro elemento da base;
- para um corpo, variáveis ordenadas e ordem monomial fixos, essa base
  reduzida é única, desconsiderando a ordem da lista.

Inicialmente suportar Q (frações exatas); se existir infraestrutura de
aritmética modular, suportar também GF(p), somente para p primo. Não confundir
Q[x] com Z[x]: dividir pelo coeficiente líder é válido no corpo. Inteiros de
entrada são promovidos a Q. Não usar float, epsilon, ou arredondamento em
testes de coeficiente zero.

API proposta (nomes ilustrativos, adaptar à API pública real do CAS):

```text
groebner(F, vars, order=LEX, domain=QQ, limits=None) -> Result
polynomial_reduce(f, G, vars, order, domain) -> remainder
is_groebner(G, vars, order, domain) -> bool
eliminate(F, vars, eliminated, domain=QQ, limits=None) -> Result
ideal_contains(G, f, vars, order, domain) -> bool   # exige G ser base
```

`F` é uma lista de polinômios ou equações normalizadas lhs-rhs. Uma equação
racional não é automaticamente um polinômio: limpar denominadores pode
introduzir soluções espúrias. Expressões com funções não polinomiais,
expoente negativo, variável não declarada ou coeficientes não pertencentes
ao corpo devem ser rejeitadas nesta API. A camada Solve pode ter uma
transformação separada, preservando restrições e validando candidatos.

Casos especiais:

- entrada vazia, ou todos os geradores zero -> [] (ideal zero);
- gerador constante não nulo -> [1] (ideal unitário);
- [] não significa ausência de soluções; toda atribuição satisfaz 0=0;
- [1] significa nenhuma solução no fecho algébrico de K, portanto nenhuma
  solução em K; se G != [1], isso NÃO garante solução em Q ou R.
  Exemplo: [x^2+1] não possui raiz real, mas possui raízes complexas.

O comando não precisa suportar sistemas transcendentes, inequações,
quantificadores ou resolver numericamente raízes. São camadas distintas.

## 2. Representação compacta em ROM

Reaproveitar a implementação atual de polinômios e aritmética exata antes
de introduzir classes ou especializações adicionais.

```text
Monomial = vetor de expoentes não negativos (e1,...,en)
Term     = (coefficient, Monomial)
Poly     = lista esparsa de Term, sem coeficientes zero e ordenada
Ring     = (vars, domain, order)
```

Operações mínimas:

| Operação | Definição |
|---|---|
| LM(f) | monômio líder conforme a ordem vigente |
| LC(f) | coeficiente líder |
| LT(f) | LC(f) * LM(f) |
| divides(a,b) | forall i: a[i] <= b[i] |
| quotient(b,a) | b[i] - a[i], se a divide b |
| lcm(a,b) | max(a[i],b[i]) componente a componente |
| coprime(a,b) | forall i: min(a[i],b[i]) == 0 |
| mul_term(f,c,e) | multiplica f pelo termo c*x^e; não precisa convolução geral |
| add/sub(f,g) | merge linear se termos já ordenados |
| monic(f) | f / LC(f), para f != 0 |

É importante detectar overflow de expoentes, graus, contadores e produtos de
tamanho. Se a representação de expoente for compacta (ex. 16 bits), deve haver
promoção segura ou erro explícito; nunca wraparound. O grau total pode
precisar de tipo mais largo que o expoente individual. Coeficientes devem
usar a aritmética exata do CAS ou sinalizar overflow.

Não criar, de início, representações matriciais F4/F5, tabelas de
monômios de dimensão fixa, buffers gigantes ou caches permanentes em ROM.
A multiplicação por um termo e a subtração são o núcleo do algoritmo.

## 3. Ordens monomiais

A lista vars=[x,y,z] estabelece x > y > z. Para os vetores a,b:

```text
compare(a,b,order):                   # positivo = a é maior
    if a == b: return 0
    if order == GRLEX or GREVLEX:
        if sum(a) != sum(b):
            return sign(sum(a)-sum(b))
    if order == LEX or GRLEX:
        for i in 0..n-1:
            if a[i] != b[i]: return sign(a[i]-b[i])
    else: # GREVLEX
        for i in n-1..0:
            if a[i] != b[i]: return sign(b[i]-a[i])
```

A subtração usada no pseudocódigo representa apenas comparação, não deve
causar overflow nem underflow em tipos unsigned. Ordem monomial admissível:
total, bem-ordenada, 1 mínimo e invariância por multiplicação.

Exemplo: a=(2,0,0), b=(1,2,0): LEX a>b, GRLEX/GREVLEX b>a.
a=(1,0,2), b=(0,2,1), mesmo grau total: LEX/GRLEX a>b, GREVLEX b>a.
a=(0,1,0), b=(0,0,1): nas três ordens a>b.

A ordem lexicográfica permite eliminar variáveis pelo teorema de eliminação.
GREVLEX frequentemente é mais eficiente, mas não fornece automaticamente
uma base de eliminação. Não selecionar GREVLEX silenciosamente se o chamador
pediu LEX.

## 4. Divisão multivariada: operação central

Diferentemente da divisão univariada, pode existir mais de um divisor com
monômio líder divisível. Escolher deterministamente o primeiro divisor
na ordem da lista; se G é uma base de Gröbner, o resto normal é independente
dessa escolha. Para uma lista genérica de polinômios, essa independência
não é garantida.

```text
normal_form(p, G):
    r = 0
    h = p
    while h != 0:
        check_limits()
        reduced = false
        for g in G:
            if g == 0: continue
            if divides(LM(g), LM(h)):
                e = quotient(LM(h), LM(g))
                c = LC(h) / LC(g)
                h = h - mul_term(g, c, e)
                reduced = true
                break
        if not reduced:
            t = LT(h)
            r = r + t
            h = h - t
    return r
```

É fundamental mover o termo líder não divisível para o resto e continuar:
retornar imediatamente nesse caso perde reduções possíveis dos termos
seguintes. Em cada iteração o monômio líder de h diminui estritamente.
Para uma entrada mônica, LC(g)=1, evitando divisão no loop.

Opcionalmente acumular quocientes q[i] para produzir o certificado
p = r + sum(q[i]*G[i]). O modo sem certificados deve ser o padrão embarcado.

Exemplo: p=x^2+x*y+y^2, G=[x*y-1], LEX x>y:
o primeiro termo x^2 não é divisível por xy, mas o termo seguinte é.
Resto = x^2+y^2+1. Quociente = 1.

## 5. S-polinômio

Para p,q não nulos, faça

```text
s_polynomial(p,q):
    m = lcm(LM(p), LM(q))
    a = quotient(m, LM(p))
    b = quotient(m, LM(q))
    return mul_term(p, inverse(LC(p)), a) -
           mul_term(q, inverse(LC(q)), b)
```

O termo de monômio m cancela exatamente. Com entradas mônicas, ambas as
inversões desaparecem. O teste de Buchberger afirma que G é base de
Gröbner se, e somente se, todos os S-polinômios de seus pares distintos
têm resto zero pela própria G (supondo que G gera o ideal em questão).

Exemplo, LEX x>y:

```text
p = x^2+y^2-5
q = x*y-2
S(p,q) = y*p-x*q = 2*x+y^3-5*y
```

## 6. Algoritmo de Buchberger mínimo

Este pseudocódigo é normativo para a implementação; não depende de
bibliotecas externas. O gerenciador de pares pode ser uma fila de índices
estáveis. Remover zeros, normalizar, e não alterar polinômios já presentes
enquanto ainda houver pares pendentes.

```text
buchberger(F, ring, limits):
    validate_inputs(F, ring)
    G = []
    P = empty queue
    stats = zero counters

    function append(g):
        g = monic(g)
        if g already exactly in G:
            return
        j = len(G)
        for i in 0..j-1:
            P.push((i,j))
        G.push(g)

    for f in F:
        check_limits()
        if f == 0: continue
        r = normal_form(f,G)
        if r == 0: continue
        if is_nonzero_constant(r): return success([1])
        append(r)

    while P not empty:
        check_limits()
        i,j = P.pop_front()
        f = G[i]
        g = G[j]
        stats.pairs_processed += 1

        # Critério do produto de Buchberger (opcional, seguro)
        if coprime(LM(f),LM(g)):
            stats.pairs_skipped += 1
            continue

        s = s_polynomial(f,g)
        r = normal_form(s,G)
        if r == 0: continue
        if is_nonzero_constant(r): return success([1])
        append(r)

    G = reduced_basis(G)
    return success(sorted(G, by LM descending))
```

Para minimizar a RAM sem guardar O(m²) pares, uma opção ainda mais simples
é percorrer j=1,2,... e i=0,...,j-1, deixando o limite j < len(G) dinâmico
à medida que novos elementos são acrescentados. Isso visita cada par
exatamente uma vez, em ordem determinística equivalente a FIFO por j.

```text
j = 1
while j < len(G):
    for i in 0..j-1:
        process_pair(G[i], G[j])  # pode acrescentar elementos ao final
    j += 1
```

Não armazenar ponteiro para elementos de um vetor que pode realocar.
Usar índices ou obter referências efêmeras. Não modificar G durante o
cálculo de normal_form.

### 6.1 Por que funciona?

Cada resto acrescentado é combinação polinomial dos geradores anteriores;
o ideal, portanto, não muda. Seu termo líder não é divisível por nenhum
termo líder já existente, de modo que o ideal de monômios líderes cresce
estritamente. A propriedade noetheriana do anel de polinômios garante
terminação matemática sem limites artificiais (mas os recursos reais são
finitos). Quando não restam pares, o critério de Buchberger é satisfeito.

O critério do produto dispensa pares cujos monômios líderes são coprimos.
Não incluir o critério de cadeia ou deletar pares antigos sem garantir as
dependências necessárias; um filtro incorreto pode produzir uma base errada.

## 7. Base mínima, mônica e reduzida

Construir a base final somente após o término do algoritmo (exceto caso [1]).

```text
reduced_basis(G):
    G = [monic(g) for g in G if g != 0]
    if any g is nonzero constant: return [1]
    G = sort(G, ascending LM, tie by deterministic input index)
    H = []
    for g in G:
        if no h in H has divides(LM(h),LM(g)):
            H.append(g)

    R = []
    for i in 0..len(H)-1:
        g = normal_form(H[i], H excluding index i)
        assert g != 0
        R.append(monic(g))

    return sort(R, descending LM)
```

A ordenação crescente garante que, se LM(a) divide LM(b), LM(a) aparece
primeiro (ou empata). Em caso de líderes iguais, conservar apenas um.
A fase acima mantém os geradores necessários para o mesmo ideal quando
G já é uma base de Gröbner. As reduções finais são feitas contra uma
coleção estável H; os monômios líderes restantes não mudam. Não aplicar
esse filtro de líderes a uma lista arbitrária antes do algoritmo, pois
polinômios com mesmo líder podem carregar relações importantes.

## 8. Eliminação, pertinência, aplicação em Solve

Para eliminar variáveis A de F, reordenar vars para [A..., restantes...],
calcular base LEX e selecionar os elementos de G que não contêm nenhuma
variável de A. Isso gera o ideal de eliminação.

```text
eliminate(F, eliminated, remaining):
    ring.vars = eliminated + remaining
    ring.order = LEX
    G = buchberger(F,ring)
    if G.status != OK: propagate_status()
    return [g in G such that g contains no eliminated variable]
```

Para testar se f pertence ao ideal: normal_form(f,G)==0, com G confirmada
como base. Para simplificar expressão polinomial sob igualdades,
usar seu resto normal. Para Solve, triangularização e fatoração de
univariados são passos úteis; a base LEX nem sempre possui formato
triangular simples, e sistemas podem ter dimensão positiva.
Não tratar isso como resolução completa de sistemas algébricos.

Exemplo:

```text
F = [x^2+y^2-5, x*y-2]
Glex = [x+y^3/2-5*y/2, y^4-5*y^2+4]
eliminate(F,[x]) = [y^4-5*y^2+4]
```

## 9. Limites de recursos e telemetria

A complexidade pode ser muito elevada; o grau e os coeficientes podem
crescer drasticamente. Uma execução interrompida não prova que a base é
válida, que não existem soluções, nem que o algoritmo está incorreto.

Diferenciar os status:

| Status | Significado |
|---|---|
| OK | cálculo completo, base final retornada |
| INVALID_INPUT | expressão/domínio/ordem/variáveis inválidos |
| UNSUPPORTED | operação ou domínio não implementado |
| RESOURCE_LIMIT | limite interno de tempo, RAM, pares, grau, termos, bits |
| OVERFLOW | representação exata não comporta valor |
| CANCELLED | cancelamento explícito |
| INTERNAL_ERROR | falha inesperada (bug) |

Não retornar [] ou [1] em caso de falta de memória! Se retornar progresso
parcial para inspeção, marcá-lo explicitamente como incompleto.
Overflow silencioso, crash ou resultado errado não são aceitáveis como
forma de tratamento de limite.

Limites opcionais (valores configuráveis, NÃO prometer capacidade de hardware):

```text
max_pairs_processed
max_reduction_steps
max_basis_elements
max_total_terms
max_degree
max_coefficient_bits
max_working_bytes
timeout_ms
```

Verificar antes de alocações potencialmente grandes e em loops longos.
Para embarcado sem relógio de parede confiável, contadores determinísticos
de operações são preferíveis. Contabilizar tempo, pico de RAM medida
(quando disponível), pares, reduções, maior grau, maior número de termos,
maior tamanho de coeficiente e hash da base canônica.

No teste externo, distinguir RESOURCE_LIMIT do alvo de encerramento pelo
harness (timeout, SIGKILL, OOM) e de crash (segfault, abort, erro de memória).
Sem supervisão externa, watchdog/reset pode não permitir distinguir causa;
reportar como ABORTED_UNCLASSIFIED, não como PASS.

## 10. Validação unitária (obrigatória)

Todos os testes a seguir devem rodar em hardware suportado; reduzir tamanho
de entrada de testes unitários, não relaxar correção matemática.

### 10.1 Operações básicas

| ID | Entrada | Resultado esperado |
|---|---|---|
| U01 | lcm((2,0,1),(1,3,0)) | (2,3,1) |
| U02 | divides((1,0,1),(2,3,1)) | true |
| U03 | divides((3,0,0),(2,3,1)) | false |
| U04 | quotient((2,3,1),(1,0,1)) | (1,3,0) |
| U05 | coprime((2,0),(0,3)) | true |
| U06 | coprime((2,1),(0,3)) | false |
| U07 | monic(2*x-3) em Q | x-3/2 |
| U08 | monic(2*x-3) em GF(5) | x+1 (coef. 1) |
| U09 | LM(x^2+y^3), LEX x>y | x^2 |
| U10 | LM(x^2+y^3), GRLEX/GREVLEX | y^3 |
| U11 | compare((1,0,2),(0,2,1)), LEX / GREVLEX | + / - |
| U12 | reduce(x^2+x*y+y^2,[x*y-1]), LEX | x^2+y^2+1 |
| U13 | S(x^2+y^2-5,x*y-2), LEX | 2*x+y^3-5*y |
| U14 | S(2*x-1,3*x+y), LEX, Q | -1/2-y/3 |
| U15 | S(x^2-1,y^2-1), LEX | x^2-y^2, resto 0 |
| U16 | reduce(0,G) / reduce(f,[]) | 0 / f |
| U17 | reduce(f,[1]) | 0 |
| U18 | normalizar [termo, -termo] | zero sem termos |
| U19 | multiplicar monômios no limite de expoente | promoção segura ou OVERFLOW |
| U20 | coeficiente 0 mod p (ex. 5 em GF(5)) | remover termo |

Adicionar verificações sistemáticas dos invariantes comparador
(antissimetria, transitividade, multiplicação por monômio), redução
(reconstrução com quociente e ausência de termos reduzíveis), e S-polinômio
(cancelamento do MMC líder) em exemplos gerados com semente fixa.

### 10.2 Bases exatas pequenas

Notação: Q por padrão; x>y>z na ordem indicada. A saída representa uma lista
de polinômios, não equações. Comparar bases reduzidas como conjuntos após
normalização de coeficientes e monômios, não por aparência de string.
Para GF(p), aceitar representantes equivalentes módulo p.

| ID | Variáveis / ordem | Entrada F | Base reduzida esperada |
|---|---|---|---|
| V00 | x,y / LEX | [] | [] |
| V01 | x,y / LEX | [0,0] | [] |
| V02 | x,y / LEX | [0,7,x] | [1] |
| V03 | x,y / LEX | [x+y-3,2*x-y] | [x-1,y-2] |
| V04 | x,y / LEX | [x^2+y^2-5,x*y-2] | [x+y^3/2-5*y/2,y^4-5*y^2+4] |
| V05 | x,y / LEX | [x*y-1,y] | [1] |
| V06 | x,y / LEX | [x^2,x*y] | [x^2,x*y] |
| V07 | x,y,z / LEX | [x^2-y,y^2-z,z-2] | [x^2-y,y^2-2,z-2] |
| V08 | x,y / LEX | [2*x+3*y-1,3*y-2] | [x+1/2,y-2/3] |
| V09 | x / LEX | [x^2-1,x^2-2*x+1] | [x-1] |
| V10 | x,y / LEX | [x*y-1,y^2-1] | [x-y,y^2-1] |
| V11 | y,x / LEX | [x^2+y^2-5,x*y-2] | [y+x^3/2-5*x/2,x^4-5*x^2+4] |
| V12 | x,y / GRLEX | [x^2+y^2-5,x*y-2] | [y^3-5*y+2*x,x^2+y^2-5,x*y-2] |
| V13 | x,y / GREVLEX | [x^2+y^2-5,x*y-2] | [y^3-5*y+2*x,x^2+y^2-5,x*y-2] |
| V14 | x / LEX | [x^2+1] | [x^2+1] (não prova raiz real) |
| V15 | x,y / LEX / GF(2) | [x^2+y^2-1,x*y] | [x^2+y^2+1,x*y,y^3+y] |
| V16 | x,y / LEX / GF(5) | [2*x+y-1,3*y-2] | [x-1,y+1] |
| V17 | x,y / LEX / GF(2) | [x^2+y^2-1,x-y] | [1] |
| V18 | x / LEX | [x^2-1,x-1,x-1,0] | [x-1] |

Para dispositivos que ainda não possuem GF(p), V15–V17 podem reportar
UNSUPPORTED e ficam fora do núcleo obrigatório em Q. Testar GF(4), GF(6),
p<=1 como INVALID_INPUT, não implementar corpo de extensão implicitamente.

### 10.3 Dois sistemas extraídos dos exemplos do Mathematica

Importantes para regressão. Ambos usam Q e LEX.

**V19 — sistema simétrico de três variáveis:**

```text
vars = [x,y,z]
F = [x+y+z-1, x^2+y^2+z^2-4, x^3+y^3+z^3-9]
G = [
  x+y+z-1,
  y^2+y*z-y+z^2-z-3/2,
  z^3-z^2-3*z/2-7/6
]
```

Há seis soluções complexas distintas (as permutações das três raízes
distintas do polinômio cúbico). Não é necessário expandir radicais para
testar a base; se houver suporte a Root, pode-se validar as soluções
por substituição algébrica ou redução exata.

**V20 — sistema de grau elevado com 16 soluções complexas distintas:**

```text
vars = [x,y]
F = [x^3+y^5+x*y-3, x^3+y^5+x^2*y^2-5]
G = [
  (7892*x
   +698*y^15+99*y^14+243*y^13-121*y^12-297*y^11
   -4219*y^10-132*y^9-324*y^8+7678*y^7+1089*y^6
   +5465*y^5-935*y^4-2295*y^3-30141*y^2-264*y-648)/7892,
  y^16-5*y^11+7*y^8+4*y^6-31*y^3-8
]
```

O segundo polinômio já fica fatorado em
(y^8-4*y^3-1)*(y^8-y^3+8). Verificar a fatoração por expansão e a
ausência de fatores repetidos via gcd(p,p'). A contagem de soluções
complexas é dada pelo grau de p, pois a primeira equação determina x
univocamente. V20 pode ser classificado como teste intermediário em
hardware limitado; a expectativa matemática não muda.

### 10.4 Eliminação e testes sem solução

```text
E01 eliminate([x^2+y^2-5,x*y-2],[x])   -> [y^4-5*y^2+4]
E02 eliminate([x-y,y-z,z-2],[x,y])     -> [z-2]
E03 eliminate([x*y-1],[x])             -> []
E04 eliminate([x*y-1,y],[x])           -> [1]
E05 reduce(x^2+y^2-5,G_V04)            -> 0
E06 reduce(x*y-2,G_V04)                -> 0
E07 reduce(1,G_V04)                    -> 1
E08 eliminate([x^2+y^2-1],[x])         -> []
E09 reduce((s^2+c^2)^2,[s^2+c^2-1])   -> 1
```

E03 ilustra limitação: eliminando x de xy=1, o ideal de eliminação é
zero, mas nem todo valor de y levanta uma solução (y=0 é impossível).
Em geral o ideal de eliminação descreve o fecho de Zariski da projeção,
não necessariamente a projeção como conjunto.

### 10.5 Testes de invariância e falhas controladas

- Inverter, embaralhar a lista de F e adicionar zeros/duplicatas:
  G reduzida deve permanecer idêntica.
- Multiplicar gerador por constante não nula em K: mesmo ideal.
- Substituir fi por fi+q*fj (i != j), conservando fj: mesmo ideal.
- Renomear variáveis de forma bijetiva, preservando a ordem: resultado
  correspondente após renomeação inversa.
- Reexecutar com G como entrada: mesma G.
- Calcular com critério do produto habilitado/desabilitado: mesma G.
- Verificar resto de qualquer combinação conhecida de F por G = 0.
- Rejeitar x^(-1), sin(x), coeficientes float (modo exato estrito),
  listas com variável não declarada, expoentes não inteiros, GF(6).
- Forçar max_pairs_processed=0 em V04: RESOURCE_LIMIT (salvo se
  implementação por método equivalente conseguir resolver sem pares).
- Forçar erro de alocação num crescimento controlado: RESOURCE_LIMIT
  ou erro explícito; nunca corrupção nem falso OK.
- Testar cancelamento/timeout durante normal_form, inicialização e
  reduced_basis, não apenas no laço externo.
- Relacionar unidade de expoentes e bits de coeficientes com o limite
  exato da implementação; testar valor máximo, máximo+1 e operações
  intermediárias que excedem o máximo.

## 11. Certificação independente da saída

Em modo debug/host, para cada execução OK:

1. Verificar que todos os polinômios são não nulos, mônicos e que nenhum
   monômio de gi é divisível por LM(gj), i != j.
2. Verificar NF(fi,G)=0 para todos fi de F.
3. Verificar NF(S(gi,gj),G)=0 para todos os pares i<j, sem usar critérios
   de descarte de pares durante a certificação.
4. Verificar G contido no ideal(F) usando certificados explícitos ou
   uma referência independente. Os passos 1–3 NÃO bastam para provar
   igualdade de ideais: G=[1] passa indevidamente por 1–3 para qualquer F.
5. Comparar a base reduzida com um CAS independente (ex. SymPy ou
   Singular) para as entradas viáveis. Normalizar ordem, domínio e
   variáveis antes de comparar.

Certificado de pertinência opcional: acompanhar cada g por vetor v de
polinômios tal que g=sum(v[i]*fi). Inicialmente vi é o vetor unitário.
A subtração, multiplicação por termo e normalização por constante devem
também atualizar v. Na redução de S-polinômio, efetuar as mesmas
subtrações em v, sem descartar a contribuição dos termos movidos para
o resto: rastrear a identidade p=r+sum(q[i]*gi). Verificar reconstrução
de cada g com aritmética exata. Desabilitar no firmware normal para
evitar aumento de RAM.

Testes negativos do validador:

- F=[x^2+y^2-5,x*y-2], candidato G=F: o resto de S não é zero.
- Mesmo F, candidato G=[1]: rejeitar por igualdade de ideal (V04 é
  satisfatível; por exemplo x=2,y=1).
- F=[x-1], G=[2*x-2]: representa o ideal correto, mas não é reduzida
  mônica; rejeitar sob contrato de saída reduzida.
- F=[x-1], G=[x-1,x^2-1]: Gröbner, mas não reduzida; rejeitar.
- F=[x-1,y-2], G=[x-1]: perde a segunda restrição; NF(y-2,G)!=0.

## 12. Stress tests escaláveis (opt-in)

O stress testa limites práticos; sucesso matemático é obrigatório apenas
quando o motor retorna OK. Os perfis de custo são estimativas, não
garantias, e dependem principalmente da ordem, algoritmo e coeficientes.
Nunca executar automaticamente o perfil extremo em um microcontrolador.

| Perfil | Política sugerida |
|---|---|
| smoke | CPU/RAM modestos; executar em cada build |
| medium | host ou hardware com recursos conhecidos; timeout explícito |
| heavy | host sob isolamento de memória e tempo |
| extreme | execução manual; pode exceder capacidade mesmo de desktops |

Exemplo de limites do harness (ajustar ao alvo): smoke 2 s por caso,
medium 30 s, heavy 120 s, extreme 600 s. RAM: usar orçamento apropriado
ao dispositivo; no host, impor limite de processo quando viável.
Nenhum desses números é promessa de desempenho.

### S1 — ideal triangular embaralhado, com resposta conhecida

Gerar base de dimensão zero em [x1,...,x(n-1),t] na ordem LEX.
Usar d>=2, e_i=1+((i-1) mod (d-1)), i=1..n-1:

```text
G = [x_i - (t^e_i+i) for i in 1..n-1] + [t^d-1]
F = copy(G)
repeat m times:
    choose distinct i,j
    choose sparse polynomial q
    F[i] = F[i] + q*F[j]
shuffle(F)
```

A operação é reversível subtraindo q*F[j], preservando o ideal em cada
passo. G inicial é a base reduzida LEX conhecida, pois tem líderes
x_i e t^d, todos coprimos, e nenhum termo reduzível por outro líder.
O caso também verifica enorme crescimento intermediário em entradas
equivalentes simples. Não precisa de oráculo terceiro para a base esperada.

| nível | n | d | m | q |
|---|---:|---:|---:|---|
| smoke | 3 | 3 | 3 | monômio |
| medium | 5 | 5 | 9 | até 2 termos |
| heavy | 8 | 8 | 20 | até 3 termos |
| extreme | 12 | 12 | 40 | até 4 termos |

Usar semente fixa 1337. O código gerador na seção 13 determina q,
ordem de operações e embaralhamento. A própria geração pode ficar cara;
executá-la no host e exportar fixtures para o alvo.

### S2 — crescimento de coeficientes racionais

Mesma construção S1, mas substituir as relações por
x_i - ((2^B+i)/(2^B+2*i+1))*t^e_i - i. Em Q, a base conhecida continua
reduzida. O objetivo é exercitar frações, normalização e coeficientes
arbitrariamente grandes, não aumentar apenas grau.

| nível | n | d | m | B (bits aproximados) |
|---|---:|---:|---:|---:|
| smoke | 3 | 3 | 3 | 8 |
| medium | 4 | 5 | 8 | 64 |
| heavy | 6 | 7 | 14 | 256 |
| extreme | 8 | 9 | 25 | 1024 |

Se Q usa inteiros limitados, os perfis maiores podem retornar OVERFLOW
ou RESOURCE_LIMIT. Nunca permitir resultado aproximado no lugar do exato.

### S3 — caso univariado de alto grau

```text
F = [(x-1)^k*(x+2)^k, (x-1)^k*(x+3)^k]
G = [(x-1)^k]
```

O GCD mônico é a base. Expandir no host. Executar k=4,16,64,128
(smoke, medium, heavy, extreme). Exercita crescimento de coeficientes
e divisão de polinômios de alto grau. Pode redirecionar para GCD
univariado se a infraestrutura existente for menor em ROM.

### S4 — benchmark Cyclic n-roots

Em n variáveis x[0],...,x[n-1]:

```text
F[k-1] = sum_{i=0}^{n-1} product_{j=0}^{k-1} x[(i+j) mod n]
         para k=1,...,n-1
F[n-1] = product_{i=0}^{n-1} x[i] - 1
```

Usar Q/GREVLEX inicialmente. n=3 (smoke), n=4,5 (medium),
n=6 (heavy), n=7,8 (extreme). Repetir alguns n menores em LEX.
Não presumir dimensão zero para todo n. A base esperada pode ser
obtida por referência externa em host, e precisa do critério S e da
verificação de igualdade de ideais. Para níveis caros sem oráculo
completo, resultado OK com certificação parcial deve ser marcado
como NÃO VERIFICADO, não como validação plena.

### S5 — benchmark Katsura

Variáveis x0,...,xn. Definir u_i=x[abs(i)] para -n<=i<=n e u_i=0 fora.

```text
F = [u_0 + 2*sum(u_j,j=1..n) - 1]
for m in 0..n-1:
    F.append(sum(u_i*u_(m-i), i=-n..n) - u_m)
```

Usar Q/GREVLEX; n=2 (smoke), 3,4 (medium), 5,6 (heavy),
7,8 (extreme). O ponto (1,0,...,0) satisfaz F para todo n;
portanto G=[1] prova um erro de implementação. Esse ponto é somente
um teste necessário, não suficiente para igualdade de ideais.

### S6 — pigeonhole (insatisfatibilidade escondida)

Variáveis booleanas x[i,j] (pombos i, caixas j) em Q:

```text
F = []
for every variable x[i,j]: F.append(x[i,j]^2-x[i,j])
for pigeon i:
    F.append(sum_j x[i,j]-1)
for box j and every pair i<k:
    F.append(x[i,j]*x[k,j])
```

Para m pombos e n caixas, m>n, a expectativa é [1]. A versão m=n é
satisfatível (existe uma bijeção); não pode retornar [1]. Usar GREVLEX.
Executar (m,n)=(2,1) smoke; (3,2) medium; (4,3) heavy; (5,4) extreme.
A dificuldade aumenta com o tamanho. Não presumir tempo curto para
demonstrar a inconsistência. Para m=n, a versão controle deve ser
incluída pelo menos nos níveis baixos; exigir comparação/certificado
para validar base completa.

### S7 — stress de ordem, escala e metamorfismo

- Para casos médios S1, S4 e S5 calculáveis em host, executar LEX,
  GRLEX, GREVLEX; comparar com referência na mesma ordem, não bases
  entre ordens diferentes.
- Para S1, variar sementes 0,1,1337,2026, e comparar base exata conhecida.
- Gerar entradas esparsas aleatórias de 2–5 variáveis, 2–5 polinômios,
  grau por termo <=4, coeficientes pequenos não nulos. Testar 20 sementes
  fixas em GREVLEX, com orçamento por caso. Adicionar versões embaralhadas.
- Testar limites de expoentes e coeficientes a partir das capacidades
  declaradas pelo alvo; opcionalmente testar entradas inválidas enormes
  sem expandir ou alocar buffers proporcionais ao seu valor.
- Forçar perfis baixos de memória/pares/tempo para casos difíceis.
  O procedimento deve encerrar de modo controlado, preservando a
  integridade do motor para a execução imediatamente seguinte de V04.

## 13. Gerador Python de fixtures e oráculo de host

O trecho abaixo usa SymPy **apenas no host de testes**; não é dependência
nem parte da implementação embarcada. Pode ser extraído para
`groebner_fixtures.py`. Ele usa listas de expressões e retorna
(F, vars, ordem, expected) onde expected=None significa que o oráculo
deverá ser consultado (sempre com limites externos). A string de
expressão SymPy tem operador **; converter apenas no adaptador do CAS,
não interpretar ^ como XOR.

```python
import random
import math
import sympy as s

def triangular(n, d, m, q_terms=1, bits=0, seed=1337):
    assert n >= 2 and d >= 2
    vs = s.symbols(f"x0:{n}")
    t = vs[-1]
    G = []
    for i, x in enumerate(vs[:-1], start=1):
        e = 1 + (i - 1) % (d - 1)
        c = s.Rational(2**bits+i, 2**bits+2*i+1) if bits else s.S.One
        G.append(x - c*t**e - i)
    G.append(t**d - 1)
    F = list(G)
    rng = random.Random(seed)
    for _ in range(m):
        i, j = rng.sample(range(n), 2)
        q = 0
        for _ in range(q_terms):
            q += rng.choice([-2,-1,1,2])*vs[rng.randrange(n)]**rng.randint(1,2)
        F[i] = s.expand(F[i] + q*F[j])
    rng.shuffle(F)
    return F, vs, "lex", G

def univariate(k):
    x = s.Symbol("x")
    F = [s.expand((x-1)**k*(x+2)**k),
         s.expand((x-1)**k*(x+3)**k)]
    return F, (x,), "lex", [s.expand((x-1)**k)]

def cyclic(n):
    assert n >= 2
    vs = s.symbols(f"x0:{n}")
    F = [sum(s.prod(vs[(i+j)%n] for j in range(k))
             for i in range(n)) for k in range(1,n)]
    return F + [s.prod(vs)-1], vs, "grevlex", None

def katsura(n):
    assert n >= 1
    vs = s.symbols(f"x0:{n+1}")
    def u(i):
        return vs[abs(i)] if abs(i) <= n else s.S.Zero
    F = [u(0)+2*sum(u(j) for j in range(1,n+1))-1]
    F.extend(s.expand(sum(u(i)*u(m-i) for i in range(-n,n+1))-u(m))
             for m in range(n))
    return F, vs, "grevlex", None

def pigeonhole(m,n):
    assert m >= 1 and n >= 1
    vs = s.symbols(f"x0:{m*n}")
    def x(i,j):
        return vs[i*n+j]
    F = [a*a-a for a in vs]
    F += [sum(x(i,j) for j in range(n))-1 for i in range(m)]
    F += [x(i,j)*x(k,j) for j in range(n)
          for i in range(m) for k in range(i+1,m)]
    return F, vs, "grevlex", [s.S.One] if m > n else None

def random_sparse(seed, n=3, m=3, terms=4, degree=3):
    assert n >= 1 and m >= 1 and degree >= 0 and terms >= 1
    vs = s.symbols(f"x0:{n}")
    rng = random.Random(seed)
    F = []
    for _ in range(m):
        f = 0
        for _ in range(terms):
            e = [0]*n
            for _ in range(rng.randint(0,degree)):
                e[rng.randrange(n)] += 1
            f += rng.choice([-3,-2,-1,1,2,3])*s.prod(
                x**k for x,k in zip(vs,e))
        F.append(s.expand(f))
    return F, vs, "grevlex", None

def domain_kw(p=None):
    if p is not None:
        assert s.isprime(p)
        return {"modulus": p}
    return {"domain": s.QQ}

def oracle(F, vs, order, p=None):
    # Só executar com orçamento externo no host.
    return list(s.groebner(F, *vs, order=order,
                          **domain_kw(p)))

def canonical(G, vs, p=None):
    # Não calcula outra base e NÃO normaliza polinômios suspeitos;
    # comparar os coeficientes reais da saída do CAS.
    # Em GF(p), apenas escolher representante canônico.
    def coeff(c):
        if p is not None:
            return str(int(c) % p)
        return str(s.Rational(c))
    rows = []
    for g in G:
        poly = s.Poly(g, *vs, **domain_kw(p))
        rows.append(tuple((tuple(m),coeff(c))
                          for m,c in poly.terms() if c != 0))
    return sorted(rows)

def check(F, vs, order, expected=None, p=None, actual=None):
    gold = oracle(F, vs, order, p)
    if expected is not None:
        assert canonical(gold,vs,p) == canonical(expected,vs,p)
    if actual is not None:
        assert canonical(actual,vs,p) == canonical(gold,vs,p)
    return gold

def smoke_fixtures():
    return [
        ("S1-smoke", triangular(3,3,3)),
        ("S2-smoke", triangular(3,3,3,bits=8)),
        ("S3-smoke", univariate(4)),
        ("S4-smoke", cyclic(3)),
        ("S5-smoke", katsura(2)),
        ("S6-smoke", pigeonhole(2,1)),
        ("S6-control", pigeonhole(2,2)),
        ("S7-smoke", random_sparse(1337, n=2, m=2)),
    ]

if __name__ == "__main__":
    for name, case in smoke_fixtures():
        F, vs, order, expected = case
        G = check(F, vs, order, expected)
        print(name, "OK", len(G), "polynomials")
```

Para as fixtures V00–V20, usar exatamente as entradas e bases da seção 10.
Para um caso pesado com resposta conhecida (S1–S3 ou S6 insatisfatível),
evitar recomputar uma base independente se a base esperada já foi
estabelecida matematicamente; comparar diretamente com ela. Para S4/S5/S7
gerar e calcular o oráculo em processo separado, salvar a base de referência
como fixture e registrar versão da biblioteca, domínio, ordem, semente
e hash da entrada. As sementes reproduzem a implementação Python do
gerador; preferir exportar entradas explícitas para reprodutibilidade
entre linguagens e versões.

### 13.1 Integração com o runner do CAS

Formato de fixture sugerido (JSON, strings exatas para evitar conversão
numérica inadvertida):

```json
{
  "id": "V04",
  "domain": "QQ",
  "vars": ["x", "y"],
  "order": "lex",
  "input": ["x^2+y^2-5", "x*y-2"],
  "expected": ["x+y^3/2-5*y/2", "y^4-5*y^2+4"],
  "profile": "smoke",
  "limits": {"timeout_ms": 2000},
  "allow_resource_limit": false
}
```

No arquivo exportado, prefira uma codificação esparsa inequívoca por
monômios (vetor de expoentes e coeficiente racional como numerador e
denominador em strings) se o REPL não utiliza a mesma sintaxe do gerador.
A versão com strings é um exemplo de contrato, não exige um parser
SymPy no alvo.

Pseudocódigo do runner:

```text
for fixture in selected_profile:
    execute_in_isolated_process_or_target_watchdog(fixture)
    if status == OK:
        verify_invariants_and_ideal_equivalence()
        compare_canonical_basis_if_gold_exists()
        if mismatch: FAIL_CORRECTNESS
        elif full_verification_unavailable: UNVERIFIED
        else: PASS
    elif status in [RESOURCE_LIMIT, OVERFLOW, CANCELLED]:
        if fixture.allow_resource_limit: LIMITED
        else: FAIL_CAPABILITY
    elif status == UNSUPPORTED and feature_is_optional: SKIP
    elif externally_killed_by_budget: LIMITED_EXTERNAL
    else: FAIL_RUNTIME
    if constrained target aborted:
        reinitialize_if_needed()
        run V04 again  # confirmar recuperação
```

Timeout/OOM do harness deve ser aceito como resultado inconclusivo apenas
em perfis opt-in ou no teste explicitamente destinado ao limite. Em
smoke obrigatório, é falha de capacidade. Para OS que permite limitar
recursos, usar processo isolado com timeout real e limite de memória;
no microcontrolador usar orçamento de operações, alocador e watchdog.
Um segfault, abort inesperado, vazamento, cálculo inexato ou uso de
memória além do orçamento não é uma limitação normal a esconder.

Exemplo de registro:

```json
{
  "id": "S4-cyclic-7",
  "profile": "extreme",
  "status": "LIMITED_EXTERNAL",
  "reason": "timeout",
  "elapsed_ms": 120000,
  "pair_count": null,
  "peak_bytes": null,
  "basis_hash": null,
  "verified": false
}
```

O exemplo é ilustrativo, não um resultado medido. Só registrar métricas
efetivamente disponíveis; usar null quando o contador não foi coletado.

## 14. Estratégia de implementação para economizar ROM

| Fase | Implementação | Motivo |
|---|---|---|
| 1 | Q exato e polinômios esparsos; LEX; normal_form e S | núcleo compartilhado |
| 2 | Buchberger simples + critério do produto | algoritmo compacto |
| 3 | Inter-redução e testes de referência | saída canônica e verificável |
| 4 | GCD univariado e Gauss linear existentes como fast paths | aproveitar código já disponível; não duplicar se não trouxer economia |
| 5 | GREVLEX/GRLEX e eliminação LEX | duas comparações adicionais simples |
| 6 | GF(p) opcional | somente se infraestrutura modular existente justificar |
| 7 | Otimizações adicionais após medir ROM e desempenho | não antecipar complexidade |

Sugestões:

- Usar um único caminho de operações polinomiais e coeficientes exatos;
  evitar replicar templates para combinações de domínio/ordem se o mapa
  de símbolos mostrar duplicação. Uma tag de ordem + switch pode ser
  menor em ROM que múltiplas instanciações (medir, não assumir).
- Preferir loops explícitos pequenos e reutilização de buffers temporários.
  Armazenar termos ordenados e aproveitar cancelamento por merge.
- Permitir compilação condicional de certificados, diagnósticos e
  GF(p). Manter limites de segurança essenciais mesmo no firmware mínimo.
- Não embarcar o gerador Python, benchmarks, parser de fixtures,
  SymPy ou banco de respostas; tudo isso é infraestrutura do host.
- Medir o impacto em .text + .rodata (além de tamanho do binário final e
  dados inicializados, se relevantes), com mesmo alvo, flags e conjunto
  de features. Comparar também pico de RAM e tempo dos perfis smoke.
- Somente considerar filas por grau, critérios adicionais, aritmética
  modular avançada ou F4/F5 após evidência de necessidade; F4/F5 são
  alternativas de desempenho, não requisito de correção. FGLM converte
  entre ordens em ideais de dimensão zero; não é solução genérica para
  todos os ideais.

### Definition of Done

- [x] Operações multivariadas normalizadas com coeficientes exatos e
      validação de entrada. *(host, 2026-12-27: `tests/algebra_groebner_test.cpp`)*
- [x] LEX e Buchberger corretos; GRLEX/GREVLEX se expostos, testados.
      *(V12/V13, idem)*
- [x] Base reduzida determinística; saída vazia e unitária tratadas.
      *(V00/V02, idem)*
- [x] V00–V19 OK em Q (GF opcional); V20 validado no host, e no alvo se
      recursos permitirem. *(host — alvo segue pendente)*
- [x] Validadores rejeitam todos os candidatos incorretos da seção 11.
      *(`groebner_verify`/`is_groebner` negativos, idem)*
- [x] E01–E09 OK e API documenta limitação do ideal de eliminação.
      *(E01–E09, idem)*
- [ ] Stress smoke e casos metamórficos verificados; perfis altos
      opcionais e status LIMITADOS distinguidos de erros matemáticos.
- [ ] Limites e falhas de alocação/cancelamento são testados.
- [ ] Binário medido no hardware/configuração pretendidos; nenhuma
      promessa de caber em 1 MB sem medir projeto e toolchain reais.

## 15. Referências técnicas

- Jan Verschelde, *Analytic Symbolic Computation — Gröbner bases*,
  University of Illinois Chicago, Lecture 6: definição, S-polinômios,
  Buchberger e base reduzida:
  https://homepages.math.uic.edu/~jan/mcs563s14/lec06.pdf
- Agnes Szanto, *MA 722 Lecture Notes 1*, NC State University:
  https://aszanto.math.ncsu.edu/MA722/ln-01.pdf
- *Gröbner Bases*, texto expositivo da University of Colorado, seção 2.3,
  teorema de eliminação:
  https://math.colorado.edu/~rohi1040/expository/groebner_bases.pdf
- Cox, Little e O'Shea, *Ideals, Varieties, and Algorithms*, Springer,
  texto de referência para álgebra computacional e eliminação.

**Limite desta entrega:** especificação e casos de teste independentes
de linguagem, não um patch do repositório. As bases de referência foram
calculadas no host com SymPy; o firmware e o consumo de ROM/RAM do CAS
existente não foram executados nem medidos. Perfis altos são propostas de
stress, não resultados de benchmark.
