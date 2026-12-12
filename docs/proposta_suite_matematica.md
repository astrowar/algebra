# Especificação da suíte de testes matemáticos progressivos (proposta externa adaptada)

> Origem: proposta de suíte de 200 testes em 10 níveis, adaptada ao contexto do SymMath.
> Este documento é a ENTRADA para `docs/test_conformance_plan.md` (agente conformidade-mat).

## Decisões de escopo (respostas às perguntas da proposta)

1. **Tipo de implementação**: sistema HÍBRIDO — o SymMath tem núcleo simbólico tipado
   (AST sem strings, igualdade estrutural) e caminho numérico separado com rastreio
   (`numeric::Approximation`, `Numeric`, cotas de erro). Os testes de integração devem
   cobrir a FRONTIER entre os dois (ex.: `evaluate_numeric`, `nroots`, `find_root_bracketed`).
2. **Linguagem**: C++17 (já definido; testes com o harness `tests/harness.hpp` + ctest).
3. **Formato**: ambos — esta especificação documentada + testes automatizados incrementais.

## Mapeamento dos níveis propuesta → módulos do SymMath

| Nível propuesto | Módulos existentes | Estado hoje |
| --- | --- | --- |
| 01 Aritmética básica | core-numbers (Integer/Rational) | teste já cobre aritmética exata |
| 02 Potências/raízes/módulo | core-expression (pow/sqrt/abs) + core-numbers | representação OK; avaliação numérica = stub |
| 03 Álgebra/equações | algebra-expand-factor, polynomial, solver | contrato de stub fixado; gate matemático futuro |
| 04 Trigonometria | core-expression (FnKind) + algebra-trig | identidade/roundtrip de stub |
| 05 Limites | calculus-derivative-limit | status Unknown + FailureKind honestos |
| 06 Derivadas | calculus differentiate | stub fiel; regras futuras |
| 07 Integrais indefinidas | calculus integrate | stub fiel; políticas de condição/teste |
| 08 Integrais definidas | calculus + numeric/integrate | stub + fronteira Approximation |
| 09 Integrais avançadas | numeric/integrate (impróprias/contorno), IteratedRange | tipos prontos, algoritmos ausentes |
| 10 Validação numérica | core-numbers Numeric + numeric/value | D29 já cobre honestidade binária |

## Adaptações obrigatórias ao contrato do SymMath

- **Sem parser textual**: casos como `2 **` / `2 + abc` (erro de sintaxe) NÃO se aplicam —
  a entrada é AST tipada; validação ocorre na construção (`reject`/trap ou exceção em modo
  host). O equivalente do nível 01-casos-de-erro são os `EXPECT_REJECT` já presentes
  (denominador zero, índice inválido, ordem negativa, operando nulo).
- **Divisão por zero (A016)**: é entrada mal-formada → lançamento/trap na fábrica, nunca
  resultado; testar via `EXPECT_REJECT`.
- **`0.1 + 0.2 ≠ 0.3` (V002)**: o tipo `Numeric` NÃO esconde isso atrás de `==`; o teste
  correto é `approximately_equal` com tolerância explícita (já implementado em
  tests/modules/core_numbers_test.cpp).
- **Comparação simbólica**: equivalência via `equivalent(left, right, EquivalenceQuery)`
  + critério circular recomendado pela proposta: derivar o resultado da integral e conferir
  que equivale ao integrando (com domínio respeitado). Isso vira gate futuro quando houver
  normalização canônica (D12).
- **Tolerâncias** (adotadas como ponto de partida): inteira = exata; decimal/trig = 1e-10;
  derivada/integral numéricas = 1e-7; complexo numérico = 1e-6. Em SymMath as tolerâncias
  SEMPRE explícitas nos parâmetros (`approximately_equal(other, tol)`), nunca globais.
- **Ausência ≠ palpite**: cada caso "esperado: divergente/impróprio" testa não só o valor,
  mas que o módulo declara `FailureKind`/`IntegrationStatus::Divergent` corretamente.

## Pipeline de execução (aceito, com adaptation ctest)

1. Unitários: `module_*` (15 binários atuais) — contrato de stub hoje, valores dourados depois.
2. Integração: suíte por par de módulos (ver findings do agente interacao-modulos).
3. Regressão: ctest completo + portões module_budget/function_length a cada push.
4. Precisão: tabela acima de tolerâncias; referências por aritmética independente.
5. Stress: expressões grandes sob ResourceLimits (memory_budget_bytes, max_nodes) — alvo embarcado.

## Critério de aprovação de um teste matemático (quando os algoritmos chegarem)

- Simbólico: `equivalent()` OU forma canônica esperada por dump (`check_dump`), conforme D4/D12.
- Numérico: `|obtido - esperado| < ε` com ε da tabela, sempre com cota reportada
  (`BoundKind::Rigorous` quando prometer rigor).
- Integral indefinida: validar derivando o resultado e comparando com o integrando.