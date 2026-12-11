# TODO: Funções Algébricas do CAS

> **Estado 2026-12-11 (ler antes de usar este documento como guia):** a árvore mudou desde
> que ele foi escrito — módulos moram em `src/core/<módulo>/` e a fronteira (parser, APIs que
> aceitam texto, report) em `src/frontend/<módulo>/`; o build produz `algebra_core` +
> `algebra_frontend`. O módulo de integração legado (`src/integration/`, opção
> `ALGEBRA_WITH_INTEGRATION`) foi DELETADO: só existe o Engine v2
> (`algebra::engine::integrate`). Referências antigas a esses caminhos/opção são históricas.
> Visão corrente: `README.md`, `ARCHITECTURE.md`, `TODO_PRIORITARIO.md`,
> `CORE_TEXT_INVENTORY.md`, `SIZE_PROFILER_BLOATY.md`.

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
- [x] **`integrate(expr, x)`**: integração indefinida univariada — **implementada** (etapas 1–9+, testes IN-01…IN-53c; driver `src/integration/integrate.cpp`; engine v2 em `src/integration_engine/`). Cobertura e limites medidos em `GENERAL_FORMULAS_INTEGRATION.md`; o plano histórico vive em `docs/archive/Plano_Integracao_Simbolica.md`.
- [ ] Lacunas restantes de `integrate` (recusas honestas hoje, `Unevaluated`): famílias de redução QR04 (`∫x²/√(a²−x²)`) e QR12 (`∫1/(x²+a²)^(3/2)`) — necessárias para INV07/IBP03; denominadores quárticos irredutíveis (`1/(x⁴+1)`); substituição+partes aninhadas (`x³e^(x²)`); caso `a=0` em `exp(a*x)` (IN-26); `abs(x)` (IN-29, adiado por design).
- [x] **`ReplaceRepeated` / travessia top-down no motor de rewrite**: implementado (2026-10-24). O motor *bottom-up* `apply_rules` (`include/algebra/rewrite/rewrite.hpp`) é preservado como estratégia separada; o percurso top-down é `replace_all` e o looping é `replace_repeated` (`src/rewrite/replace.cpp`), distinguindo `FixedPoint`/`CycleDetected`/`ResourceLimit` com um orçamento único e commit atômico por passe. **TR-05** e **TR-10** agora passam com `FixedPoint` (antes `expect_deferred`); RR-01..RR-04 cobrem a distinção término/ciclo/limite em `tests/expression_rewrite_rules_tests.cpp`.
