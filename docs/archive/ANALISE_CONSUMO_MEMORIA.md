# Análise de Consumo de Memória e Pico de RAM no CAS

Este documento consolida os resultados da investigação sobre o uso da memória *heap* no motor de Computação Algébrica (CAS), rodando através do alocador estático customizado (`pool_alloc`).

## 1. O Custo Base da Memória

Medições nativas em C++ (64-bits) mostram o seguinte *footprint* para as estruturas primárias:
- `sizeof(Expr)`: **128 bytes**
- Cabeçalho do Alocador (`Block`): **16 bytes**
- **Custo total por nó alocado:** **~144 bytes**

O `Expr` custa 128 bytes porque é uma estrutura agregada (Monolítica) que hospeda estado para qualquer tipo de nó. Ele guarda um `NumValue` (48 bytes, para ser um número exato), uma `std::string` (32 bytes, para nomes de funções/variáveis), um `std::vector` (24 bytes, para argumentos N-ários), além dos ponteiros de sub-árvores (`lhs`, `rhs`).

### O Efeito de "Intermediate Expression Swell"
A alocação cresce porque algoritmos algébricos sofrem de *Inchaço de Expressões Intermediárias*. O resultado final de uma operação costuma ser pequeno, mas para provar esse resultado, o sistema precisa criar polinômios colossais, efetuar divisões e derivar longas cadeias pela regra da cadeia.

---

## 2. Os Maiores "Vilões" de Consumo (Diagnóstico)

Com base nos logs de execução do `algebra_cli` limitando o rastreamento do pico da *heap* (`peak`), mapeamos os maiores ofensores:

1. **Eliminação de Variáveis em Sistemas de Equações (Resultantes)**
   - **Maior Pico:** **129 KB** (Teste `G37: y³-xy²=0, y³-2xy²=0, elim y`)
   - **Motivo:** O cálculo por matrizes de Sylvester ou pseudo-divisão euclidiana multivariada gera polinômios gigantes multiplicando as equações umas pelas outras dezenas de vezes antes de tirar o determinante.

2. **Integração Simbólica**
   - **Maior Pico:** **88 KB** (Teste `INT-069: x/(sqrt(1+x^2)*(1+sqrt(1+x^2)))`)
   - **Motivo:** O integrador testa caminhos mortos, cria árvores para derivadas simbólicas a fim de verificar anuladores e, ocasionalmente, aplica fatorações e expansões de frações parciais no caminho.

3. **Expansão Multivariável (Binomial / Multinomial)**
   - **Maior Pico:** **~26 KB** (Teste `E6-11: expand (x+1)^20`)
   - **Motivo:** A expansão cega gera dezenas ou centenas de folhas filhas da AST em combinações dispersas, demandando novos nós `Mul`, `Pow`, `Add` e `NumValue` separadamente para os coeficientes gerados.

4. **Fatoração Exata e Cálculo de MDC (Polynomial GCD)**
   - **Motivo:** Quando não é trivial, o GCD faz manipulações de equações diofantinas na memória, construindo e destruindo árvores intermediárias constantemente.

5. **Casamento de Padrões Associativo-Comutativo (AC Matching)**
   - **Motivo:** O motor tenta agrupar galhos de diferentes formas (fatorando a busca), gerando árvores clonadas descartáveis (via `clone()`) a cada iteração que o algoritmo de reescrita testa.

---

## 3. Plano de Ação: Estratégias para Redução do Consumo de Memória

Para comportar o engine em *dispositivos embarcados críticos* (como microcontroladores ou sandboxes WebAssembly restritas), o limite base (e.g. 384 KB) pode não ser suficiente para expressões aninhadas sem aplicar as otimizações a seguir:

### Estratégia 1: Comprimir a classe base (`sizeof(Expr)`) [IMPLEMENTADA]
- Implementada via padrão de extensão dinamicamente desacoplada (PIMPL/Extra payload).
- Nós estruturais (`Add`, `Mul`, `Pow`, `Sub`, `Neg`, `Div`) reduzidos de **128 bytes para 32 bytes**.
- Média de RAM na integração reduzida de **38.8 KB para 34.1 KB** (-12%).

### Estratégia 2: Hash Consing (Grafos Acíclicos Direcionados - DAGs)
Atualmente, a árvore clona (via `Expr::clone()`) pedaços inteiros nas substituições.
- O CAS pode memorizar os nós usando **Hash Consing**. Se uma expressão tem sub-ramos `(x^2 + 1)`, ela existiria apenas uma vez na memória, e os pais (independente de quem sejam) apenas guardariam ponteiros compartilhados (Ref-Counting ou índice inteiro). Isso praticamente mitiga a dor do *Intermediate Expression Swell*.

### Estratégia 3: Representação Densa para Cálculos Intermediários (`DensePoly`) [IMPLEMENTADA]
- Implementada a classe `DensePoly` (`include/algebra/polynomial/dense_poly.hpp`) com armazenamento de coeficientes contíguos (`std::vector<Rational>`).
- No cálculo do determinante da matriz de Sylvester em `src/eliminate/eliminate_resultant.cpp`, as entradas são convertidas para vetores densos e o determinante opera diretamente com aritmética de coeficientes com cancelamento imediato de termos.
- **Resultados empíricos medidos:**
  - `G37 (y³-xy²=0, y³-2xy²=0)`: **129 KB → 19 KB** (**-85.3% de RAM!**)
  - `G38 (y³=y+1, y³-y²=0)`: **121 KB → 16 KB** (**-86.8% de RAM!**)
  - `F32 (x=t², y=t⁴+t²)`: **83 KB → 21 KB** (**-74.7% de RAM!**)
  - `G36 (x=y³, y²=y+x)`: **42 KB → 15 KB** (**-64.3% de RAM!**)
  - `B12 (x=t², y=t³)`: **39 KB → 13 KB** (**-66.7% de RAM!**)

### Estratégia 4: Lazy Evaluation e Limites Otimistas (Budgets)
- Se a árvore solicitar o `expand` de `(x+1)^1000`, não precisamos tentar. O recurso do `ResourceBudget` / `Overflow` atual deve ser mantido rigorosamente para falhar rápido e devolver "Expressão grande demais" sem corromper ou fragmentar a memória útil.
- Substituir recursão pesada por loops explícitos reaproveitando vetores no `pool_alloc`.

### Estratégia 5: Gerenciamento Local Eficiente (Arenas Cíclicas)
Em procedimentos como Integração e *AC Matching*, 95% do pico de memória é lixo instantâneo: equações criadas, testadas falhas, e jogadas fora na sequência.
- Criar **Arenas Baseadas em Marcos (Mark-Release)**: Dentro da busca local da integração, em vez de onerar o allocator varrendo a *free-list* (`Block*`), basta registrar a borda da memória (`mark`), rodar os testes simbólicos descartáveis, e dar *reset* da borda inteira em O(1) de volta para o *mark* original ao final do escopo.
