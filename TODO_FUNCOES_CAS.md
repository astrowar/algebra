# TODO: Funções Algébricas do CAS

Baseado no mapeamento do documento `@Funcoes_Algebricas_CAS.md`. Este arquivo rastreia as interfaces matemáticas públicas que ainda estão pendentes de implementação no motor do projeto. O núcleo algébrico fundamental (Simplify, Factor, Expand, Cancel, TrigReduce, etc.) já está finalizado, restando componentes avançados.

> A seção antiga de **Inspeção de Árvore e Extração** (`Exponent`, `Numerator`,
> `Denominator`, `Part`, `Short`) foi concluída e removida em 2026-10-21.
> Implementada em `include/algebra/manipulation/parts.hpp`,
> `include/algebra/manipulation/coefficient.hpp` (`exponent`) e
> `Expr::short_print` (`include/algebra/expr/expr.hpp`); documentação em
> `API.md` § "AST Inspection and Extraction".
>
> Lacunas de capacidade das funções que **já existem** (factor, solve,
> solve_system, derivative, simplify, check_equality) foram movidas para
> `TODO_CAPACIDAD.md`.
>
> Funções NÃO interpretadas (axiomas funcionais do usuário, recorrências como
> `f(x)=x·f(x−1)`, deduções com domínio quantificado): rastreadas em
> `TODO_FUNCOES_NAO_INTERPRETADAS.md` (+ design em
> `DESIGN_FUNCOES_NAO_INTERPRETADAS.md`).

> Passagem estrutural nova, 2026-10-23: **`simplify_low`** (`include/algebra/simplify_low.hpp`)
> — a metade não semântica do `simplify`, exposta para ser usada dentro de outras
> transformações (`expand` chama-a antes do `simplify` final). Não é uma função do CAS da
> lista abaixo: não cancela, não reescreve funções, não dobra constantes. Ver `API.md`.

## 1. Conversões Formais e Trigonométricas
Estes exigem regras novas de reescrita que escapam das rotinas estritamente reais ou polinomiais:
- [x] **`ExpandAll(expr)`**: Versão profunda do `expand()`, levada a ponto fixo. Feita 2026-10-23
  em `include/algebra/formal/formal.hpp`: `expand()` num loop delimitado até a forma canônica
  parar de mudar + `simplify_low` final. Pinned em `tests/expression_formal_tests.cpp`.
- [ ] **`TrigFactor(expr)`**: Fatoração orientada a identidades trigonométricas, diferente do
  fatorador polinomial padrão. (Ainda aberta: precisaria de um caminho de fatoração sobre a
  forma exponencial/`TrigToExp` que já existe; ver tarefa mapeada abaixo.)
- [x] **`TrigToExp(expr)`**: Reescrita de seno/cosseno (e hiperbólico) na forma exponencial
  imaginária de Euler. Feita 2026-10-23: `sin(u)→(e^{iu}−e^{−iu})/(2i)`, `cos(u)→(e^{iu}+e^{−iu})/2`,
  `sinh/cosh` em `e^u`. O unitário imaginário é o símbolo `i` (domínio Complex ainda *reserved*
  em `equality_types.hpp`), coerente com a natureza *formal* da conversão.
- [x] **`ExpToTrig(expr)`**: Oposto ao TrigToExp. Feita 2026-10-23: reconhece as formas de Euler
  e dobra de volta em `sin(u)`/`cos(u)`; nó que não é uma forma de Euler exata fica intacto.
- [x] **`PowerExpand(expr)`**: Canal de simplificação relaxada: `log(a^b)→b·log(a)`,
  `(ab)^c→a^c·b^c`, `(a^b)^c→a^(bc)`. Feita 2026-10-23. Função autônoma (não envenena a camada
  de igualdade rigorosa), exatamente como pedido.

**Tarefa mapeada — `TrigFactor` (o que falta do §1):**
- [ ] Fatorar um produto/soma de funções trig via a forma exponencial: converter com `TrigToExp`,
  factorizar o numerador/denominador (o `factor()` polinomial já cobre a parte em `e^{iu}`),
  e converter de volta com `ExpToTrig`. Pré-requisitos (`TrigToExp`/`ExpToTrig`/`factor`) já existem;
  falta costurar o pipeline e decidir a normalização do unitário `i`.

## 2. Extensões Funcionais e Domínios

> **Mecanismo pronto para funções especiais (2026-12):** as regras de fold por família
> vivem em `src/rules/` (trig/hyper/explog) atrás de `funclib::family_of`; a receita de
> extensão está em `include/algebra/rules/rules.hpp`. Adicionar uma família (ex.: Γ/fatorial
> com nós como f(1) e recorrência f(x)=x·f(x−1)) é um valor de enum + um arquivo em
> `src/rules/` + uma linha no dispatch de `fold_elementary` — os consumidores alcançam as
> regras novas pelo mesmo despacho. A ligadura dos hooks (`Gamma`/`digamma` na derivada,
> ver `TODO_CAPACIDAD.md` §4) continua sendo o trabalho de capacidade em si.
Requerem suporte algorítmico profundo e expansão do motor semântico (EqualityContext / Domain Analysis):
- [ ] **`FunctionExpand(expr)`**: Expansão de funções matemáticas especiais usando identidades.
- [ ] **`ComplexExpand(expr)`**: Operar assumindo bases complexas. Atualmente, o sistema rejeita semântica não real estrita.
- [ ] **`Element(x, domain)`**: Sintaxe declarativa de suporte a regras de teoria dos conjuntos, servindo como uma abstração para além da string `"x > 0"`.

## 3. Operadores com plano escrito — status do código
- [ ] **`integrate(expr, x)`**: integração indefinida univariada. O plano completo está em `docs/archive/Plano_Integracao_Simbolica.md` (contrato matemático, `IntegrationResult` com eixos Completion/StopReason/Validation/Coverage, pipeline de despacho e tabela de regras iniciais). **Atualização 2026-06-11:** as etapas 1–8 estão implementadas — preflight + MVP polinomial + tabela afim (driver em `src/integration/integrate.cpp`), substituição por derivada interna (`integration_subst*.cpp`, IN-16…IN-18), por partes/trig (`integration_parts.cpp`, `integration_trig*.cpp`, IN-19…IN-21), backend racional (Gate 3, IN-22…IN-24; tabela padrão 113/116), parâmetros (Gates 6–7, IN-25/27/28) e verificação independente (re-derivada via motor de igualdade; suites adversariais 64/64 + 100-casos; ASan/UBSan verdes). Segfault em kernels não registrados (`sec`/`csc`/`cot`) corrigido com guards de `nullptr` (IN-46). **Etapa 9 parcial (2026-06-11):** `sec`/`csc`/`cot` registrados na derivada e na avaliação (com guardas de domínio) → integrais `sec²`, `sec·tan`, `csc²`, `csc·cot` (incl. `kx`) e primitivas `asin`/`acos` por partes (IN-47…IN-48b, validadas por não-refutação da derivada). **Substituição de Euler fechada (2026-06-11):** `try_euler_sub()` — integrais racionais em `x`/`√x` viram racionais em `u` (`x=u²`, `dx=2u·du`), `integrate_rational` termina, `u=√x` volta; IN-49…IN-49d. **Bug de fabricação corrigido (IN-50, 2026-06-11):** `try_radical` casava `{const,x²}` em qualquer ordem e enviava `x²−c²` para o ramo asin (fabricava `asin(x/2)` em `1/(x²−4)`, domínios disjuntos); `classify_quad()` agora distingue `c²−x²`/`x²−c²`/`x²+c²` pela ordem dos operandos (`x²−c²→acosh`), e os IN-50…50g usam oráculo numérico (o motor de igualdade dá NotEqual falso/Unknown nessas identidades). **Regra de potência generalizada (2026-12):** `try_power_rule()` (`integration_subst_kernels.cpp`) reconhece `f = A·g^p` com `A = c·g'` (c racional, p **qualquer** expoente racional) — lendo p da estrutura de potências do integrando (decompõe o produto e soma os expoentes de g, incluindo a forma `Div(int,int)` que o parser usa para `g^(3/2)`), em vez de enumerar expoentes. Primitiva `c·g^(p+1)/(p+1)`. Também reconhece `sqrt(g)` (raiz de g **próprio**, domínio natural g≥0, sem valor absoluto); `sqrt(g^n)` para n≠1 fica deliberadamente com as regras de radical (`sqrt(g²)=|g|` — a regra de potência não pode fabricar isso, IX-031). Subsume o kernel de expoente inteiro. Testes IN-51…IN-52c. **Avaliação de potências racionais (2026-12):** `evaluate()`/`N()` passam a tratar `Pow(base positiva, racional)` (`expr_eval_2.cpp pow_rational`/`iroot`): base Int/Racional que é potência q-ésima perfeita permanece exata (`4^(1/2)=2`, `(9/4)^(1/2)=3/2`, `8^(1/3)=2`); outra base exata vira Real sob `N()` e poison sob `evaluate()` (convenção sqrt); base Real é potência de ponto-flutuante; base negativa/complexa é recusada. Isso torna as saídas da regra de potência (`g^(-1/2)` etc.) avaliáveis e verificáveis. **Partes com cofator transcendental (2026-12):** `try_trans_parts()` (`integration_parts.cpp`) fecha `∫T·A dx` para `T ∈ {asin,acos,atan}` e cofator algébrico `A`, via `T·V − ∫V·T′` (`V = ∫A` por recursão validada no pipeline público; o resíduo `∫V·T′` também é recursivo). `normalize_power_product()` dobra `sqrt(w)→w^(1/2)`, vira `Div` em expoente negativo e mescla potências de bases estruturalmente iguais — é o que faz o resíduo `V·T′` (que mistura a forma `Pow` da regra de potência com a forma `sqrt` do motor de derivada) ser reconhecido. A recursão é limitada estruturalmente (A e o resíduo não têm fator transcendental, profundidade ≤ 2); se o cofator ou o resíduo não integram, **declina** (`TermOutcome` não carrega resíduo customizado) — nunca fabrica. Testes IN-53…IN-53c. Fecha `∫x·asin(x)/(1-x²)^(3/2)dx = asin(x)/sqrt(1-x²) − atanh(x)` (caso-referência de SQRT_INTEGRALS_VALIDATION.md INV03/IBP04) e `∫x·asin(x)/sqrt(1-x²)dx` (INV02). **Restam:** famílias de redução `∫x²/√(a²−x²)` (QR04) e `∫1/(x²+a²)^(3/2)` (QR12) — necessárias para INV07/IBP03 (declínio honesto), denominadores quárticos irredutíveis (`1/(x⁴+1)`), substituição+partes aninhadas (`x³e^(x²)`), caso `a=0` em `exp(a*x)` (IN-26), `abs(x)` (IN-29, adiado por design). Todas as lacunas abertas retornam `Unevaluated` honesto.
- [x] **`ReplaceRepeated` / travessia top-down no motor de rewrite**: implementado (2026-10-24). O motor *bottom-up* `apply_rules` (`include/algebra/rewrite/rewrite.hpp`) é preservado como estratégia separada; o percurso top-down é `replace_all` e o looping é `replace_repeated` (`src/rewrite/replace.cpp`), distinguindo `FixedPoint`/`CycleDetected`/`ResourceLimit` com um orçamento único e commit atômico por passe. **TR-05** e **TR-10** agora passam com `FixedPoint` (antes `expect_deferred`); RR-01..RR-04 cobrem a distinção término/ciclo/limite em `tests/expression_rewrite_rules_tests.cpp`.
