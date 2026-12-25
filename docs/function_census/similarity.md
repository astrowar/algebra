# Similaridade semantica entre descricoes (@details)

> Gerado por `tools/doc_similarity.py` (embedding, nao AST).
> Similaridade alta sugere tarefas parecidas — **revisar antes de concluir duplicacao**: a semantica real esta no corpo da funcao.

- Modelo: `sentence-transformers/all-MiniLM-L6-v2` · limiar de cosseno: **0.85** · descricoes: **3174** · pares: **930**.
- Distribuicao de pares por limiar: >=0.6: 292528, >=0.7: 23320, >=0.75: 6393, >=0.8: 2169, >=0.85: 930, >=0.9: 347.

## 1.000 — mesmo modulo
- `symmath::conjunction` — `include/symmath/core/assumptions.hpp:190`: Concatena duas coleções em uma nova coleção.
- `symmath::operator&&` — `include/symmath/core/assumptions.hpp:197`: Concatena duas coleções em uma nova coleção.

## 1.000 — mesmo modulo
- `symmath::operator^` — `include/symmath/core/expression.hpp:990`: Cria um nó Pow com base e expoente dados.
- `symmath::pow` — `include/symmath/core/expression.hpp:997`: Cria um nó Pow com base e expoente dados.

## 1.000 — mesmo modulo
- `symmath::expr_equal` — `include/symmath/core/expression.hpp:1207`: Testa igualdade estrutural entre duas expressões.
- `symmath::is_equal` — `include/symmath/core/expression.hpp:1214`: Testa igualdade estrutural entre duas expressões.

## 1.000 — mesmo modulo
- `symmath::Integer::operator>` — `include/symmath/core/integer.hpp:411`: Testa se a é maior que b.
- `symmath::Rational::operator>` — `include/symmath/core/rational_value.hpp:135`: Testa se a é maior que b.

## 1.000 — mesmo modulo
- `symmath::Integer::operator>=` — `include/symmath/core/integer.hpp:418`: Testa se a é maior ou igual a b.
- `symmath::Rational::operator>=` — `include/symmath/core/rational_value.hpp:142`: Testa se a é maior ou igual a b.

## 1.000 — mesmo modulo
- `symmath::Integer::hash_integer` — `include/symmath/core/integer.hpp:433`: Calcula o hash de um inteiro.
- `symmath::hash_integer` — `include/symmath/core/integer.hpp:456`: Calcula o hash de um inteiro.

## 1.000 — mesmo modulo
- `symmath::fixed_point_report` — `include/symmath/engine/composition.hpp:184`: Itera uma função até o ponto fixo com canal estruturado de parada.
- `symmath::fixed_point_core` — `src/engine/composition.cpp:131`: Itera uma função até o ponto fixo com canal estruturado de parada.

## 1.000 — mesmo modulo
- `symmath::nest_while_report` — `include/symmath/engine/composition.hpp:195`: Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.
- `symmath::nest_while_core` — `src/engine/composition.cpp:178`: Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.

## 1.000 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.

## 1.000 — mesmo modulo
- `symmath::ef::reciprocal_of` — `src/algebra/expand_factor_detail.cpp:110`: Calcula o inverso multiplicativo de um racional.
- `symmath::ef::reciprocal` — `src/algebra/expand_factor_detail.cpp:714`: Calcula o inverso multiplicativo de um racional.

## 1.000 — mesmo modulo
- `symmath::reduce_one_poly` — `src/algebra/rational_reduce.cpp:95`: Constrói o polinômio canônico constante 1.
- `symmath::algebra_detail::poly_one` — `src/algebra/simplify_detail.cpp:18`: Constrói o polinômio canônico constante 1.

## 1.000 — INTERMODULO
- `symmath::provably_positive` — `src/core/format.cpp:77`: Testa se uma expressão é provadamente positiva por leitura estrutural.
- `symmath::provably_positive_core` — `src/internal/positivity.hpp:32`: Testa se uma expressão é provadamente positiva por leitura estrutural.

## 1.000 — mesmo modulo
- `symmath::beta_run` — `src/engine/term_apply.cpp:215`: Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas.
- `symmath::beta_reduce` — `src/engine/term_apply.hpp:24`: Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas.

## 1.000 — mesmo modulo
- `symmath::AtomInterner::global` — `src/internal/atom_intern.hpp:58`: Devolve a instância global do interner de átomos.
- `AtomInterner::global` — `src/internal/poly_canon.cpp:1508`: Devolve a instância global do interner de átomos.

## 1.000 — mesmo modulo
- `symmath::AtomInterner::intern` — `src/internal/atom_intern.hpp:66`: Interne a chave, inserindo-a se ausente, e devolve seu identificador estável.
- `AtomInterner::intern` — `src/internal/poly_canon.cpp:1519`: Interne a chave, inserindo-a se ausente, e devolve seu identificador estável.

## 1.000 — mesmo modulo
- `symmath::AtomInterner::find` — `src/internal/atom_intern.hpp:73`: Busca o identificador de uma chave sem inserí-la.
- `AtomInterner::find` — `src/internal/poly_canon.cpp:1536`: Busca o identificador de uma chave sem inserí-la.

## 1.000 — mesmo modulo
- `symmath::AtomInterner::key_of` — `src/internal/atom_intern.hpp:81`: Devolve o texto da chave correspondente a um identificador.
- `AtomInterner::key_of` — `src/internal/poly_canon.cpp:1546`: Devolve o texto da chave correspondente a um identificador.

## 1.000 — mesmo modulo
- `symmath::AtomInterner::atom_less` — `src/internal/atom_intern.hpp:87`: Compara dois identificadores pela ordem léxica de suas chaves.
- `AtomInterner::atom_less` — `src/internal/poly_canon.cpp:1555`: Compara dois identificadores pela ordem léxica de suas chaves.

## 1.000 — mesmo modulo
- `symmath::flat_ordered_map::empty` — `src/internal/canon_flat_map.hpp:92`: Testa se o mapa ordenado está vazio.
- `symmath::flat_ordered_map::size_is_zero` — `src/internal/canon_flat_map.hpp:97`: Testa se o mapa ordenado está vazio.

## 1.000 — mesmo modulo
- `symmath::densepoly::poly_div` — `src/internal/dense_rat_poly.cpp:194`: Divide um polinômio denso por outro, com quociente e resto.
- `symmath::densepoly::DivWithRemainder::poly_div` — `src/internal/dense_rat_poly.hpp:93`: Divide um polinômio denso por outro, com quociente e resto.

## 1.000 — mesmo modulo
- `symmath::densepoly::poly_exact_quotient` — `src/internal/dense_rat_poly.cpp:218`: Divide um polinômio denso por outro exigindo divisão exata.
- `symmath::densepoly::DivWithRemainder::poly_exact_quotient` — `src/internal/dense_rat_poly.hpp:101`: Divide um polinômio denso por outro exigindo divisão exata.

## 1.000 — mesmo modulo
- `symmath::find` — `src/internal/flat_hash_map.cpp:14`: Busca o valor associado à chave sem inseri-lo.
- `symmath::flat_hash_map::find` — `src/internal/flat_hash_map.hpp:45`: Busca o valor associado à chave sem inseri-lo.

## 1.000 — mesmo modulo
- `symmath::insert` — `src/internal/flat_hash_map.cpp:28`: Insere o par somente quando a chave está ausente.
- `symmath::flat_hash_map::insert` — `src/internal/flat_hash_map.hpp:53`: Insere o par somente quando a chave está ausente.

## 1.000 — mesmo modulo
- `symmath::size` — `src/internal/flat_hash_map.cpp:44`: Conta os pares inseridos na tabela.
- `symmath::flat_hash_map::size` — `src/internal/flat_hash_map.hpp:59`: Conta os pares inseridos na tabela.

## 1.000 — mesmo modulo
- `symmath::empty` — `src/internal/flat_hash_map.cpp:51`: Testa se a tabela está vazia.
- `symmath::flat_hash_map::empty` — `src/internal/flat_hash_map.hpp:64`: Testa se a tabela está vazia.

## 1.000 — mesmo modulo
- `symmath::capacity` — `src/internal/flat_hash_map.cpp:58`: Conta os slots alocados da tabela.
- `symmath::flat_hash_map::capacity` — `src/internal/flat_hash_map.hpp:79`: Conta os slots alocados da tabela.

## 1.000 — mesmo modulo
- `symmath::hash` — `src/internal/flat_hash_map.cpp:66`: Calcula o hash FNV-1a de 64 bits da chave.
- `symmath::flat_hash_map::hash` — `src/internal/flat_hash_map.hpp:86`: Calcula o hash FNV-1a de 64 bits da chave.

## 1.000 — mesmo modulo
- `symmath::probe` — `src/internal/flat_hash_map.cpp:81`: Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem.
- `symmath::flat_hash_map::probe` — `src/internal/flat_hash_map.hpp:93`: Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem.

## 1.000 — mesmo modulo
- `symmath::grow` — `src/internal/flat_hash_map.cpp:91`: Dobra a capacidade da tabela e reinsere todas as entradas ocupadas.
- `symmath::flat_hash_map::grow` — `src/internal/flat_hash_map.hpp:98`: Dobra a capacidade da tabela e reinsere todas as entradas ocupadas.

## 1.000 — mesmo modulo
- `symmath::pi_special_at` — `src/internal/notable_angles.cpp:137`: Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada.
- `symmath::internal::pi_special_at` — `src/internal/notable_angles.hpp:37`: Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada.

## 1.000 — mesmo modulo
- `symmath::inverse_raw_row` — `src/internal/notable_angles.cpp:156`: Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo.
- `symmath::internal::inverse_raw_row` — `src/internal/notable_angles.hpp:44`: Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo.

## 1.000 — mesmo modulo
- `symmath::inverse_mag_row` — `src/internal/notable_angles.cpp:169`: Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento.
- `symmath::internal::inverse_mag_row` — `src/internal/notable_angles.hpp:52`: Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento.

## 1.000 — mesmo modulo
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 1.000 — mesmo modulo
- `symmath::rat_of` — `src/internal/poly_canon.cpp:1299`: Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
- `symmath::canon_rational_form` — `src/internal/poly_canon.cpp:1338`: Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.

## 1.000 — mesmo modulo
- `Buffer::integer` — `src/internal/text.cpp:23`: Acrescenta um inteiro de long long ao buffer em decimal.
- `symmath::text::Buffer::integer` — `src/internal/text.hpp:50`: Acrescenta um inteiro de long long ao buffer em decimal.

## 1.000 — mesmo modulo
- `Buffer::rational` — `src/internal/text.cpp:54`: Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d".
- `symmath::text::Buffer::rational` — `src/internal/text.hpp:59`: Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d".

## 1.000 — mesmo modulo
- `Buffer::fixed` — `src/internal/text.cpp:131`: Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato.
- `symmath::text::Buffer::fixed` — `src/internal/text.hpp:64`: Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato.

## 1.000 — mesmo modulo
- `Buffer::view` — `src/internal/text.cpp:177`: Acrescenta a vista de texto ao buffer.
- `symmath::text::Buffer::view` — `src/internal/text.hpp:41`: Acrescenta a vista de texto ao buffer.

## 1.000 — mesmo modulo
- `Buffer::character` — `src/internal/text.cpp:182`: Acrescenta um caractere ao buffer.
- `symmath::text::Buffer::character` — `src/internal/text.hpp:45`: Acrescenta um caractere ao buffer.

## 1.000 — mesmo modulo
- `Buffer::str` — `src/internal/text.cpp:188`: Devolve o texto acumulado no buffer.
- `symmath::text::Buffer::str` — `src/internal/text.hpp:70`: Devolve o texto acumulado no buffer.

## 1.000 — mesmo modulo
- `Buffer::take` — `src/internal/text.cpp:194`: Transfere o texto acumulado, esvaziando o buffer.
- `symmath::text::Buffer::take` — `src/internal/text.hpp:75`: Transfere o texto acumulado, esvaziando o buffer.

## 1.000 — mesmo modulo
- `Buffer::size` — `src/internal/text.cpp:200`: Conta os caracteres acumulados no buffer.
- `symmath::text::Buffer::size` — `src/internal/text.hpp:80`: Conta os caracteres acumulados no buffer.

## 1.000 — mesmo modulo
- `symmath::expression_of_rational` — `src/solver/ode_exact.cpp:431`: Constrói a expressão racional exata de um racional a partir de seu numerador e denominador.
- `symmath::number_of_rational` — `src/solver/ode_special.cpp:220`: Constrói a expressão racional exata de um racional a partir de seu numerador e denominador.

## 0.997 — mesmo modulo
- `symmath::greater` — `include/symmath/core/assumptions.hpp:275`: Cria a hipótese de desigualdade estrita lhs > rhs.
- `symmath::less` — `include/symmath/core/assumptions.hpp:281`: Cria a hipótese de desigualdade estrita lhs < rhs.

## 0.996 — mesmo modulo
- `symmath::ode_classify_contains_approximation` — `src/solver/ode_classify.cpp:384`: Indica se uma árvore contém ilhas do mundo aproximado ou estendido (nós Numeric ou Extended).
- `symmath::contains_approximated_node` — `src/solver/ode_exact.cpp:2303`: Indica se uma árvore contém ilhas do mundo aproximado estendido (nós Numeric ou Extended).

## 0.995 — mesmo modulo
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.

## 0.994 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.

## 0.994 — mesmo modulo
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.

## 0.993 — mesmo modulo
- `symmath::flat_ordered_map::insert` — `src/internal/canon_flat_map.hpp:241`: Insere um par somente quando a chave está ausente.
- `symmath::insert` — `src/internal/flat_hash_map.cpp:28`: Insere o par somente quando a chave está ausente.

## 0.993 — mesmo modulo
- `symmath::flat_ordered_map::insert` — `src/internal/canon_flat_map.hpp:241`: Insere um par somente quando a chave está ausente.
- `symmath::flat_hash_map::insert` — `src/internal/flat_hash_map.hpp:53`: Insere o par somente quando a chave está ausente.

## 0.993 — mesmo modulo
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.

## 0.991 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.

## 0.991 — mesmo modulo
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.

## 0.991 — mesmo modulo
- `symmath::nest_list_report` — `include/symmath/engine/composition.hpp:329`: Aplica uma função repetidamente com histórico e canal nomeado de parada.
- `symmath::nest_list_core` — `src/engine/composition.cpp:275`: Aplica uma função repetidamente com histórico e canal estruturado de parada.

## 0.990 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.

## 0.990 — mesmo modulo
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.

## 0.989 — mesmo modulo
- `symmath::fold_left_report` — `include/symmath/engine/composition.hpp:350`: Acumula elementos com uma operação binária e canal nomeado de recusa.
- `symmath::fold_left_core` — `src/engine/composition.cpp:438`: Acumula elementos com uma operação binária e canal estruturado de recusa.

## 0.989 — mesmo modulo
- `symmath::Assumptions::has_even` — `include/symmath/core/assumptions.hpp:132`: Testa se f foi declarado par por identidade de função abstrata.
- `symmath::Assumptions::has_odd` — `include/symmath/core/assumptions.hpp:138`: Testa se f foi declarado ímpar por identidade de função abstrata.

## 0.987 — mesmo modulo
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:187`: Reescreve uma expressão pelas definições de uma tabela com opções explícitas.
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:198`: Reescreve uma expressão pelas definições de uma tabela em níveis explícitos.

## 0.987 — mesmo modulo
- `symmath::every_level` — `include/symmath/engine/traversal.hpp:21`: Cria uma especificação de níveis para todos os níveis, excluindo a raiz.
- `symmath::including_root` — `include/symmath/engine/traversal.hpp:26`: Cria uma especificação de níveis para todos os níveis, incluindo a raiz.

## 0.987 — INTERMODULO
- `symmath::residue_mod` — `src/inequalities/analysis.cpp:75`: Calcula o resíduo de um racional módulo um período inteiro em [0, período).
- `symmath::periodic_residue` — `src/internal/special_values.cpp:364`: Calcula o resíduo exato de um racional módulo um período inteiro, em [0, período).

## 0.986 — mesmo modulo
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.

## 0.985 — mesmo modulo
- `symmath::map_thread` — `include/symmath/engine/composition.hpp:154`: Aplica uma função nas posições correspondentes de várias listas.
- `symmath::zip_positions` — `src/engine/composition.cpp:216`: Aplica uma função nas posições correspondentes de várias listas, por posição.

## 0.985 — mesmo modulo
- `symmath::AtomInterner::atom_less` — `src/internal/atom_intern.hpp:87`: Compara dois identificadores pela ordem léxica de suas chaves.
- `symmath::atom_key_less` — `src/internal/atom_intern.hpp:121`: Compara dois identificadores internados pela ordem léxica de suas chaves.

## 0.985 — mesmo modulo
- `symmath::atom_key_less` — `src/internal/atom_intern.hpp:121`: Compara dois identificadores internados pela ordem léxica de suas chaves.
- `AtomInterner::atom_less` — `src/internal/poly_canon.cpp:1555`: Compara dois identificadores pela ordem léxica de suas chaves.

## 0.982 — mesmo modulo
- `symmath::conditional` — `include/symmath/engine/patterns.hpp:99`: Cria um padrão filtrado por um predicado identificado.
- `symmath::satisfying` — `include/symmath/engine/patterns.hpp:123`: Cria um padrão filtrado somente por um predicado identificado.

## 0.982 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.

## 0.982 — mesmo modulo
- `symmath::max_var_position` — `src/algebra/groebner.cpp:1604`: Obtém a maior posição de variável declarada em qualquer folha de uma expressão.
- `symmath::min_var_position` — `src/algebra/groebner.cpp:1618`: Obtém a menor posição de variável declarada em qualquer folha de uma expressão.

## 0.982 — mesmo modulo
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.981 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::Expression::operatorbool` — `include/symmath/core/expression.hpp:488`: Testa se a expressão não é nula.

## 0.981 — mesmo modulo
- `symmath::compose_report` — `include/symmath/engine/composition.hpp:317`: Encadeia passos à esquerda com canal nomeado de recusa.
- `symmath::compose_core` — `src/engine/composition.cpp:234`: Encadeia passos à esquerda com canal estruturado de recusa.

## 0.980 — INTERMODULO
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.979 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.

## 0.979 — mesmo modulo
- `symmath::ode_solve_logistic` — `include/symmath/solver/ode_families.hpp:306`: Resolve a EDO logística y' = r·y·(1 − y/K) publicando a forma canônica explícita somente com resíduo provado, e os equilíbrios perdidos pela divisão apenas após verificação por sub
- `symmath::solve_logistic` — `src/solver/ode_families.cpp:723`: Resolve a EDO logística y' = r·y·(1 − y/K), publicando a forma canônica explícita somente com resíduo provado e os equilíbrios y = 0 e y = K somente após verificação por substituiç

## 0.979 — INTERMODULO
- `symmath::DoubleView::fold_rat_int_pow` — `src/algebra/structural.cpp:513`: Eleva uma base racional a expoente inteiro exato.
- `symmath::rational_integer_power` — `src/internal/special_values.cpp:310`: Eleva uma base racional a um expoente inteiro pequeno.

## 0.975 — INTERMODULO
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.975 — INTERMODULO
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.975 — mesmo modulo
- `symmath::n_value` — `include/symmath/numeric/value.hpp:147`: Avalia a expressão com dígitos declarados quando a trajetória é exata em Q.
- `symmath::n_value_complex` — `include/symmath/numeric/value.hpp:156`: Avalia a expressão com dígitos declarados quando a trajetória é exata em Q(i).

## 0.975 — mesmo modulo
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:76`: Relata a decomposição em frações parciais com canal estruturado de recusa.
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:82`: Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.

## 0.974 — mesmo modulo
- `symmath::limit_detail::poly_one` — `src/calculus/limit_detail.cpp:200`: Monta o polinômio canônico constante 1.
- `symmath::limit_detail::poly_zero` — `src/calculus/limit_detail.cpp:206`: Monta o polinômio canônico constante 0.

## 0.974 — mesmo modulo
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.

## 0.973 — mesmo modulo
- `symmath::operator==` — `include/symmath/core/expression.hpp:347`: Testa identidade de handle por ponteiro armazenado.
- `symmath::operator!=` — `include/symmath/core/expression.hpp:357`: Testa diferença de handle por ponteiro armazenado.

## 0.973 — mesmo modulo
- `symmath::AtomInterner::key_of` — `src/internal/atom_intern.hpp:81`: Devolve o texto da chave correspondente a um identificador.
- `symmath::atom_key_text` — `src/internal/atom_intern.hpp:116`: Devolve o texto da chave correspondente a um identificador internado.

## 0.973 — mesmo modulo
- `symmath::atom_key_text` — `src/internal/atom_intern.hpp:116`: Devolve o texto da chave correspondente a um identificador internado.
- `AtomInterner::key_of` — `src/internal/poly_canon.cpp:1546`: Devolve o texto da chave correspondente a um identificador.

## 0.973 — mesmo modulo
- `symmath::flat_ordered_map::lower_bound` — `src/internal/canon_flat_map.hpp:216`: Devolve o primeiro elemento cuja chave não é menor que a indicada.
- `symmath::flat_ordered_map::upper_bound` — `src/internal/canon_flat_map.hpp:230`: Devolve o primeiro elemento cuja chave é maior que a indicada.

## 0.973 — mesmo modulo
- `symmath::factor` — `include/symmath/algebra/factor.hpp:30`: Fatora um polinômio sobre Q sob hipóteses.
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:66`: Fatora completamente um polinômio sobre Q sob hipóteses.

## 0.973 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.

## 0.973 — mesmo modulo
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.

## 0.972 — mesmo modulo
- `symmath::default_rewrite_functors` — `include/symmath/algebra/simplify.hpp:63`: Lista as transformações predefinidas por escopo na representação leve.
- `symmath::default_transformations` — `include/symmath/algebra/simplify.hpp:70`: Lista as transformações predefinidas por escopo na representação legada.

## 0.971 — mesmo modulo
- `symmath::AlgebraicNumber::lower` — `include/symmath/solver/algebraic.hpp:59`: Acessa a cota inferior racional do intervalo de isolamento do número algébrico.
- `symmath::AlgebraicNumber::upper` — `include/symmath/solver/algebraic.hpp:64`: Acessa a cota superior racional do intervalo de isolamento do número algébrico.

## 0.971 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.971 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.970 — mesmo modulo
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.

## 0.970 — mesmo modulo
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.

## 0.970 — mesmo modulo
- `symmath::product_lower` — `include/symmath/calculus/sum_product.hpp:147`: Lê o limite inferior de um nó de produtório.
- `symmath::product_upper` — `include/symmath/calculus/sum_product.hpp:153`: Lê o limite superior de um nó de produtório.

## 0.968 — mesmo modulo
- `symmath::Limbs::begin` — `include/symmath/core/integer.hpp:157`: Retorna o início da magnitude como ponteiro constante.
- `symmath::Limbs::end` — `include/symmath/core/integer.hpp:167`: Retorna o fim da magnitude como ponteiro constante.

## 0.967 — mesmo modulo
- `symmath::power_odd_exponent` — `include/symmath/inequalities/transformations.hpp:126`: Eleva os dois lados de uma constraint a um expoente ímpar.
- `symmath::power_even_exponent` — `include/symmath/inequalities/transformations.hpp:137`: Eleva os dois lados de uma constraint a um expoente par positivo.

## 0.967 — mesmo modulo
- `symmath::sum_lower` — `include/symmath/calculus/sum_product.hpp:123`: Lê o limite inferior de um nó de somatório.
- `symmath::sum_upper` — `include/symmath/calculus/sum_product.hpp:129`: Lê o limite superior de um nó de somatório.

## 0.966 — mesmo modulo
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.965 — mesmo modulo
- `symmath::trace_candidate` — `src/algebra/simplify.cpp:464`: Registra no canal de tracing a geração de uma candidata de simplificação.
- `symmath::trace_cancel_candidate` — `src/algebra/simplify.cpp:478`: Registra no canal de tracing a geração de uma candidata de cancelamento.

## 0.965 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:67`: Cria uma coleção a partir de uma lista de hipóteses.
- `symmath::assumptions` — `include/symmath/core/assumptions.hpp:293`: Cria uma coleção de hipóteses a partir de uma lista de inicialização.

## 0.963 — mesmo modulo
- `symmath::ode_solve_exact_differential` — `include/symmath/solver/ode_families.hpp:178`: Resolve uma equação diferencial exata M(x,y)·dx + N(x,y)·dy = 0 publicando o potencial F = C somente com exatidão provada e ambos os lados de F verificados.
- `symmath::solve_exact_differential` — `src/solver/ode_families.cpp:232`: Resolve uma equação diferencial exata M(x,y)·dx + N(x,y)·dy = 0 provando a exatidão, construindo o potencial em duas primitivas encadeadas e reprovando ambos os lados.

## 0.960 — mesmo modulo
- `symmath::gamma_rational_value` — `src/internal/special_values.cpp:92`: Avalia a função gama em um racional, para inteiros e meios inteiros dentro de um teto.
- `symmath::digamma_rational_value` — `src/internal/special_values.cpp:158`: Avalia a função digama em um racional positivo, para inteiros e meios inteiros dentro de um teto.

## 0.959 — mesmo modulo
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:179`: Reescreve uma expressão pelas definições de uma tabela com opções padrão.
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:187`: Reescreve uma expressão pelas definições de uma tabela com opções explícitas.

## 0.959 — mesmo modulo
- `symmath::RationalInterval::lower` — `include/symmath/core/interval.hpp:50`: Retorna o limite inferior.
- `symmath::RationalInterval::upper` — `include/symmath/core/interval.hpp:55`: Retorna o limite superior.

## 0.958 — mesmo modulo
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.958 — mesmo modulo
- `symmath::groebner_monic` — `include/symmath/algebra/groebner.hpp:311`: Normaliza um polinômio dividindo pelo seu coeficiente líder.
- `symmath::monic_poly` — `src/algebra/groebner.cpp:397`: Normaliza um polinômio interno dividindo todos os coeficientes pelo líder.

## 0.958 — mesmo modulo
- `symmath::rational_form` — `src/algebra/rational.cpp:50`: Converte uma expressão em razão de polinômios canônicos com o registro de átomos.
- `symmath::algebra_detail::render_poly` — `src/algebra/simplify_detail.cpp:130`: Converte um polinômio canônico em expressão usando o registro de átomos.

## 0.957 — mesmo modulo
- `symmath::GaussianValue::GaussianValue` — `include/symmath/core/gaussian_value.hpp:96`: Cria um valor gaussiano a partir das partes.
- `symmath::gaussian_value` — `include/symmath/core/gaussian_value.hpp:114`: Cria um valor gaussiano a partir das partes reais.

## 0.957 — mesmo modulo
- `symmath::ef::distinct_atoms` — `src/algebra/expand_factor_detail.cpp:197`: Lista os átomos distintos de um polinômio canônico com seus graus.
- `symmath::algebra_detail::atom_keys_of` — `src/algebra/simplify_detail.cpp:258`: Lista os átomos distintos de um polinômio canônico.

## 0.957 — mesmo modulo
- `symmath::min_of` — `src/core/interval.cpp:18`: Retorna o menor de dois racionais.
- `symmath::max_of` — `src/core/interval.cpp:25`: Retorna o maior de dois racionais.

## 0.957 — mesmo modulo
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.

## 0.956 — mesmo modulo
- `symmath::factor` — `include/symmath/algebra/factor.hpp:23`: Fatora um polinômio sobre Q.
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:59`: Fatora completamente um polinômio sobre Q.

## 0.956 — mesmo modulo
- `symmath::apart` — `include/symmath/algebra/rational.hpp:27`: Decompõe uma expressão racional em frações parciais.
- `symmath::apart` — `include/symmath/algebra/rational.hpp:34`: Decompõe uma expressão racional em frações parciais na variável indicada.

## 0.956 — INTERMODULO
- `symmath::ef::horner` — `src/algebra/expand_factor_detail.cpp:268`: Avalia um polinômio denso racional exato pelo esquema de Horner.
- `symmath::densepoly::horner` — `src/internal/dense_rat_poly.cpp:42`: Avalia um polinômio denso racional em um ponto exato pelo método de Horner.

## 0.956 — mesmo modulo
- `symmath::run_pass` — `src/engine/definitions.cpp:74`: Executa uma passada de reescrita sobre uma árvore nos níveis dados.
- `symmath::rewrite_pass` — `src/engine/patterns.cpp:566`: Executa uma passada de reescrita nos níveis dados, uma reescrita por nó.

## 0.955 — mesmo modulo
- `symmath::num_detail::zeta_prime_reflected` — `src/numeric/num_detail.cpp:424`: Calcula a derivada de zeta(s) para s<0 por reflexão.
- `symmath::num_detail::zeta_double_prime_reflected` — `src/numeric/num_detail.cpp:508`: Calcula a segunda derivada de zeta(s) para s<0 por reflexão.

## 0.955 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.955 — mesmo modulo
- `symmath::Rational::operator<=` — `include/symmath/core/rational_value.hpp:128`: Testa se a é menor ou igual a b por produto cruzado exato.
- `symmath::Rational::operator<` — `include/symmath/core/rational_value.hpp:150`: Testa se a é menor que b por produto cruzado exato.

## 0.954 — mesmo modulo
- `symmath::list` — `include/symmath/core/expression.hpp:726`: Cria um nó List a partir de uma lista de inicialização.
- `symmath::add` — `include/symmath/core/expression.hpp:941`: Cria um nó Add a partir de uma lista de inicialização.

## 0.953 — mesmo modulo
- `symmath::rational_minus_one` — `src/calculus/diff_detail.cpp:31`: Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.

## 0.953 — mesmo modulo
- `symmath::polynomial_quotient` — `include/symmath/algebra/polynomial.hpp:134`: Calcula o quociente da divisão polinomial sobre Q[v].
- `symmath::polynomial_remainder` — `include/symmath/algebra/polynomial.hpp:143`: Calcula o resto da divisão polinomial sobre Q[v].

## 0.953 — mesmo modulo
- `symmath::full_simplify` — `include/symmath/algebra/simplify.hpp:111`: Simplifica uma expressão em escopo estendido.
- `symmath::full_simplify` — `include/symmath/algebra/simplify.hpp:126`: Simplifica uma expressão em escopo estendido com opções explícitas.

## 0.952 — mesmo modulo
- `symmath::list` — `include/symmath/core/expression.hpp:726`: Cria um nó List a partir de uma lista de inicialização.
- `symmath::mul` — `include/symmath/core/expression.hpp:946`: Cria um nó Mul a partir de uma lista de inicialização.

## 0.952 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.951 — mesmo modulo
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.951 — mesmo modulo
- `symmath::sequence_any` — `include/symmath/engine/patterns.hpp:117`: Cria o padrão de sequência zero ou mais elementos.
- `symmath::sequence_zero_or_more` — `include/symmath/engine/patterns.hpp:183`: Cria um padrão de sequência de zero ou mais repetições de um elemento.

## 0.950 — mesmo modulo
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.

## 0.950 — mesmo modulo
- `symmath::num_detail::zeta_prime_euler_maclaurin` — `src/numeric/num_detail.cpp:331`: Calcula a derivada de zeta(s) pela derivada da Euler–Maclaurin.
- `symmath::num_detail::zeta_double_prime_euler_maclaurin` — `src/numeric/num_detail.cpp:455`: Calcula a segunda derivada de zeta(s) pela segunda derivada da Euler–Maclaurin.

## 0.949 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.948 — mesmo modulo
- `symmath::sorted_variables` — `src/algebra/polynomial.cpp:141`: Lista os átomos distintos de um polinômio em ordem léxica de chave.
- `symmath::canon_keys` — `src/algebra/rational.cpp:116`: Lista os átomos distintos de um polinômio canônico em ordem léxica de chave.

## 0.947 — mesmo modulo
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:179`: Reescreve uma expressão pelas definições de uma tabela com opções padrão.
- `symmath::rewrite` — `include/symmath/engine/definitions.hpp:198`: Reescreve uma expressão pelas definições de uma tabela em níveis explícitos.

## 0.947 — mesmo modulo
- `symmath::GaussianValue::is_zero` — `include/symmath/core/gaussian_value.hpp:88`: Testa se o valor é o zero exato.
- `symmath::Numeric::is_zero` — `include/symmath/core/numeric_value.hpp:51`: Testa se o valor é zero.

## 0.946 — mesmo modulo
- `symmath::Integer::operator<=` — `include/symmath/core/integer.hpp:404`: Testa se a é menor ou igual a b.
- `symmath::Integer::operator>=` — `include/symmath/core/integer.hpp:418`: Testa se a é maior ou igual a b.

## 0.946 — mesmo modulo
- `symmath::Integer::operator<=` — `include/symmath/core/integer.hpp:404`: Testa se a é menor ou igual a b.
- `symmath::Rational::operator>=` — `include/symmath/core/rational_value.hpp:142`: Testa se a é maior ou igual a b.

## 0.946 — INTERMODULO
- `symmath::ef::mono_degree` — `src/algebra/expand_factor_detail.cpp:133`: Calcula o grau total de um monômio somando seus expoentes.
- `symmath::total_degree_of` — `src/internal/poly_canon.cpp:1003`: Calcula o grau total de um monômio, a soma de todos os seus expoentes.

## 0.946 — mesmo modulo
- `symmath::node_construct_payload` — `src/core/expression.cpp:168`: Constrói somente o membro ativo do payload conforme o tipo do nó.
- `symmath::node_destroy_payload` — `src/core/expression.cpp:183`: Destrói o membro ativo do payload conforme o tipo do nó.

## 0.946 — mesmo modulo
- `symmath::cancel` — `include/symmath/algebra/rational.hpp:41`: Cancela fatores comuns entre numerador e denominador.
- `symmath::algebra_detail::rf_reduce` — `src/algebra/simplify_detail.cpp:424`: Cancela fatores comuns entre numerador e denominador de uma razão.

## 0.945 — mesmo modulo
- `symmath::numv_sum_bound` — `src/numeric/transcendent.cpp:389`: Calcula a cota de erro de soma com arredondamento da máquina.
- `symmath::numv_quotient_bound` — `src/numeric/transcendent.cpp:410`: Calcula a cota de erro de quociente com arredondamento da máquina.

## 0.945 — mesmo modulo
- `symmath::positive_infinity` — `include/symmath/core/expression.hpp:750`: Cria um nó Extended de infinito positivo.
- `symmath::negative_infinity` — `include/symmath/core/expression.hpp:754`: Cria um nó Extended de infinito negativo.

## 0.944 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.944 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.944 — mesmo modulo
- `symmath::ef::to_dense` — `src/algebra/expand_factor_detail.cpp:217`: Projeta um polinômio canônico univariado em vetor denso de coeficientes.
- `symmath::ef::canon_from_dense` — `src/algebra/expand_factor_detail.cpp:243`: Converte um vetor denso de coeficientes em polinômio canônico univariado.

## 0.943 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.943 — mesmo modulo
- `symmath::rat_pow_integer` — `src/internal/poly_canon.cpp:91`: Eleva uma base racional a um expoente inteiro de forma exata.
- `symmath::rational_integer_power` — `src/internal/special_values.cpp:310`: Eleva uma base racional a um expoente inteiro pequeno.

## 0.943 — mesmo modulo
- `symmath::Limbs::at` — `include/symmath/core/integer.hpp:95`: Acessa uma palavra mutável por índice.
- `symmath::Limbs::operator[]` — `include/symmath/core/integer.hpp:108`: Acessa uma palavra mutável por operador de índice.

## 0.943 — mesmo modulo
- `symmath::ode_solve_bernoulli` — `include/symmath/solver/ode_families.hpp:228`: Resolve uma EDO de Bernoulli y' + P(x)·y = Q(x)·y^n, delegando os casos lineares n = 0 ou n = 1 ao núcleo e verificando diretamente a substituição z = y^(1−n) nos casos gerais.
- `symmath::solve_bernoulli` — `src/solver/ode_families.cpp:449`: Resolve uma EDO de Bernoulli y' + P·y = Q·y^n delegando os casos lineares n = 0 ou 1 e verificando diretamente a substituição z = y^(1−n) nos casos gerais.

## 0.943 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.

## 0.943 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.943 — mesmo modulo
- `symmath::ef::diff_plus` — `src/algebra/expand_factor_detail.cpp:546`: Monta a soma dos quadrados correspondentes a um par de diferença de quadrados.
- `symmath::ef::diff_minus` — `src/algebra/expand_factor_detail.cpp:558`: Monta a diferença dos quadrados correspondentes a um par de diferença de quadrados.

## 0.942 — mesmo modulo
- `symmath::entry_is_parameter` — `src/linalg/eigen.cpp:161`: Indica se uma entrada é parâmetro (símbolo ou racional).
- `symmath::mat03_allowed_entry` — `src/linalg/solve.cpp:351`: Indica se uma entrada é símbolo ou racional.

## 0.942 — mesmo modulo
- `symmath::transform` — `include/symmath/engine/rules.hpp:218`: Transforma uma expressão com regras e opções padrão.
- `symmath::transform` — `include/symmath/engine/rules.hpp:226`: Transforma uma expressão com regras e opções explícitas.

## 0.942 — mesmo modulo
- `symmath::ode_solve_ivp_laplace` — `include/symmath/solver/ode_families.hpp:277`: Face declarada de problema de valor inicial via transformada de Laplace, que valida a forma da entrada antes de recusar por ausência de facility de Laplace na casa.
- `symmath::solve_ivp_laplace` — `src/solver/ode_families.cpp:689`: Face declarada de problema de valor inicial via transformada de Laplace que valida a forma da entrada antes de recusar por ausência de facility de Laplace.

## 0.942 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.

## 0.941 — mesmo modulo
- `symmath::SumOutcome::resolved` — `include/symmath/calculus/sum_product.hpp:167`: Indica se o resultado de somatório foi avaliado em forma fechada sem falha estrutural.
- `symmath::evaluated` — `src/calculus/sum_product.cpp:88`: Monta um resultado de somatório avaliado em forma fechada, sem falha estrutural.

## 0.941 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.

## 0.941 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.

## 0.941 — INTERMODULO
- `symmath::DoubleView::fold_rat_int_pow` — `src/algebra/structural.cpp:513`: Eleva uma base racional a expoente inteiro exato.
- `symmath::rat_pow_integer` — `src/internal/poly_canon.cpp:91`: Eleva uma base racional a um expoente inteiro de forma exata.

## 0.940 — mesmo modulo
- `symmath::n_minimize` — `include/symmath/numeric/optimize.hpp:65`: Encontra um mínimo local da função objetivo a partir de zero em cada variável.
- `symmath::n_maximize` — `include/symmath/numeric/optimize.hpp:87`: Encontra um máximo local da função objetivo a partir de zero em cada variável.

## 0.940 — mesmo modulo
- `symmath::unit_denominator` — `src/algebra/simplify.cpp:83`: Testa se o denominador de uma forma racional é o polinômio unitário.
- `symmath::algebra_detail::rf_den_is_one` — `src/algebra/simplify_detail.cpp:391`: Testa se o denominador de uma razão é o polinômio unitário.

## 0.940 — mesmo modulo
- `symmath::monic_poly` — `src/algebra/groebner.cpp:397`: Normaliza um polinômio interno dividindo todos os coeficientes pelo líder.
- `symmath::monic_normalize` — `src/algebra/polynomial.cpp:1107`: Normaliza um polinômio denso racional dividindo pelo coeficiente líder.

## 0.940 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.939 — mesmo modulo
- `symmath::kf_sub` — `src/algebra/polynomial.cpp:251`: Subtrai duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_div` — `src/algebra/polynomial.cpp:276`: Divide duas frações de coeficiente K dentro do orçamento.

## 0.939 — mesmo modulo
- `symmath::lower_triangle_of` — `src/linalg/solve.cpp:147`: Extrai a matriz L unitária de uma matriz fatorada.
- `symmath::upper_triangle_of` — `src/linalg/solve.cpp:161`: Extrai a matriz U de uma matriz fatorada.

## 0.939 — mesmo modulo
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:70`: Relata a expansão recursiva completa com canal estruturado de recusa.
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:75`: Relata a expansão recursiva completa sob hipóteses com canal estruturado de recusa.

## 0.939 — mesmo modulo
- `symmath::apply_term_report` — `include/symmath/engine/composition.hpp:338`: Aplica um termo simbólico a um argumento com canal nomeado de teto beta.
- `symmath::term_apply_outcome` — `src/engine/term_apply.hpp:54`: Aplica um termo funcional a um argumento com canal nomeado de teto beta.

## 0.938 — mesmo modulo
- `symmath::int_literal` — `src/internal/input_guards.cpp:14`: Lê um literal racional inteiro que caiba em long long.
- `symmath::rat_is_nonneg_integer` — `src/internal/poly_canon.cpp:69`: Lê um racional como inteiro não negativo que caiba em long long.

## 0.937 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.937 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.937 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.936 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.936 — mesmo modulo
- `symmath::kf_sub` — `src/algebra/polynomial.cpp:251`: Subtrai duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_mul` — `src/algebra/polynomial.cpp:262`: Multiplica duas frações de coeficiente K dentro do orçamento.

## 0.936 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.936 — mesmo modulo
- `symmath::groebner_monic` — `include/symmath/algebra/groebner.hpp:311`: Normaliza um polinômio dividindo pelo seu coeficiente líder.
- `symmath::monic_normalize` — `src/algebra/polynomial.cpp:1107`: Normaliza um polinômio denso racional dividindo pelo coeficiente líder.

## 0.936 — INTERMODULO
- `symmath::igcd` — `include/symmath/core/rational_value.hpp:163`: Calcula o máximo divisor comum de dois inteiros.
- `symmath::rational_gcd` — `src/internal/poly_canon.cpp:797`: Calcula o máximo divisor comum de dois racionais.

## 0.936 — mesmo modulo
- `symmath::add` — `include/symmath/core/expression.hpp:941`: Cria um nó Add a partir de uma lista de inicialização.
- `symmath::mul` — `include/symmath/core/expression.hpp:946`: Cria um nó Mul a partir de uma lista de inicialização.

## 0.936 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.

## 0.936 — mesmo modulo
- `symmath::ef::normalize` — `src/algebra/expand_factor_detail.cpp:732`: Canonicaliza uma expressão em polinômio com registro de átomos.
- `symmath::canonicalize` — `src/algebra/polynomial.cpp:48`: Canonicaliza uma expressão em polinômio com o registro de átomos de origem.

## 0.936 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.936 — mesmo modulo
- `symmath::GaussianValue::is_zero` — `include/symmath/core/gaussian_value.hpp:88`: Testa se o valor é o zero exato.
- `symmath::NumericValue::is_exact` — `include/symmath/core/numeric_facade.hpp:98`: Testa se o valor é exato.

## 0.936 — mesmo modulo
- `symmath::unsupported` — `src/linalg/eigen.cpp:43`: Cria um EigenResult de recusa NotSupported (ausência honesta).
- `symmath::unsupported` — `src/linalg/linear_programming.cpp:78`: Cria um LpResult de recusa NotSupported (ausência honesta).

## 0.934 — INTERMODULO
- `symmath::calc_detail::free_of` — `src/algebra/arith_fold.cpp:758`: Testa se um símbolo não aparece livre em uma expressão.
- `symmath::has_free_symbol` — `src/internal/ast_args.cpp:184`: Testa se uma expressão contém algum símbolo livre.

## 0.934 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.934 — mesmo modulo
- `symmath::mentions` — `src/internal/ast_args.cpp:161`: Testa se uma expressão contém o alvo em qualquer profundidade.
- `symmath::contains_residual` — `src/internal/ast_args.cpp:206`: Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade.

## 0.934 — mesmo modulo
- `symmath::map_list` — `include/symmath/engine/composition.hpp:232`: Aplica uma função a cada elemento de um nó List.
- `symmath::map_list_core` — `src/engine/composition.cpp:601`: Aplica uma função a cada elemento de um nó List, com motivo de recusa nomeado.

## 0.934 — mesmo modulo
- `symmath::Coeff::is_zero` — `src/algebra/groebner.cpp:57`: Testa se o coeficiente é zero no corpo de coeficientes dele.
- `symmath::Coeff::is_one` — `src/algebra/groebner.cpp:62`: Testa se o coeficiente é um no corpo de coeficientes dele.

## 0.934 — mesmo modulo
- `symmath::flat_ordered_map::end` — `src/internal/canon_flat_map.hpp:122`: Devolve um iterador mutável um passo além do último elemento.
- `symmath::flat_ordered_map::cend` — `src/internal/canon_flat_map.hpp:142`: Devolve um iterador constante um passo além do último elemento.

## 0.934 — mesmo modulo
- `symmath::groebner_monic` — `include/symmath/algebra/groebner.hpp:311`: Normaliza um polinômio dividindo pelo seu coeficiente líder.
- `symmath::pv_monic` — `src/algebra/polynomial.cpp:342`: Normaliza um polinômio sobre o corpo K dividindo cada coeficiente pelo líder.

## 0.934 — mesmo modulo
- `symmath::sign_of` — `include/symmath/inequalities/analysis.hpp:46`: Classifica o sinal de uma expressão sob hipóteses declaradas.
- `symmath::classify` — `src/inequalities/analysis.cpp:380`: Classifica o sinal de uma expressão sob hipóteses, de forma conservadora.

## 0.932 — mesmo modulo
- `symmath::map_thread` — `include/symmath/engine/composition.hpp:154`: Aplica uma função nas posições correspondentes de várias listas.
- `symmath::try_map_thread` — `include/symmath/engine/composition.hpp:208`: Aplica uma função nas posições correspondentes de várias listas com canal nomeado.

## 0.932 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.

## 0.932 — mesmo modulo
- `symmath::try_map_thread` — `include/symmath/engine/composition.hpp:208`: Aplica uma função nas posições correspondentes de várias listas com canal nomeado.
- `symmath::zip_positions` — `src/engine/composition.cpp:216`: Aplica uma função nas posições correspondentes de várias listas, por posição.

## 0.931 — mesmo modulo
- `symmath::AtomInterner::find` — `src/internal/atom_intern.hpp:73`: Busca o identificador de uma chave sem inserí-la.
- `symmath::atom_id_of` — `src/internal/atom_intern.hpp:110`: Busca o identificador de uma chave na instância global sem inserí-la.

## 0.931 — mesmo modulo
- `symmath::atom_id_of` — `src/internal/atom_intern.hpp:110`: Busca o identificador de uma chave na instância global sem inserí-la.
- `AtomInterner::find` — `src/internal/poly_canon.cpp:1536`: Busca o identificador de uma chave sem inserí-la.

## 0.930 — mesmo modulo
- `symmath::constant_coeffs_residual_proven` — `src/solver/ode_exact.cpp:1318`: Prova a família de coeficientes constantes homogêneos exigindo Σ p_k·y^(k) identicamente zero sobre ela.
- `symmath::nonhomogeneous_residual_proven` — `src/solver/ode_exact.cpp:1625`: Prova a família de uma EDO de coeficientes constantes não homogênea exigindo Σ p_k·y^(k) − q identicamente zero.

## 0.930 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.930 — mesmo modulo
- `symmath::direction_kind_name` — `include/symmath/calculus/limit.hpp:37`: Devolve o literal diagnóstico estável do tipo de direção de limite indicado.
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.

## 0.930 — mesmo modulo
- `symmath::GaussianValue::GaussianValue` — `include/symmath/core/gaussian_value.hpp:46`: Copia um valor gaussiano.
- `symmath::GaussianValue::operator=` — `include/symmath/core/gaussian_value.hpp:57`: Atribui uma cópia de um valor gaussiano.

## 0.929 — mesmo modulo
- `symmath::kf_mul` — `src/algebra/polynomial.cpp:262`: Multiplica duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_div` — `src/algebra/polynomial.cpp:276`: Divide duas frações de coeficiente K dentro do orçamento.

## 0.929 — mesmo modulo
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.928 — mesmo modulo
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.928 — mesmo modulo
- `symmath::mentions` — `src/internal/ast_args.cpp:161`: Testa se uma expressão contém o alvo em qualquer profundidade.
- `symmath::mentions_symbol` — `src/internal/ast_args.cpp:173`: Testa se uma expressão contém o símbolo indicado em qualquer profundidade.

## 0.928 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.

## 0.928 — INTERMODULO
- `symmath::free_symbols_of` — `src/engine/term_apply.cpp:70`: Coleta os símbolos livres de uma expressão.
- `symmath::ineq_collect_symbols` — `src/inequalities/inequality_solve.cpp:55`: Coleta, sem duplicatas, os símbolos livres de uma expressão.

## 0.927 — mesmo modulo
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.927 — mesmo modulo
- `symmath::simplify` — `include/symmath/algebra/simplify.hpp:95`: Simplifica uma expressão sob hipóteses.
- `symmath::full_simplify` — `include/symmath/algebra/simplify.hpp:118`: Simplifica uma expressão em escopo estendido sob hipóteses.

## 0.927 — mesmo modulo
- `symmath::rational_form` — `src/algebra/rational.cpp:50`: Converte uma expressão em razão de polinômios canônicos com o registro de átomos.
- `symmath::algebra_detail::rf_from_expr` — `src/algebra/simplify_detail.cpp:290`: Converte uma expressão em razão de polinômios canônicos.

## 0.927 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.927 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.927 — mesmo modulo
- `symmath::power_radical_rule` — `src/algebra/simplify.cpp:268`: Reescreve sqrt(x²) como x sob positividade declarada.
- `symmath::product_square_rule` — `src/algebra/simplify.cpp:288`: Reescreve sqrt(x·x) como x sob positividade declarada.

## 0.927 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.927 — mesmo modulo
- `symmath::algebra_detail::mono_mentions` — `src/algebra/simplify_detail.cpp:141`: Testa se um monômio menciona um átomo.
- `symmath::algebra_detail::poly_mentions` — `src/algebra/simplify_detail.cpp:194`: Testa se um polinômio menciona um átomo.

## 0.927 — INTERMODULO
- `symmath::reduce_one_poly` — `src/algebra/rational_reduce.cpp:95`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_one` — `src/calculus/limit_detail.cpp:200`: Monta o polinômio canônico constante 1.

## 0.927 — INTERMODULO
- `symmath::algebra_detail::poly_one` — `src/algebra/simplify_detail.cpp:18`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_one` — `src/calculus/limit_detail.cpp:200`: Monta o polinômio canônico constante 1.

## 0.927 — INTERMODULO
- `symmath::rat_midpoint` — `src/inequalities/inequality_solve.cpp:165`: Calcula o ponto médio de dois racionais.
- `symmath::midpoint` — `src/numeric/integrate.cpp:109`: Calcula o ponto médio racional de a e b.

## 0.927 — mesmo modulo
- `symmath::find_minimum` — `include/symmath/numeric/optimize.hpp:54`: Encontra um mínimo local da função objetivo a partir dos pontos iniciais.
- `symmath::find_maximum` — `include/symmath/numeric/optimize.hpp:76`: Encontra um máximo local da função objetivo a partir dos pontos iniciais.

## 0.926 — mesmo modulo
- `symmath::numerical_method_name` — `include/symmath/numeric/result.hpp:51`: Devolve o nome diagnóstico do método numérico.
- `symmath::numeric_status_name` — `include/symmath/numeric/value.hpp:59`: Devolve o nome diagnóstico do status numérico.

## 0.925 — mesmo modulo
- `symmath::except` — `include/symmath/engine/patterns.hpp:149`: Cria um padrão que casa qualquer expressão exceto aquelas que casam com uma exceção.
- `symmath::except` — `include/symmath/engine/patterns.hpp:156`: Cria um padrão que casa um padrão interno exceto quando uma exceção também casa.

## 0.925 — mesmo modulo
- `symmath::inverse` — `include/symmath/linalg/solve.hpp:171`: Calcula a inversa de uma matriz quadrada.
- `symmath::determinant` — `include/symmath/linalg/solve.hpp:188`: Calcula o determinante de uma matriz quadrada.

## 0.925 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.924 — mesmo modulo
- `symmath::node_count_cost` — `include/symmath/core/complexity.hpp:22`: Retorna o critério de custo pela contagem de nós.
- `symmath::leaf_count_cost` — `include/symmath/core/complexity.hpp:27`: Retorna o critério de custo pela contagem de folhas.

## 0.924 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.924 — mesmo modulo
- `symmath::Rational::is_one` — `include/symmath/core/rational_value.hpp:91`: Testa se o racional é um.
- `symmath::Rational::is_integer` — `include/symmath/core/rational_value.hpp:101`: Testa se o racional é inteiro.

## 0.924 — INTERMODULO
- `symmath::densepoly::horner` — `src/internal/dense_rat_poly.cpp:42`: Avalia um polinômio denso racional em um ponto exato pelo método de Horner.
- `symmath::solver_detail::poly_value` — `src/solver/solve_detail.hpp:236`: Avalia um polinômio denso em grau crescente num ponto racional por Horner exato.

## 0.923 — INTERMODULO
- `symmath::rational_minus_one` — `src/calculus/diff_detail.cpp:31`: Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.923 — mesmo modulo
- `symmath::map_list` — `include/symmath/engine/composition.hpp:232`: Aplica uma função a cada elemento de um nó List.
- `symmath::try_map_list` — `include/symmath/engine/composition.hpp:243`: Aplica uma função a cada elemento de um nó List com canal nomeado.

## 0.922 — INTERMODULO
- `symmath::rational_minus_one` — `src/calculus/diff_detail.cpp:31`: Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.

## 0.922 — INTERMODULO
- `symmath::rational_minus_one` — `src/calculus/diff_detail.cpp:31`: Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.922 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.922 — mesmo modulo
- `symmath::kf_add` — `src/algebra/polynomial.cpp:236`: Soma duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_sub` — `src/algebra/polynomial.cpp:251`: Subtrai duas frações de coeficiente K dentro do orçamento.

## 0.922 — mesmo modulo
- `symmath::relation_verdict_name` — `include/symmath/inequalities/analysis.hpp:60`: Retorna o nome ASCII canônico de um veredicto de relação.
- `symmath::relation_symbol` — `include/symmath/inequalities/inequality.hpp:39`: Retorna o símbolo ASCII canônico de uma relação.

## 0.921 — mesmo modulo
- `symmath::NumericValue::is_machine` — `include/symmath/core/numeric_facade.hpp:93`: Testa se o valor é aproximado.
- `symmath::NumericValue::is_exact` — `include/symmath/core/numeric_facade.hpp:98`: Testa se o valor é exato.

## 0.921 — mesmo modulo
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.921 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.921 — mesmo modulo
- `symmath::calc_integ::poly_add` — `src/calculus/integ_detail.cpp:798`: Soma dois polinômios paramétricos coeficiente a coeficiente, normalizando e aparando zeros.
- `symmath::calc_integ::poly_sub` — `src/calculus/integ_detail.cpp:812`: Subtrai dois polinômios paramétricos coeficiente a coeficiente, normalizando e aparando zeros.

## 0.921 — mesmo modulo
- `symmath::first` — `include/symmath/algebra/structural.hpp:44`: Extrai a primeira parte de uma expressão.
- `symmath::last` — `include/symmath/algebra/structural.hpp:50`: Extrai a última parte de uma expressão.

## 0.921 — mesmo modulo
- `symmath::Node::Node` — `include/symmath/core/expression.hpp:409`: Constrói um nó do tipo pedido, construindo só o membro ativo do payload.
- `symmath::node_construct_payload` — `src/core/expression.cpp:168`: Constrói somente o membro ativo do payload conforme o tipo do nó.

## 0.920 — mesmo modulo
- `symmath::kf_add` — `src/algebra/polynomial.cpp:236`: Soma duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_mul` — `src/algebra/polynomial.cpp:262`: Multiplica duas frações de coeficiente K dentro do orçamento.

## 0.920 — mesmo modulo
- `symmath::DerivativeVectorResult::complete` — `include/symmath/calculus/differentiate.hpp:129`: Completo = nenhum componente bloqueou o canal E nenhum motivo estruturado foi declarado (entrada fora do dominio também é incomplete: nada foi processado).
- `symmath::GradientResult::complete` — `include/symmath/calculus/vector_ops.hpp:78`: Completo = nenhum componente bloqueou E nenhum motivo estruturado foi declarado.

## 0.919 — mesmo modulo
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:59`: Fatora completamente um polinômio sobre Q.
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:66`: Fatora completamente um polinômio sobre Q sob hipóteses.

## 0.919 — mesmo modulo
- `symmath::parametric_diagonal` — `src/linalg/eigen.cpp:455`: Calcula os pares de uma matriz diagonal 2×2 paramétrica.
- `symmath::parametric_triangular` — `src/linalg/eigen.cpp:476`: Calcula os pares de uma matriz triangular 2×2 paramétrica.

## 0.919 — mesmo modulo
- `symmath::factor` — `include/symmath/algebra/factor.hpp:23`: Fatora um polinômio sobre Q.
- `symmath::factor` — `include/symmath/algebra/factor.hpp:30`: Fatora um polinômio sobre Q sob hipóteses.

## 0.919 — mesmo modulo
- `symmath::Integer::operator==` — `include/symmath/core/integer.hpp:383`: Testa igualdade numérica entre inteiros.
- `symmath::Rational::operator==` — `include/symmath/core/rational_value.hpp:114`: Testa igualdade numérica entre racionais.

## 0.918 — mesmo modulo
- `symmath::limit_detail::eval_add` — `src/calculus/limit_detail.cpp:72`: Avalia uma soma em alvo racional exato somando partes avaliáveis e propagando falha quando alguma parte não é valor exato.
- `symmath::limit_detail::eval_mul` — `src/calculus/limit_detail.cpp:91`: Avalia um produto em alvo racional exato multiplicando partes avaliáveis e propagando falha quando alguma parte não é valor exato.

## 0.918 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.918 — mesmo modulo
- `symmath::sign_of` — `include/symmath/inequalities/analysis.hpp:46`: Classifica o sinal de uma expressão sob hipóteses declaradas.
- `symmath::sign_from_hypotheses` — `src/inequalities/analysis.cpp:338`: Determina o sinal de uma expressão apenas a partir de hipóteses declaradas.

## 0.918 — mesmo modulo
- `symmath::beta_rational_value` — `src/internal/special_values.cpp:116`: Avalia a função beta em racionais inteiros positivos ou meios inteiros dentro de um teto.
- `symmath::digamma_rational_value` — `src/internal/special_values.cpp:158`: Avalia a função digama em um racional positivo, para inteiros e meios inteiros dentro de um teto.

## 0.918 — mesmo modulo
- `symmath::rational_product` — `src/solver/ode_exact.cpp:146`: Multiplica dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.
- `symmath::rational_sum` — `src/solver/ode_exact.cpp:158`: Soma dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.

## 0.918 — mesmo modulo
- `symmath::numeric_refusal_name` — `include/symmath/core/numeric_core.hpp:30`: Retorna o nome diagnóstico de uma NumericRefusal.
- `symmath::numeric_kind_name` — `include/symmath/core/numeric_facade.hpp:30`: Retorna o nome diagnóstico de um NumericKind.

## 0.917 — mesmo modulo
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.917 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.917 — mesmo modulo
- `symmath::ode_solve_homogeneous` — `include/symmath/solver/ode_families.hpp:199`: Resolve uma EDO homogênea de primeira ordem y' = F(y/x) pela redução v = y/x, publicando a relação implícita em (x,y) somente quando a derivada total fecha.
- `symmath::solve_homogeneous` — `src/solver/ode_families.cpp:329`: Resolve uma EDO homogênea de primeira ordem y' = F(y/x) pela redução v = y/x para a classe separável, voltando a (x,y) com prova de derivada total e recuperando as retas perdidas p

## 0.917 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.916 — mesmo modulo
- `symmath::num_detail::si_taylor` — `src/numeric/num_detail.cpp:21`: Calcula Si(x) por série de Taylor com recorrência de termos.
- `symmath::num_detail::si_series` — `src/numeric/num_detail.cpp:740`: Calcula Si(x) por série de Taylor.

## 0.916 — mesmo modulo
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:76`: Relata a decomposição em frações parciais com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.916 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.

## 0.916 — mesmo modulo
- `symmath::monic_poly` — `src/algebra/groebner.cpp:397`: Normaliza um polinômio interno dividindo todos os coeficientes pelo líder.
- `symmath::pv_monic` — `src/algebra/polynomial.cpp:342`: Normaliza um polinômio sobre o corpo K dividindo cada coeficiente pelo líder.

## 0.916 — mesmo modulo
- `symmath::NumericValue::is_machine` — `include/symmath/core/numeric_facade.hpp:93`: Testa se o valor é aproximado.
- `symmath::Numeric::is_finite` — `include/symmath/core/numeric_value.hpp:56`: Testa se o valor é finito.

## 0.915 — mesmo modulo
- `symmath::ode_solve_ivp` — `include/symmath/solver/ode_exact.hpp:271`: Resolve um problema de valor inicial fixando as constantes da família geral por um sistema linear exato, preservando a família geral quando a solução não é única.
- `symmath::solve_initial_value_problem` — `src/solver/ode_exact.cpp:2770`: Resolve um problema de valor inicial fixando as constantes da família geral por um sistema linear exato ampliado, distinguindo solução determinada, inconsistência provada e busca p

## 0.915 — mesmo modulo
- `symmath::compare_magnitude` — `src/core/integer.cpp:194`: Compara duas magnitudes sem sinal.
- `symmath::mul_magnitude` — `src/core/integer.cpp:251`: Multiplica duas magnitudes sem sinal.

## 0.915 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.915 — mesmo modulo
- `symmath::flat_ordered_map::begin` — `src/internal/canon_flat_map.hpp:117`: Devolve um iterador mutável para o primeiro elemento.
- `symmath::flat_ordered_map::cbegin` — `src/internal/canon_flat_map.hpp:137`: Devolve um iterador constante para o primeiro elemento.

## 0.915 — mesmo modulo
- `symmath::exp_to_trig` — `include/symmath/algebra/trigonometric.hpp:59`: Converte exponenciais de volta para formas trigonométricas.
- `symmath::to_trig_tree` — `src/algebra/trigonometric.cpp:501`: Converte recursivamente uma árvore de formas exponenciais de Euler de volta a funções trigonométricas.

## 0.915 — mesmo modulo
- `symmath::IntrusivePtr::~IntrusivePtr` — `include/symmath/core/expression.hpp:210`: Libera a posse do handle, destruindo o nó quando a contagem zera.
- `symmath::RefHeader::release` — `include/symmath/core/expression.hpp:316`: Libera a posse, destruindo o nó iterativamente quando a contagem zera.

## 0.914 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.914 — mesmo modulo
- `symmath::Integer::Integer` — `include/symmath/core/integer.hpp:230`: Copia um inteiro.
- `symmath::Integer::operator=` — `include/symmath/core/integer.hpp:241`: Atribui uma cópia de um inteiro.

## 0.914 — mesmo modulo
- `symmath::calc_detail::trig_pi_value` — `src/algebra/arith_fold.cpp:342`: Obtém o valor exato de uma função trigonométrica em um múltiplo de pi.
- `symmath::calc_detail::inverse_trig_value` — `src/algebra/arith_fold.cpp:358`: Obtém o valor exato de uma função trigonométrica inversa em ramo principal.

## 0.914 — mesmo modulo
- `symmath::ode_class_name` — `include/symmath/solver/ode_exact.hpp:69`: Devolve o literal ASCII canônico de uma classe de EDO.
- `symmath::ode_problem_type_name` — `include/symmath/solver/ode_families.hpp:120`: Devolve o literal ASCII canônico de um tipo de problema de EDO.

## 0.913 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.

## 0.913 — mesmo modulo
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.
- `symmath::make_relation` — `src/core/nodes.cpp:206`: Constrói um relacional ou lógico nível expressão.

## 0.913 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.913 — INTERMODULO
- `symmath::evaluation_strategy_name` — `include/symmath/engine/definitions.hpp:39`: Devolve o nome textual de uma estratégia de avaliação.
- `symmath::consistency_name` — `include/symmath/linalg/solve.hpp:50`: Devolve o nome textual de uma consistência.

## 0.913 — mesmo modulo
- `symmath::flatten_add` — `src/internal/poly_canon.cpp:1482`: Achata somente nós Add de uma expressão.
- `symmath::flatten_mul` — `src/internal/poly_canon.cpp:1492`: Achata somente nós Mul de uma expressão.

## 0.913 — mesmo modulo
- `symmath::part` — `include/symmath/algebra/structural.hpp:38`: Extrai uma parte de uma expressão segundo um índice.
- `symmath::last` — `include/symmath/algebra/structural.hpp:50`: Extrai a última parte de uma expressão.

## 0.913 — mesmo modulo
- `symmath::n_roots` — `include/symmath/numeric/roots.hpp:89`: Encontra as raízes de um polinômio univariado.
- `symmath::n_roots_system` — `include/symmath/numeric/roots.hpp:98`: Encontra as raízes de um sistema de polinômios.

## 0.912 — mesmo modulo
- `symmath::columnspace` — `include/symmath/linalg/solve.hpp:238`: Calcula uma base do espaço-coluna.
- `symmath::rowspace` — `include/symmath/linalg/solve.hpp:244`: Calcula uma base do espaço-linha.

## 0.912 — mesmo modulo
- `symmath::canon_keys` — `src/algebra/rational.cpp:116`: Lista os átomos distintos de um polinômio canônico em ordem léxica de chave.
- `symmath::algebra_detail::atom_keys_of` — `src/algebra/simplify_detail.cpp:258`: Lista os átomos distintos de um polinômio canônico.

## 0.912 — mesmo modulo
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.911 — mesmo modulo
- `symmath::format` — `include/symmath/core/format.hpp:27`: Formata uma expressão como dump prefixado estável.
- `symmath::dump` — `src/core/format.cpp:289`: Imprime uma expressão como dump prefixado estável.

## 0.910 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.910 — mesmo modulo
- `symmath::limit_detail::lhopital_rational` — `src/calculus/limit_detail.cpp:2147`: Aplica L'Hôpital em alvo finito racional, recursando pelo limite finito do quociente das derivadas.
- `symmath::limit_detail::lhopital_symbolic` — `src/calculus/limit_detail.cpp:2167`: Aplica L'Hôpital em alvo finito simbólico, recursando pelo limite simbólico do quociente das derivadas.

## 0.910 — mesmo modulo
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.910 — mesmo modulo
- `symmath::solver_detail::ferrari_from_resolvent_root` — `src/solver/cardano_detail.cpp:531`: Calcula as quatro raízes de uma quártica depressada a partir de uma raiz quadrada racional s da resolvente, fatorando em duas quadráticas racionais.
- `symmath::solver_detail::rational_quartic_factor_roots` — `src/solver/cardano_detail.hpp:134`: Calcula as raízes de uma quártica redutível sobre racionais sem raízes racionais, por fatoração inteira explícita em duas quadráticas.

## 0.910 — INTERMODULO
- `symmath::algebra_detail::degree_in` — `src/algebra/simplify_detail.cpp:154`: Obtém o expoente de um átomo em um monômio.
- `symmath::mono_exponent` — `src/linalg/eigen.cpp:198`: Devolve o expoente de um átomo em um monômio.

## 0.910 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.909 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.909 — mesmo modulo
- `symmath::operator<<` — `include/symmath/core/expression.hpp:1251`: Imprime a expressão via o formatador único, em dump prefixado estável.
- `symmath::format` — `include/symmath/core/format.hpp:27`: Formata uma expressão como dump prefixado estável.

## 0.909 — mesmo modulo
- `symmath::result_from_n_integration` — `include/symmath/numeric/result.hpp:99`: Converte um witness de integração numérica no contrato unificado.
- `symmath::result_from_n_sum` — `include/symmath/numeric/result.hpp:111`: Converte um witness de soma numérica no contrato unificado.

## 0.909 — mesmo modulo
- `symmath::require_non_null` — `src/internal/input_guards.cpp:41`: Rejeita uma expressão nula pela mensagem do chamador.
- `symmath::require_symbol` — `src/internal/input_guards.cpp:49`: Rejeita uma expressão que não seja um símbolo pela mensagem do chamador.

## 0.908 — mesmo modulo
- `symmath::operator<<` — `include/symmath/core/expression.hpp:1251`: Imprime a expressão via o formatador único, em dump prefixado estável.
- `symmath::dump` — `src/core/format.cpp:289`: Imprime uma expressão como dump prefixado estável.

## 0.908 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::function_of` — `include/symmath/core/assumptions.hpp:269`: Cria a hipótese de que f é função da variável indicada.

## 0.908 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.908 — mesmo modulo
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.908 — mesmo modulo
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.908 — mesmo modulo
- `symmath::ode_solution_method_name` — `include/symmath/solver/ode_families.hpp:114`: Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
- `symmath::ode_problem_type_name` — `include/symmath/solver/ode_families.hpp:120`: Devolve o literal ASCII canônico de um tipo de problema de EDO.

## 0.908 — mesmo modulo
- `symmath::Assumptions::has_integer` — `include/symmath/core/assumptions.hpp:108`: Testa se n foi declarado inteiro.
- `symmath::Assumptions::has_injective` — `include/symmath/core/assumptions.hpp:144`: Testa se f foi declarado injetivo.

## 0.907 — mesmo modulo
- `symmath::flat_ordered_map::begin` — `src/internal/canon_flat_map.hpp:117`: Devolve um iterador mutável para o primeiro elemento.
- `symmath::flat_ordered_map::rend` — `src/internal/canon_flat_map.hpp:152`: Devolve um iterador reverso mutável um passo além do primeiro elemento.

## 0.907 — mesmo modulo
- `symmath::numerator` — `include/symmath/algebra/structural.hpp:24`: Extrai o numerador de uma fração reconhecível.
- `symmath::denominator` — `include/symmath/algebra/structural.hpp:30`: Extrai o denominador de uma fração reconhecível.

## 0.907 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.907 — mesmo modulo
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.907 — mesmo modulo
- `symmath::default_limits` — `include/symmath/engine/limits.hpp:83`: Devolve os limites padrão de recursos vigentes.
- `symmath::set_default_limits` — `include/symmath/engine/limits.hpp:90`: Substitui os limites padrão de recursos vigentes.

## 0.907 — mesmo modulo
- `symmath::GroebnerReductionResult::ok` — `include/symmath/algebra/groebner.hpp:143`: Indica se o resultado de redução de Groebner corresponde a um resto válido.
- `symmath::GroebnerExpressionResult::ok` — `include/symmath/algebra/groebner.hpp:301`: Indica se o resultado de uma operação elementar de Groebner é válido.

## 0.907 — mesmo modulo
- `symmath::Identifier::operator<` — `include/symmath/core/identifier.hpp:98`: Ordena identificadores por texto e, em empate, por procedência.
- `symmath::compare_identifier` — `src/core/equivalence.cpp:284`: Compara identificadores por texto e, em empate, por procedência.

## 0.907 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.906 — mesmo modulo
- `symmath::NumericValue::is_exact` — `include/symmath/core/numeric_facade.hpp:98`: Testa se o valor é exato.
- `symmath::Numeric::is_finite` — `include/symmath/core/numeric_value.hpp:56`: Testa se o valor é finito.

## 0.906 — mesmo modulo
- `symmath::gamma_rational_value` — `src/internal/special_values.cpp:92`: Avalia a função gama em um racional, para inteiros e meios inteiros dentro de um teto.
- `symmath::beta_rational_value` — `src/internal/special_values.cpp:116`: Avalia a função beta em racionais inteiros positivos ou meios inteiros dentro de um teto.

## 0.906 — mesmo modulo
- `symmath::mentions_symbol` — `src/internal/ast_args.cpp:173`: Testa se uma expressão contém o símbolo indicado em qualquer profundidade.
- `symmath::contains_residual` — `src/internal/ast_args.cpp:206`: Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade.

## 0.906 — mesmo modulo
- `symmath::Identifier::operator==` — `include/symmath/core/identifier.hpp:84`: Testa igualdade de texto e procedência.
- `symmath::Identifier::operator!=` — `include/symmath/core/identifier.hpp:91`: Testa desigualdade de texto ou procedência.

## 0.906 — mesmo modulo
- `symmath::operator+` — `include/symmath/core/expression.hpp:966`: Cria um nó Add com dois operandos.
- `symmath::operator*` — `include/symmath/core/expression.hpp:978`: Cria um nó Mul com dois operandos.

## 0.906 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.906 — mesmo modulo
- `symmath::distribute_add` — `src/algebra/expand.cpp:426`: Distribui uma soma sobre os casos de um Piecewise.
- `symmath::distribute_mul` — `src/algebra/expand.cpp:440`: Distribui um produto sobre os casos de um Piecewise.

## 0.906 — INTERMODULO
- `symmath::detail::integer_nth_root` — `src/internal/rat_detail.cpp:124`: Calcula a raiz n-ésima exata de um inteiro não negativo por busca binária.
- `symmath::num_detail::integer_root` — `src/numeric/num_detail.cpp:291`: Calcula a raiz n-ésima inteira exata de um inteiro.

## 0.905 — mesmo modulo
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.

## 0.905 — mesmo modulo
- `symmath::NumericValue::integer` — `include/symmath/core/numeric_facade.hpp:70`: Fábrica explícita de valor exato inteiro.
- `symmath::NumericValue::rational` — `include/symmath/core/numeric_facade.hpp:76`: Fábrica explícita de valor exato racional.

## 0.905 — mesmo modulo
- `symmath::rat_is_nonneg_integer` — `src/internal/poly_canon.cpp:69`: Lê um racional como inteiro não negativo que caiba em long long.
- `symmath::rat_is_integer` — `src/internal/poly_canon.cpp:80`: Lê um racional como inteiro de sinal livre que caiba em long long.

## 0.905 — mesmo modulo
- `symmath::num_detail::digamma_real` — `src/numeric/num_detail.hpp:58`: Calcula a função digamma psi(z) para z real fora dos polos.
- `symmath::num_detail::trigamma_real` — `src/numeric/num_detail.hpp:64`: Calcula a função trigamma psi1(z) para z real fora dos polos.

## 0.905 — mesmo modulo
- `symmath::Expression::operator=` — `include/symmath/core/expression.hpp:466`: Atribui uma cópia de uma expressão.
- `symmath::Integer::operator=` — `include/symmath/core/integer.hpp:241`: Atribui uma cópia de um inteiro.

## 0.905 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.905 — mesmo modulo
- `symmath::real` — `include/symmath/core/assumptions.hpp:203`: Cria a hipótese de que x é real.
- `symmath::positive` — `include/symmath/core/assumptions.hpp:213`: Cria a hipótese de que x é positivo.

## 0.904 — mesmo modulo
- `symmath::symbolic_poly_closed_form` — `src/calculus/series.cpp:1100`: Valor fechado SIMBÓLICO Σ_{k>=start} a·k·s^k como árvore canônica (só sob hipóteses declaradas).
- `symmath::symbolic_closed_form` — `src/calculus/series.cpp:1116`: Valor fechado SIMBÓLICO a·r^L/(1−r) como árvore canônica (só sob hipóteses declaradas).

## 0.904 — mesmo modulo
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:70`: Relata a expansão recursiva completa com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.904 — mesmo modulo
- `symmath::int_literal` — `src/internal/input_guards.cpp:14`: Lê um literal racional inteiro que caiba em long long.
- `symmath::rat_is_integer` — `src/internal/poly_canon.cpp:80`: Lê um racional como inteiro de sinal livre que caiba em long long.

## 0.904 — mesmo modulo
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.

## 0.904 — mesmo modulo
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.904 — mesmo modulo
- `symmath::algebra_detail::rf_add` — `src/algebra/simplify_detail.cpp:326`: Soma duas razões de polinômios canônicos.
- `symmath::algebra_detail::rf_mul` — `src/algebra/simplify_detail.cpp:341`: Multiplica duas razões de polinômios canônicos.

## 0.903 — mesmo modulo
- `symmath::numerical_method_name` — `include/symmath/numeric/result.hpp:51`: Devolve o nome diagnóstico do método numérico.
- `symmath::numeric_warning_name` — `include/symmath/numeric/value.hpp:78`: Devolve o nome diagnóstico do aviso numérico.

## 0.903 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.903 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.903 — mesmo modulo
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.

## 0.902 — mesmo modulo
- `symmath::kf_add` — `src/algebra/polynomial.cpp:236`: Soma duas frações de coeficiente K dentro do orçamento.
- `symmath::kf_div` — `src/algebra/polynomial.cpp:276`: Divide duas frações de coeficiente K dentro do orçamento.

## 0.902 — mesmo modulo
- `symmath::collect_matching` — `src/engine/composition.cpp:56`: Coleta em pré-ordem as subexpressões que satisfazem um predicado.
- `symmath::collect_pattern_matches` — `src/engine/composition.cpp:71`: Coleta em pré-ordem as subexpressões que casam com um padrão.

## 0.902 — INTERMODULO
- `symmath::ef::horner` — `src/algebra/expand_factor_detail.cpp:268`: Avalia um polinômio denso racional exato pelo esquema de Horner.
- `symmath::solver_detail::poly_value` — `src/solver/solve_detail.hpp:236`: Avalia um polinômio denso em grau crescente num ponto racional por Horner exato.

## 0.902 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.902 — mesmo modulo
- `symmath::try_map_list` — `include/symmath/engine/composition.hpp:243`: Aplica uma função a cada elemento de um nó List com canal nomeado.
- `symmath::map_list_core` — `src/engine/composition.cpp:601`: Aplica uma função a cada elemento de um nó List, com motivo de recusa nomeado.

## 0.902 — INTERMODULO
- `symmath::reduce_one_poly` — `src/algebra/rational_reduce.cpp:95`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_zero` — `src/calculus/limit_detail.cpp:206`: Monta o polinômio canônico constante 0.

## 0.902 — INTERMODULO
- `symmath::algebra_detail::poly_one` — `src/algebra/simplify_detail.cpp:18`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_zero` — `src/calculus/limit_detail.cpp:206`: Monta o polinômio canônico constante 0.

## 0.902 — mesmo modulo
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.
- `symmath::function_of` — `include/symmath/core/assumptions.hpp:269`: Cria a hipótese de que f é função da variável indicada.

## 0.902 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.901 — mesmo modulo
- `symmath::limit_detail::poly_const` — `src/calculus/limit_detail.cpp:190`: Monta um polinômio canônico constante a partir de um racional.
- `symmath::limit_detail::poly_one` — `src/calculus/limit_detail.cpp:200`: Monta o polinômio canônico constante 1.

## 0.901 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.901 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.

## 0.901 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.

## 0.901 — mesmo modulo
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.901 — mesmo modulo
- `symmath::numeric_status_name` — `include/symmath/numeric/value.hpp:59`: Devolve o nome diagnóstico do status numérico.
- `symmath::numeric_warning_name` — `include/symmath/numeric/value.hpp:78`: Devolve o nome diagnóstico do aviso numérico.

## 0.900 — mesmo modulo
- `symmath::num_detail::zeta_euler_maclaurin` — `src/numeric/num_detail.cpp:76`: Calcula zeta(s) por Euler–Maclaurin com cauda assintótica.
- `symmath::num_detail::zeta_prime_euler_maclaurin` — `src/numeric/num_detail.cpp:331`: Calcula a derivada de zeta(s) pela derivada da Euler–Maclaurin.

## 0.900 — mesmo modulo
- `symmath::Integer::operator+` — `include/symmath/core/integer.hpp:316`: Soma dois inteiros devolvendo um novo valor.
- `symmath::Integer::operator-` — `include/symmath/core/integer.hpp:322`: Subtrai outro inteiro devolvendo um novo valor.

## 0.900 — mesmo modulo
- `symmath::coefficient` — `include/symmath/algebra/polynomial.hpp:60`: Obtém o coeficiente da ordem zero em uma variável.
- `symmath::coefficient` — `include/symmath/algebra/polynomial.hpp:68`: Obtém o coeficiente da ordem exata n em uma variável.

## 0.900 — INTERMODULO
- `symmath::is_approximate` — `include/symmath/core/expression.hpp:604`: Testa se a expressão é um nó Numeric.
- `symmath::is_number` — `src/internal/ast_args.cpp:35`: Testa se uma expressão é o literal numérico inteiro indicado.

## 0.900 — mesmo modulo
- `symmath::Integer::operator<` — `include/symmath/core/integer.hpp:397`: Testa se a é menor que b.
- `symmath::Integer::operator>` — `include/symmath/core/integer.hpp:411`: Testa se a é maior que b.

## 0.900 — mesmo modulo
- `symmath::Integer::operator<` — `include/symmath/core/integer.hpp:397`: Testa se a é menor que b.
- `symmath::Rational::operator>` — `include/symmath/core/rational_value.hpp:135`: Testa se a é maior que b.

## 0.900 — mesmo modulo
- `symmath::Rational::Rational` — `include/symmath/core/rational_value.hpp:28`: Copia um racional.
- `symmath::Rational::operator=` — `include/symmath/core/rational_value.hpp:39`: Atribui uma cópia de um racional.

## 0.900 — mesmo modulo
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.899 — mesmo modulo
- `symmath::compare_magnitude` — `src/core/integer.cpp:194`: Compara duas magnitudes sem sinal.
- `symmath::add_magnitude` — `src/core/integer.cpp:208`: Soma duas magnitudes sem sinal.

## 0.899 — mesmo modulo
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.
- `symmath::solve_status_name` — `include/symmath/solver/solve.hpp:55`: Devolve o literal ASCII canônico de um status de solução.

## 0.899 — mesmo modulo
- `symmath::flat_ordered_map::at` — `src/internal/canon_flat_map.hpp:292`: Acessa o valor associado à chave sem inseri-lo.
- `symmath::find` — `src/internal/flat_hash_map.cpp:14`: Busca o valor associado à chave sem inseri-lo.

## 0.899 — mesmo modulo
- `symmath::flat_ordered_map::at` — `src/internal/canon_flat_map.hpp:292`: Acessa o valor associado à chave sem inseri-lo.
- `symmath::flat_hash_map::find` — `src/internal/flat_hash_map.hpp:45`: Busca o valor associado à chave sem inseri-lo.

## 0.899 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.898 — mesmo modulo
- `symmath::factor` — `include/symmath/algebra/factor.hpp:23`: Fatora um polinômio sobre Q.
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:66`: Fatora completamente um polinômio sobre Q sob hipóteses.

## 0.898 — mesmo modulo
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.898 — mesmo modulo
- `symmath::mentions` — `src/internal/ast_args.cpp:161`: Testa se uma expressão contém o alvo em qualquer profundidade.
- `symmath::has_fn_node` — `src/internal/ast_args.cpp:195`: Testa se uma expressão contém algum nó de função, em qualquer profundidade.

## 0.898 — mesmo modulo
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:82`: Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.898 — mesmo modulo
- `symmath::Expression::operator=` — `include/symmath/core/expression.hpp:466`: Atribui uma cópia de uma expressão.
- `symmath::Rational::operator=` — `include/symmath/core/rational_value.hpp:39`: Atribui uma cópia de um racional.

## 0.897 — mesmo modulo
- `symmath::bb_probe` — `src/numeric/integrate.cpp:642`: Amostra a função caixa-preta no ponto racional dado via contexto.
- `symmath::objective_at` — `src/numeric/optimize.cpp:65`: Amostra a função objetivo no ponto dado.

## 0.897 — mesmo modulo
- `symmath::Integer::operator!=` — `include/symmath/core/integer.hpp:390`: Testa desigualdade numérica entre inteiros.
- `symmath::Rational::operator!=` — `include/symmath/core/rational_value.hpp:121`: Testa desigualdade numérica entre racionais.

## 0.897 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.897 — mesmo modulo
- `symmath::num_detail::zeta_euler_maclaurin` — `src/numeric/num_detail.cpp:76`: Calcula zeta(s) por Euler–Maclaurin com cauda assintótica.
- `symmath::num_detail::zeta_double_prime_euler_maclaurin` — `src/numeric/num_detail.cpp:455`: Calcula a segunda derivada de zeta(s) pela segunda derivada da Euler–Maclaurin.

## 0.897 — mesmo modulo
- `symmath::pv_monic` — `src/algebra/polynomial.cpp:342`: Normaliza um polinômio sobre o corpo K dividindo cada coeficiente pelo líder.
- `symmath::monic_normalize` — `src/algebra/polynomial.cpp:1107`: Normaliza um polinômio denso racional dividindo pelo coeficiente líder.

## 0.897 — mesmo modulo
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.
- `symmath::make_relation` — `src/core/nodes.cpp:206`: Constrói um relacional ou lógico nível expressão.

## 0.897 — mesmo modulo
- `symmath::exp_value_route` — `src/solver/solve.cpp:1140`: Resolve exp(A) = c com c literal zero ou positivo decididos por aritmética, ou c simbólico com positividade declarada viajando, reduzindo a A − log(c) = 0.
- `symmath::log_value_route` — `src/solver/solve.cpp:1182`: Resolve log(A) = c sob o log principal, exigindo positividade declarada de A para c simbólico e reduzindo a A − exp(c) = 0.

## 0.897 — mesmo modulo
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.

## 0.896 — mesmo modulo
- `symmath::expand_report` — `include/symmath/algebra/expand.hpp:59`: Relata a expansão de nível superior com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.896 — mesmo modulo
- `symmath::trace` — `include/symmath/linalg/matrix.hpp:198`: Calcula o traço (soma da diagonal) de uma matriz quadrada.
- `symmath::determinant` — `include/symmath/linalg/solve.hpp:188`: Calcula o determinante de uma matriz quadrada.

## 0.896 — mesmo modulo
- `symmath::Matrix::rows` — `include/symmath/linalg/matrix.hpp:79`: Devolve o número de linhas da matriz.
- `symmath::Matrix::cols` — `include/symmath/linalg/matrix.hpp:84`: Devolve o número de colunas da matriz.

## 0.896 — mesmo modulo
- `symmath::Integer::operator<` — `include/symmath/core/integer.hpp:397`: Testa se a é menor que b.
- `symmath::Integer::operator<=` — `include/symmath/core/integer.hpp:404`: Testa se a é menor ou igual a b.

## 0.896 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.895 — mesmo modulo
- `symmath::failure_matrix_as_text` — `include/symmath/core/failure_matrix.hpp:409`: Formata a matriz inteira como texto humano, uma linha por entrada.
- `symmath::line_of` — `src/core/failure_matrix.cpp:37`: Formata uma entrada da matriz como uma linha de texto.

## 0.895 — mesmo modulo
- `symmath::Numeric::operator-` — `include/symmath/core/numeric_value.hpp:91`: Subtrai um valor aproximado propagando NaN e infinito.
- `symmath::Numeric::operator/` — `include/symmath/core/numeric_value.hpp:103`: Divide por um valor aproximado propagando NaN e infinito.

## 0.895 — mesmo modulo
- `symmath::constraint_sense_name` — `include/symmath/linalg/linear_programming.hpp:26`: Devolve o nome textual do sentido de uma restrição.
- `symmath::consistency_name` — `include/symmath/linalg/solve.hpp:50`: Devolve o nome textual de uma consistência.

## 0.895 — mesmo modulo
- `symmath::detail::try_rational_vector` — `src/internal/rat_detail.cpp:156`: Converte um vetor de expressões em vetor de racionais exatos.
- `symmath::detail::grid_to_vector` — `src/internal/rat_detail.cpp:201`: Converte um vetor de racionais de volta para um vetor de expressões.

## 0.894 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.894 — mesmo modulo
- `symmath::every_level` — `include/symmath/engine/traversal.hpp:21`: Cria uma especificação de níveis para todos os níveis, excluindo a raiz.
- `symmath::first_level` — `include/symmath/engine/traversal.hpp:37`: Cria uma especificação de níveis para o primeiro nível, excluindo a raiz.

## 0.894 — mesmo modulo
- `symmath::IntrusivePtr::operator->` — `include/symmath/core/expression.hpp:253`: Acessa o nó armazenado como ponteiro.
- `symmath::IntrusivePtr::operator*` — `include/symmath/core/expression.hpp:258`: Acessa o nó armazenado como referência.

## 0.893 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.893 — mesmo modulo
- `symmath::complex_imaginary_part` — `include/symmath/core/expression.hpp:623`: Retorna a parte imaginária de um Complex.
- `symmath::GaussianValue::imaginary_part` — `include/symmath/core/gaussian_value.hpp:74`: Retorna a parte imaginária.

## 0.893 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.893 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.893 — mesmo modulo
- `symmath::parse_euler` — `src/algebra/trigonometric.cpp:443`: Reconhece uma expressão como imagem da forma exponencial de Euler de uma função trigonométrica.
- `symmath::assemble_trig` — `src/algebra/trigonometric.cpp:482`: Reconstrói uma função trigonométrica a partir de uma forma de Euler reconhecida.

## 0.893 — mesmo modulo
- `symmath::internal::mark_hit` — `src/internal/notable_angles.cpp:40`: Busca linear do resíduo nas marcas, devolvendo o valor inteiro tabelado.
- `symmath::internal::SixthMark::sixth_mark_hit` — `src/internal/notable_angles.cpp:73`: Busca linear do resíduo nas marcas de sexto, devolvendo o valor racional tabelado.

## 0.893 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::periodic` — `include/symmath/core/assumptions.hpp:237`: Cria a hipótese de periodicidade para uma função abstrata.

## 0.893 — mesmo modulo
- `symmath::collect_free_into` — `src/engine/term_apply.cpp:44`: Coleta os símbolos livres de uma expressão, respeitando parâmetros de Lambda.
- `symmath::free_symbols_of` — `src/engine/term_apply.cpp:70`: Coleta os símbolos livres de uma expressão.

## 0.893 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.893 — mesmo modulo
- `symmath::machine_precision` — `include/symmath/core/machine_precision.hpp:55`: Retorna a configuração global de precisão.
- `symmath::set_machine_precision` — `include/symmath/core/machine_precision.hpp:61`: Define a configuração global de precisão.

## 0.892 — mesmo modulo
- `symmath::solver_detail::is_rational_one` — `src/solver/solve_detail.cpp:191`: Indica se uma expressão é exatamente o racional 1.
- `symmath::solver_detail::is_structural_zero` — `src/solver/solve_detail.cpp:340`: Indica se uma expressão é estruturalmente o racional zero.

## 0.892 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.892 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.892 — mesmo modulo
- `symmath::expand_transform` — `src/algebra/simplify.cpp:66`: Aplica a expansão como transformação de simplificação.
- `symmath::together_transform` — `src/algebra/simplify.cpp:177`: Aplica together como transformação de simplificação.

## 0.892 — mesmo modulo
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.
- `symmath::periodic` — `include/symmath/core/assumptions.hpp:237`: Cria a hipótese de periodicidade para uma função abstrata.

## 0.892 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.892 — mesmo modulo
- `symmath::expand_report` — `include/symmath/algebra/expand.hpp:59`: Relata a expansão de nível superior com canal estruturado de recusa.
- `symmath::expand_report` — `include/symmath/algebra/expand.hpp:64`: Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa.

## 0.892 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.892 — mesmo modulo
- `symmath::ef::negate_poly` — `src/algebra/expand_factor_detail.cpp:122`: Nega todos os coeficientes de um polinômio canônico.
- `symmath::ef::scale_poly` — `src/algebra/expand_factor_detail.cpp:702`: Escala todos os coeficientes de um polinômio canônico.

## 0.892 — mesmo modulo
- `symmath::numv_finish_exact` — `src/numeric/transcendent.cpp:430`: Publica um resultado exato do avaliador numv.
- `symmath::numv_finish_approx` — `src/numeric/transcendent.cpp:449`: Publica um resultado aproximado do avaliador numv com cota de erro.

## 0.892 — mesmo modulo
- `symmath::push_real_chain` — `src/solver/ode_exact.cpp:1091`: Acrescenta à base a cadeia de uma raiz real ρ de multiplicidade m: x^j·e^(ρx) para j < m.
- `symmath::push_euler_real_chain` — `src/solver/ode_exact.cpp:1966`: Acrescenta à base a cadeia de uma raiz real ρ de multiplicidade m para Cauchy-Euler: x^ρ·(log x)^j para j < m.

## 0.892 — INTERMODULO
- `symmath::SymbolAttributes::SymbolAttributes` — `include/symmath/core/attributes.hpp:40`: Cria um conjunto de atributos vazio.
- `symmath::RuleSet::RuleSet` — `include/symmath/engine/rules.hpp:69`: Cria um conjunto de regras vazio.

## 0.892 — mesmo modulo
- `symmath::nest_while` — `include/symmath/engine/composition.hpp:116`: Aplica uma função enquanto um predicado se mantém verdadeiro sobre o estado corrente.
- `symmath::nest_while_report` — `include/symmath/engine/composition.hpp:195`: Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.

## 0.892 — mesmo modulo
- `symmath::nest_while` — `include/symmath/engine/composition.hpp:116`: Aplica uma função enquanto um predicado se mantém verdadeiro sobre o estado corrente.
- `symmath::nest_while_core` — `src/engine/composition.cpp:178`: Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.

## 0.892 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.891 — mesmo modulo
- `symmath::coeff_to_expression` — `src/algebra/groebner.cpp:664`: Renderiza um coeficiente interno como expressão.
- `symmath::kfrac_render` — `src/algebra/polynomial.cpp:383`: Renderiza uma fração de coeficiente K como expressão.

## 0.891 — mesmo modulo
- `symmath::Integer::operator=` — `include/symmath/core/integer.hpp:241`: Atribui uma cópia de um inteiro.
- `symmath::Rational::operator=` — `include/symmath/core/rational_value.hpp:39`: Atribui uma cópia de um racional.

## 0.891 — mesmo modulo
- `symmath::pv_leading_is_rational` — `src/algebra/polynomial.cpp:427`: Testa se o coeficiente líder de um polinômio sobre K é racional não nulo.
- `symmath::monic_normalize` — `src/algebra/polynomial.cpp:1107`: Normaliza um polinômio denso racional dividindo pelo coeficiente líder.

## 0.891 — mesmo modulo
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.890 — mesmo modulo
- `symmath::multiply_both_sides` — `include/symmath/inequalities/transformations.hpp:66`: Multiplica os dois lados de uma constraint por um fator.
- `symmath::scale_both_sides` — `src/inequalities/transformations.cpp:135`: Multiplica ou divide os dois lados de uma constraint decidindo o sentido pelo sinal do fator.

## 0.890 — mesmo modulo
- `symmath::limit_detail::poly_const` — `src/calculus/limit_detail.cpp:190`: Monta um polinômio canônico constante a partir de um racional.
- `symmath::limit_detail::poly_zero` — `src/calculus/limit_detail.cpp:206`: Monta o polinômio canônico constante 0.

## 0.890 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.890 — mesmo modulo
- `symmath::solver_detail::scale_by` — `src/solver/cardano_detail.cpp:133`: Multiplica um termo por um coeficiente escalar sem criar numeral supérflio quando o coeficiente é 1.
- `symmath::scaled_variable` — `src/solver/ode_exact.cpp:1078`: Multiplica um coeficiente pela variável sem produzir numeral supérfluo quando o coeficiente é 1.

## 0.890 — mesmo modulo
- `symmath::replace_all` — `include/symmath/engine/patterns.hpp:337`: Reescreve uma expressão em profundidade pelas regras dadas, até estabilizar.
- `symmath::replace_at_levels` — `include/symmath/engine/patterns.hpp:371`: Reescreve uma expressão pelas regras dadas somente nos níveis endereçados.

## 0.890 — mesmo modulo
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.890 — mesmo modulo
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.

## 0.890 — mesmo modulo
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.890 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.890 — mesmo modulo
- `symmath::Node::Node` — `include/symmath/core/expression.hpp:409`: Constrói um nó do tipo pedido, construindo só o membro ativo do payload.
- `symmath::node_destroy_payload` — `src/core/expression.cpp:183`: Destrói o membro ativo do payload conforme o tipo do nó.

## 0.890 — INTERMODULO
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.890 — mesmo modulo
- `symmath::poly_constant_content` — `src/internal/poly_canon.cpp:808`: Calcula o maior racional que divide todos os coeficientes de um polinômio.
- `symmath::poly_div_by_constant` — `src/internal/poly_canon.cpp:823`: Divide todos os coeficientes de um polinômio por um racional não nulo.

## 0.890 — mesmo modulo
- `symmath::Integer::is_negative` — `include/symmath/core/integer.hpp:278`: Testa se o inteiro é negativo.
- `symmath::Rational::is_negative` — `include/symmath/core/rational_value.hpp:96`: Testa se o racional é negativo.

## 0.890 — mesmo modulo
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.

## 0.890 — mesmo modulo
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.889 — mesmo modulo
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.

## 0.889 — mesmo modulo
- `symmath::ode_class_name` — `include/symmath/solver/ode_exact.hpp:69`: Devolve o literal ASCII canônico de uma classe de EDO.
- `symmath::ode_solution_method_name` — `include/symmath/solver/ode_families.hpp:114`: Devolve o literal ASCII canônico de um método de solução simbólica de EDO.

## 0.889 — INTERMODULO
- `symmath::SymbolAttributes::SymbolAttributes` — `include/symmath/core/attributes.hpp:45`: Cria um conjunto a partir de uma lista de atributos.
- `symmath::RuleSet::RuleSet` — `include/symmath/engine/rules.hpp:75`: Cria um conjunto de regras a partir de uma lista de regras.

## 0.889 — mesmo modulo
- `symmath::algebra_detail::poly_univariate_in` — `src/algebra/simplify_detail.cpp:181`: Testa se um polinômio é univariado em um átomo.
- `symmath::algebra_detail::poly_mentions` — `src/algebra/simplify_detail.cpp:194`: Testa se um polinômio menciona um átomo.

## 0.889 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.

## 0.889 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.

## 0.889 — mesmo modulo
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.
- `symmath::assumptions` — `include/symmath/core/assumptions.hpp:293`: Cria uma coleção de hipóteses a partir de uma lista de inicialização.

## 0.889 — mesmo modulo
- `symmath::densepoly::poly_div` — `src/internal/dense_rat_poly.cpp:194`: Divide um polinômio denso por outro, com quociente e resto.
- `symmath::densepoly::poly_exact_quotient` — `src/internal/dense_rat_poly.cpp:218`: Divide um polinômio denso por outro exigindo divisão exata.

## 0.889 — mesmo modulo
- `symmath::densepoly::poly_div` — `src/internal/dense_rat_poly.cpp:194`: Divide um polinômio denso por outro, com quociente e resto.
- `symmath::densepoly::DivWithRemainder::poly_exact_quotient` — `src/internal/dense_rat_poly.hpp:101`: Divide um polinômio denso por outro exigindo divisão exata.

## 0.889 — mesmo modulo
- `symmath::densepoly::poly_exact_quotient` — `src/internal/dense_rat_poly.cpp:218`: Divide um polinômio denso por outro exigindo divisão exata.
- `symmath::densepoly::DivWithRemainder::poly_div` — `src/internal/dense_rat_poly.hpp:93`: Divide um polinômio denso por outro, com quociente e resto.

## 0.889 — mesmo modulo
- `symmath::densepoly::DivWithRemainder::poly_div` — `src/internal/dense_rat_poly.hpp:93`: Divide um polinômio denso por outro, com quociente e resto.
- `symmath::densepoly::DivWithRemainder::poly_exact_quotient` — `src/internal/dense_rat_poly.hpp:101`: Divide um polinômio denso por outro exigindo divisão exata.

## 0.888 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:67`: Cria uma coleção a partir de uma lista de hipóteses.
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.

## 0.888 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.888 — mesmo modulo
- `symmath::expand_report` — `include/symmath/algebra/expand.hpp:64`: Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa.
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:75`: Relata a expansão recursiva completa sob hipóteses com canal estruturado de recusa.

## 0.888 — mesmo modulo
- `symmath::together_report` — `include/symmath/algebra/rational.hpp:71`: Relata a colocação sobre denominador comum com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.888 — INTERMODULO
- `symmath::ef::scale_poly` — `src/algebra/expand_factor_detail.cpp:702`: Escala todos os coeficientes de um polinômio canônico.
- `symmath::poly_scale` — `src/internal/rat_z.cpp:21`: Escala um polinômio denso de CanonPoly por um racional, descartando coeficientes que zeram.

## 0.888 — mesmo modulo
- `symmath::numeric_add` — `include/symmath/core/numeric_facade.hpp:122`: Soma dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_mul` — `include/symmath/core/numeric_facade.hpp:138`: Multiplica dois valores promovendo para o mundo aproximado quando necessário.

## 0.888 — mesmo modulo
- `symmath::NIntegrationResult::converged` — `include/symmath/numeric/integrate.hpp:46`: Verifica se a integração convergiu sem falha tipada.
- `symmath::OptimizationResult::converged` — `include/symmath/numeric/optimize.hpp:43`: Verifica se a otimização convergiu sem falha tipada.

## 0.888 — mesmo modulo
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:76`: Relata a decomposição em frações parciais com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.888 — mesmo modulo
- `symmath::mentions_symbol` — `src/internal/ast_args.cpp:173`: Testa se uma expressão contém o símbolo indicado em qualquer profundidade.
- `symmath::has_fn_node` — `src/internal/ast_args.cpp:195`: Testa se uma expressão contém algum nó de função, em qualquer profundidade.

## 0.888 — mesmo modulo
- `symmath::RowReduceResult::failed` — `include/symmath/linalg/solve.hpp:95`: Indica se o resultado de redução carrega uma falha nomeada.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.888 — mesmo modulo
- `symmath::Integer::operator+` — `include/symmath/core/integer.hpp:316`: Soma dois inteiros devolvendo um novo valor.
- `symmath::Integer::operator*` — `include/symmath/core/integer.hpp:328`: Multiplica dois inteiros devolvendo um novo valor.

## 0.888 — mesmo modulo
- `symmath::has_fn_node` — `src/internal/ast_args.cpp:195`: Testa se uma expressão contém algum nó de função, em qualquer profundidade.
- `symmath::contains_residual` — `src/internal/ast_args.cpp:206`: Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade.

## 0.887 — mesmo modulo
- `symmath::groebner_verification_name` — `include/symmath/algebra/groebner.hpp:353`: Devolve o nome estável do veredito de verificação de base de Groebner.
- `symmath::GroebnerVerificationResult::valid` — `include/symmath/algebra/groebner.hpp:362`: Indica se o veredito de verificação de base de Groebner é de validade.

## 0.887 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.887 — INTERMODULO
- `symmath::gaussian_collapsed_rational` — `include/symmath/core/gaussian_value.hpp:165`: Colapsa um valor gaussiano para Rational quando a parte imaginária é zero.
- `symmath::gauss_real_if_collapse` — `src/internal/gauss_detail.cpp:20`: Colapsa um par gaussiano real para um racional, quando a parte imaginária é zero.

## 0.887 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::assumptions` — `include/symmath/core/assumptions.hpp:293`: Cria uma coleção de hipóteses a partir de uma lista de inicialização.

## 0.887 — mesmo modulo
- `symmath::increasing_on` — `include/symmath/core/assumptions.hpp:252`: Cria a hipótese de que f é crescente em um intervalo.
- `symmath::decreasing_on` — `include/symmath/core/assumptions.hpp:261`: Cria a hipótese de que f é decrescente em um intervalo.

## 0.887 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:67`: Cria uma coleção a partir de uma lista de hipóteses.
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.

## 0.887 — mesmo modulo
- `symmath::numeric_sub` — `include/symmath/core/numeric_facade.hpp:130`: Subtrai dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_div` — `include/symmath/core/numeric_facade.hpp:146`: Divide dois valores promovendo para o mundo aproximado quando necessário.

## 0.887 — mesmo modulo
- `symmath::residual_zero_basic` — `src/solver/ode_common.hpp:44`: Verifica se um candidato é identicamente zero, tentando primeiro a simplificação completa e, se necessário, a simplificação após expansão.
- `symmath::residual_candidate_zero` — `src/solver/ode_exact.cpp:552`: Verifica se um candidato a resíduo é identicamente zero por simplificação completa ou por cancelamento de coeficientes combinados.

## 0.887 — mesmo modulo
- `symmath::normalize_equation` — `src/solver/solve.cpp:455`: Normaliza uma equação como polinômio univariado na variável dada, a partir da diferença dos lados.
- `symmath::solver_detail::univariate_coeffs` — `src/solver/solve_detail.cpp:843`: Normaliza uma expressão como polinômio univariado na variável dada, com parada precoce quando o grau exato conhecido passa do teto.

## 0.887 — mesmo modulo
- `symmath::add_c` — `src/algebra/complex.cpp:73`: Soma dois pares literais em Q(i) na representação compartilhada.
- `symmath::mul_c` — `src/algebra/complex.cpp:79`: Multiplica dois pares literais em Q(i) na representação compartilhada.

## 0.887 — mesmo modulo
- `symmath::sequence_one_or_more` — `include/symmath/engine/patterns.hpp:175`: Cria um padrão de sequência de uma ou mais repetições de um elemento.
- `symmath::sequence_zero_or_more` — `include/symmath/engine/patterns.hpp:183`: Cria um padrão de sequência de zero ou mais repetições de um elemento.

## 0.886 — mesmo modulo
- `symmath::find_root_bracketed` — `include/symmath/numeric/roots.hpp:119`: Encontra uma raiz por bisseção num intervalo com sinal trocado.
- `symmath::bisect` — `src/numeric/roots.cpp:134`: Executa bisseção racional sobre intervalo com sinal trocado.

## 0.886 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.886 — mesmo modulo
- `symmath::Rational::is_one` — `include/symmath/core/rational_value.hpp:91`: Testa se o racional é um.
- `symmath::Rational::is_negative` — `include/symmath/core/rational_value.hpp:96`: Testa se o racional é negativo.

## 0.886 — mesmo modulo
- `symmath::Rational::operator==` — `include/symmath/core/rational_value.hpp:114`: Testa igualdade numérica entre racionais.
- `symmath::Rational::operator!=` — `include/symmath/core/rational_value.hpp:121`: Testa desigualdade numérica entre racionais.

## 0.886 — mesmo modulo
- `symmath::sign_from_hypotheses` — `src/inequalities/analysis.cpp:338`: Determina o sinal de uma expressão apenas a partir de hipóteses declaradas.
- `symmath::classify` — `src/inequalities/analysis.cpp:380`: Classifica o sinal de uma expressão sob hipóteses, de forma conservadora.

## 0.886 — mesmo modulo
- `symmath::expand` — `include/symmath/algebra/expand.hpp:31`: Expande apenas o nível superior de uma expressão.
- `symmath::expand` — `include/symmath/algebra/expand.hpp:38`: Expande apenas o nível superior de uma expressão sob hipóteses.

## 0.885 — mesmo modulo
- `symmath::expand` — `include/symmath/algebra/expand.hpp:38`: Expande apenas o nível superior de uma expressão sob hipóteses.
- `symmath::simplify` — `include/symmath/algebra/simplify.hpp:95`: Simplifica uma expressão sob hipóteses.

## 0.885 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.885 — mesmo modulo
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.885 — INTERMODULO
- `symmath::limit_detail::eval_fn` — `src/calculus/limit_detail.cpp:141`: Avalia uma função de um argumento em alvo racional exato por pontos notáveis exatos.
- `symmath::num_detail::eval_fn_exact` — `src/numeric/num_detail.cpp:762`: Avalia exatamente um nó Fn de um argumento por ponto notável.

## 0.885 — mesmo modulo
- `symmath::bounded_by` — `src/internal/conditional_rules.cpp:25`: Testa se hipóteses declaram uma variável estritamente entre dois limites.
- `symmath::bound_between` — `src/internal/conditional_rules.cpp:42`: Testa se hipóteses declaram uma variável estritamente entre -1 e 1.

## 0.885 — mesmo modulo
- `symmath::ef::distinct_atoms` — `src/algebra/expand_factor_detail.cpp:197`: Lista os átomos distintos de um polinômio canônico com seus graus.
- `symmath::canon_keys` — `src/algebra/rational.cpp:116`: Lista os átomos distintos de um polinômio canônico em ordem léxica de chave.

## 0.885 — mesmo modulo
- `symmath::together_report` — `include/symmath/algebra/rational.hpp:71`: Relata a colocação sobre denominador comum com canal estruturado de recusa.
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:76`: Relata a decomposição em frações parciais com canal estruturado de recusa.

## 0.885 — mesmo modulo
- `symmath::Numeric::operator+` — `include/symmath/core/numeric_value.hpp:85`: Soma dois valores aproximados propagando NaN e infinito.
- `symmath::Numeric::operator*` — `include/symmath/core/numeric_value.hpp:97`: Multiplica dois valores aproximados propagando NaN e infinito.

## 0.884 — mesmo modulo
- `symmath::sub_magnitude` — `src/core/integer.cpp:227`: Subtrai duas magnitudes sem sinal.
- `symmath::mul_magnitude` — `src/core/integer.cpp:251`: Multiplica duas magnitudes sem sinal.

## 0.884 — INTERMODULO
- `symmath::Integer::gcd` — `include/symmath/core/integer.hpp:370`: Calcula o máximo divisor comum dos valores absolutos.
- `symmath::rational_gcd` — `src/internal/poly_canon.cpp:797`: Calcula o máximo divisor comum de dois racionais.

## 0.884 — mesmo modulo
- `symmath::expand_report` — `include/symmath/algebra/expand.hpp:59`: Relata a expansão de nível superior com canal estruturado de recusa.
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:70`: Relata a expansão recursiva completa com canal estruturado de recusa.

## 0.884 — mesmo modulo
- `symmath::algebraic_refusal_name` — `include/symmath/solver/algebraic.hpp:35`: Devolve o literal ASCII canônico de uma causa de recusa ao reconhecer um número algébrico.
- `symmath::solve_refusal_name` — `include/symmath/solver/solve.hpp:81`: Devolve o literal ASCII canônico de uma causa de recusa do núcleo de resolução.

## 0.884 — INTERMODULO
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.884 — INTERMODULO
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.884 — mesmo modulo
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.884 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.883 — mesmo modulo
- `symmath::product_term` — `include/symmath/calculus/sum_product.hpp:135`: Lê o termo de um nó de produtório.
- `symmath::product_index` — `include/symmath/calculus/sum_product.hpp:141`: Lê o índice de um nó de produtório.

## 0.883 — mesmo modulo
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.
- `symmath::is_inactive` — `include/symmath/core/expression.hpp:820`: Testa se a expressão é um nó Inactive.

## 0.883 — mesmo modulo
- `symmath::algebra_detail::render_poly` — `src/algebra/simplify_detail.cpp:130`: Converte um polinômio canônico em expressão usando o registro de átomos.
- `symmath::algebra_detail::rf_from_expr` — `src/algebra/simplify_detail.cpp:290`: Converte uma expressão em razão de polinômios canônicos.

## 0.883 — mesmo modulo
- `symmath::numeric_sub` — `include/symmath/core/numeric_facade.hpp:130`: Subtrai dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_mul` — `include/symmath/core/numeric_facade.hpp:138`: Multiplica dois valores promovendo para o mundo aproximado quando necessário.

## 0.883 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.883 — mesmo modulo
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.

## 0.883 — mesmo modulo
- `symmath::Integer::sign` — `include/symmath/core/integer.hpp:283`: Retorna o sinal do inteiro.
- `symmath::Integer::operator-` — `include/symmath/core/integer.hpp:310`: Retorna o oposto do inteiro.

## 0.883 — mesmo modulo
- `symmath::rewrite_levels` — `src/internal/walk.cpp:47`: Reescreve os nós que qualificam sob o LevelSpec em pré-ordem, reconstruindo a árvore.
- `symmath::rewrite_postorder` — `src/internal/walk.cpp:75`: Reescreve os nós que qualificam sob o LevelSpec em pós-ordem, filhos antes do nó atual.

## 0.882 — mesmo modulo
- `symmath::Expression::symbol_identity` — `include/symmath/core/expression.hpp:515`: Retorna a identidade simbólica do nó, ou Identifier() vazio quando não é símbolo/constante.
- `symmath::Head::symbolic_name` — `include/symmath/core/head.hpp:56`: Retorna o nome simbólico, ou Identifier() vazio quando não simbólico.

## 0.882 — mesmo modulo
- `symmath::NumericValue::rational` — `include/symmath/core/numeric_facade.hpp:76`: Fábrica explícita de valor exato racional.
- `symmath::NumericValue::machine` — `include/symmath/core/numeric_facade.hpp:82`: Fábrica explícita de valor aproximado.

## 0.882 — INTERMODULO
- `symmath::calc_detail::notable_fn_value` — `src/algebra/arith_fold.cpp:292`: Obtém o valor racional exato de uma função em ponto notável.
- `symmath::num_detail::fn_notable_value` — `src/numeric/num_detail.hpp:70`: Devolve o valor exato racional de FnKind em um ponto notável.

## 0.882 — INTERMODULO
- `symmath::Integer::is_negative` — `include/symmath/core/integer.hpp:278`: Testa se o inteiro é negativo.
- `symmath::algebra_detail::is_negative_integer_power` — `src/algebra/simplify_detail.cpp:118`: Testa se uma expressão é uma potência com expoente inteiro negativo.

## 0.882 — mesmo modulo
- `symmath::Integer::operator-` — `include/symmath/core/integer.hpp:322`: Subtrai outro inteiro devolvendo um novo valor.
- `symmath::Integer::operator*` — `include/symmath/core/integer.hpp:328`: Multiplica dois inteiros devolvendo um novo valor.

## 0.882 — mesmo modulo
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.
- `symmath::solve_refusal_name` — `include/symmath/solver/solve.hpp:81`: Devolve o literal ASCII canônico de uma causa de recusa do núcleo de resolução.

## 0.882 — mesmo modulo
- `symmath::mul_lit` — `src/algebra/complex.cpp:95`: Avalia um produto de fatores como par literal em Q(i) dentro do limite de profundidade.
- `symmath::add_lit` — `src/algebra/complex.cpp:112`: Avalia uma soma de termos como par literal em Q(i) dentro do limite de profundidade.

## 0.881 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.881 — INTERMODULO
- `eval_dense_desc` — `src/calculus/integrate.cpp:3191`: Avalia um polinômio denso em ordem decrescente de coeficientes em um ponto racional por Horner.
- `symmath::densepoly::horner` — `src/internal/dense_rat_poly.cpp:42`: Avalia um polinômio denso racional em um ponto exato pelo método de Horner.

## 0.881 — mesmo modulo
- `symmath::Expression::operator==` — `include/symmath/core/expression.hpp:556`: Testa igualdade estrutural com outra expressão.
- `symmath::expr_equal` — `include/symmath/core/expression.hpp:1207`: Testa igualdade estrutural entre duas expressões.

## 0.881 — mesmo modulo
- `symmath::Expression::operator==` — `include/symmath/core/expression.hpp:556`: Testa igualdade estrutural com outra expressão.
- `symmath::is_equal` — `include/symmath/core/expression.hpp:1214`: Testa igualdade estrutural entre duas expressões.

## 0.881 — mesmo modulo
- `symmath::positive_infinity` — `include/symmath/core/expression.hpp:750`: Cria um nó Extended de infinito positivo.
- `symmath::complex_infinity` — `include/symmath/core/expression.hpp:758`: Cria um nó Extended de infinito complexo.

## 0.881 — mesmo modulo
- `symmath::part` — `include/symmath/algebra/structural.hpp:38`: Extrai uma parte de uma expressão segundo um índice.
- `symmath::first` — `include/symmath/algebra/structural.hpp:44`: Extrai a primeira parte de uma expressão.

## 0.881 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.881 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.881 — mesmo modulo
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.881 — mesmo modulo
- `symmath::integer` — `include/symmath/core/assumptions.hpp:208`: Cria a hipótese de que n é inteiro.
- `symmath::injective` — `include/symmath/core/assumptions.hpp:244`: Cria a hipótese de injetividade de f em um domínio.

## 0.880 — mesmo modulo
- `symmath::OdeSolution::converged` — `include/symmath/numeric/ode.hpp:112`: Verifica se a solução convergiu sem falha tipada.
- `symmath::OptimizationResult::converged` — `include/symmath/numeric/optimize.hpp:43`: Verifica se a otimização convergiu sem falha tipada.

## 0.880 — mesmo modulo
- `symmath::fold_add` — `src/algebra/complex.cpp:187`: Fecha um nó Add cujos termos são todos literais em Q(i).
- `symmath::fold_mul` — `src/algebra/complex.cpp:204`: Fecha um nó Mul cujos fatores são todos literais em Q(i).

## 0.880 — mesmo modulo
- `symmath::rational_rules` — `include/symmath/engine/rules.hpp:119`: Cria o conjunto padrão de regras racionais.
- `symmath::special_function_rules` — `include/symmath/engine/rules.hpp:134`: Cria o conjunto padrão de regras de funções especiais.

## 0.880 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.

## 0.880 — INTERMODULO
- `symmath::ef::square_monomial` — `src/algebra/expand_factor_detail.cpp:502`: Extrai a raiz quadrada exata de um monômio quando expoentes e coeficiente são quadrados perfeitos.
- `symmath::calc_integ::assemble_square_root` — `src/calculus/integ_detail.cpp:913`: Monta a raiz quadrada de um produto agrupado quando todos os expoentes são pares e o coeficiente é quadrado perfeito racional.

## 0.880 — mesmo modulo
- `symmath::sum_poly` — `src/internal/poly_canon.cpp:380`: Normaliza uma soma de termos como polinômio, somando as normalizações de cada termo.
- `symmath::rat_of_sum` — `src/internal/poly_canon.cpp:1127`: Normaliza uma soma de termos como forma racional canônica, somando as normalizações de cada termo.

## 0.880 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.

## 0.880 — mesmo modulo
- `symmath::compare_magnitude` — `src/core/integer.cpp:194`: Compara duas magnitudes sem sinal.
- `symmath::sub_magnitude` — `src/core/integer.cpp:227`: Subtrai duas magnitudes sem sinal.

## 0.880 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.880 — mesmo modulo
- `symmath::MatchResult::unmatched` — `include/symmath/engine/patterns.hpp:243`: Cria um resultado de casamento com as ligações na ordem de captura.
- `symmath::MatchResult::made_from` — `include/symmath/engine/patterns.hpp:250`: Cria um resultado de casamento casado com as ligações coletadas.

## 0.880 — mesmo modulo
- `symmath::ode_method_name` — `include/symmath/numeric/ode.hpp:49`: Devolve o nome diagnóstico do método de EDO.
- `symmath::sum_method_name` — `include/symmath/numeric/sum.hpp:26`: Devolve o nome diagnóstico do método de soma.

## 0.880 — mesmo modulo
- `symmath::complex_real_part` — `include/symmath/core/expression.hpp:617`: Retorna a parte real de um Complex.
- `symmath::complex_imaginary_part` — `include/symmath/core/expression.hpp:623`: Retorna a parte imaginária de um Complex.

## 0.880 — mesmo modulo
- `symmath::numeric_mul` — `include/symmath/core/numeric_facade.hpp:138`: Multiplica dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_div` — `include/symmath/core/numeric_facade.hpp:146`: Divide dois valores promovendo para o mundo aproximado quando necessário.

## 0.880 — mesmo modulo
- `symmath::kf_is_zero` — `src/algebra/polynomial.cpp:205`: Testa se uma fração de coeficiente K é nula.
- `symmath::kf_den_is_one` — `src/algebra/polynomial.cpp:214`: Testa se o denominador de uma fração de coeficiente K é o polinômio unitário.

## 0.879 — mesmo modulo
- `symmath::together_report` — `include/symmath/algebra/rational.hpp:71`: Relata a colocação sobre denominador comum com canal estruturado de recusa.
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:82`: Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.

## 0.879 — mesmo modulo
- `symmath::exponential_conversion` — `src/algebra/trigonometric.cpp:285`: Converte um nó de função trigonométrica ou hiperbólica em sua forma exponencial.
- `symmath::to_exp_tree` — `src/algebra/trigonometric.cpp:305`: Converte recursivamente uma árvore em formas exponenciais de funções trigonométricas e hiperbólicas.

## 0.879 — mesmo modulo
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.
- `symmath::make_relation` — `src/core/nodes.cpp:206`: Constrói um relacional ou lógico nível expressão.

## 0.879 — mesmo modulo
- `symmath::monomial_list` — `include/symmath/algebra/polynomial.hpp:96`: Lista os monômios distintos de uma expressão.
- `symmath::terms_list` — `include/symmath/algebra/polynomial.hpp:102`: Lista os termos somados de uma expressão.

## 0.879 — mesmo modulo
- `symmath::root_isolation_refusal_name` — `include/symmath/solver/root_isolation.hpp:51`: Devolve o literal ASCII canônico de uma causa de recusa do isolamento de raízes reais.
- `symmath::solve_refusal_name` — `include/symmath/solver/solve.hpp:81`: Devolve o literal ASCII canônico de uma causa de recusa do núcleo de resolução.

## 0.879 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.

## 0.879 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.879 — mesmo modulo
- `symmath::Assumptions::has_injective` — `include/symmath/core/assumptions.hpp:144`: Testa se f foi declarado injetivo.
- `symmath::Assumptions::implies_positive` — `include/symmath/core/assumptions.hpp:177`: Testa se x foi declarado positivo, sem inferência além da declaração.

## 0.879 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.879 — mesmo modulo
- `symmath::algebraic_rules` — `include/symmath/engine/rules.hpp:109`: Cria o conjunto padrão de regras algébricas de identidade.
- `symmath::rational_rules` — `include/symmath/engine/rules.hpp:119`: Cria o conjunto padrão de regras racionais.

## 0.878 — mesmo modulo
- `symmath::gauss_mul` — `src/internal/gauss_detail.cpp:49`: Multiplica dois pares gaussianos em Q(i).
- `symmath::gauss_div` — `src/internal/gauss_detail.cpp:72`: Divide dois pares gaussianos em Q(i).

## 0.878 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.878 — mesmo modulo
- `symmath::NumericValue::integer` — `include/symmath/core/numeric_facade.hpp:70`: Fábrica explícita de valor exato inteiro.
- `symmath::NumericValue::machine` — `include/symmath/core/numeric_facade.hpp:82`: Fábrica explícita de valor aproximado.

## 0.878 — mesmo modulo
- `symmath::OdeSolution::converged` — `include/symmath/numeric/ode.hpp:112`: Verifica se a solução convergiu sem falha tipada.
- `symmath::NSumResult::converged` — `include/symmath/numeric/sum.hpp:46`: Verifica se a soma convergiu sem falha tipada.

## 0.878 — mesmo modulo
- `symmath::numeric_add` — `include/symmath/core/numeric_facade.hpp:122`: Soma dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_sub` — `include/symmath/core/numeric_facade.hpp:130`: Subtrai dois valores promovendo para o mundo aproximado quando necessário.

## 0.878 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.878 — mesmo modulo
- `symmath::IntegrationResult::IntegrationResult` — `include/symmath/calculus/integrate.hpp:206`: [ROM-PAS-6] Membros especiais fora de linha (corpo em integrate.cpp). Explicitly defaulted,
- `LimitResult::LimitResult` — `include/symmath/calculus/limit.hpp:93`: [ROM-PAS-6] Membros especiais fora de linha (corpo em limit.cpp): explicitamente defaulted,

## 0.878 — mesmo modulo
- `symmath::ode_solution_method_name` — `include/symmath/solver/ode_families.hpp:114`: Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.

## 0.878 — INTERMODULO
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::rational_sum` — `src/solver/ode_exact.cpp:158`: Soma dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.

## 0.878 — mesmo modulo
- `symmath::MatrixReadReport::failed` — `include/symmath/linalg/matrix.hpp:168`: Indica se o relatório de leitura carrega uma falha.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.877 — mesmo modulo
- `symmath::NIntegrationResult::converged` — `include/symmath/numeric/integrate.hpp:46`: Verifica se a integração convergiu sem falha tipada.
- `symmath::OdeSolution::converged` — `include/symmath/numeric/ode.hpp:112`: Verifica se a solução convergiu sem falha tipada.

## 0.877 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LUFactors::failed` — `include/symmath/linalg/solve.hpp:83`: Indica se a fatoração carrega uma falha nomeada.

## 0.877 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::LUFactors::failed` — `include/symmath/linalg/solve.hpp:83`: Indica se a fatoração carrega uma falha nomeada.

## 0.877 — mesmo modulo
- `symmath::direction_kind_name` — `include/symmath/calculus/limit.hpp:37`: Devolve o literal diagnóstico estável do tipo de direção de limite indicado.
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.

## 0.877 — mesmo modulo
- `symmath::GaussianValue::GaussianValue` — `include/symmath/core/gaussian_value.hpp:46`: Copia um valor gaussiano.
- `symmath::gaussian_neg` — `include/symmath/core/gaussian_value.hpp:121`: Nega um valor gaussiano.

## 0.877 — mesmo modulo
- `symmath::LUFactors::failed` — `include/symmath/linalg/solve.hpp:83`: Indica se a fatoração carrega uma falha nomeada.
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.

## 0.877 — INTERMODULO
- `symmath::evaluation_strategy_name` — `include/symmath/engine/definitions.hpp:39`: Devolve o nome textual de uma estratégia de avaliação.
- `symmath::constraint_sense_name` — `include/symmath/linalg/linear_programming.hpp:26`: Devolve o nome textual do sentido de uma restrição.

## 0.877 — mesmo modulo
- `symmath::including_root` — `include/symmath/engine/traversal.hpp:26`: Cria uma especificação de níveis para todos os níveis, incluindo a raiz.
- `symmath::first_level` — `include/symmath/engine/traversal.hpp:37`: Cria uma especificação de níveis para o primeiro nível, excluindo a raiz.

## 0.877 — mesmo modulo
- `symmath::zero_anchor_rule` — `src/engine/rules.cpp:371`: Cria uma regra de valor-âncora para funções de um argumento, como trigonométricas e especiais.
- `symmath::trig_zero_rule` — `src/engine/rules.cpp:391`: Cria uma regra trigonométrica de valor em zero, aceitando Fn com mais de um argumento.

## 0.877 — mesmo modulo
- `symmath::Integer::sign` — `include/symmath/core/integer.hpp:283`: Retorna o sinal do inteiro.
- `symmath::Rational::sign` — `include/symmath/core/rational_value.hpp:106`: Retorna o sinal do racional.

## 0.877 — mesmo modulo
- `symmath::has_zero_value_after_folding` — `src/calculus/integrate.cpp:279`: Indica se uma expressão é zero diretamente ou após dobra exata.
- `symmath::carries_pow_zero_zero` — `src/calculus/integrate.cpp:309`: Indica se uma expressão contém uma potência 0^0 após dobra exata da base e do expoente.

## 0.877 — mesmo modulo
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.

## 0.876 — INTERMODULO
- `symmath::calc_detail::exact_power` — `src/algebra/arith_fold.cpp:276`: Calcula potência exata de base racional com expoente inteiro ou racional.
- `symmath::num_detail::exact_power` — `src/numeric/num_detail.hpp:113`: Calcula potência inteira exata de uma base racional.

## 0.876 — mesmo modulo
- `symmath::named` — `include/symmath/engine/patterns.hpp:143`: Cria um padrão que casa um padrão interno e liga o candidato inteiro a um nome.
- `symmath::except` — `include/symmath/engine/patterns.hpp:156`: Cria um padrão que casa um padrão interno exceto quando uma exceção também casa.

## 0.876 — mesmo modulo
- `symmath::algebra_detail::rf_from_expr` — `src/algebra/simplify_detail.cpp:290`: Converte uma expressão em razão de polinômios canônicos.
- `symmath::algebra_detail::rf_to_expr` — `src/algebra/simplify_detail.cpp:461`: Converte uma razão de polinômios em expressão.

## 0.876 — INTERMODULO
- `symmath::ineq_mentions` — `src/inequalities/inequality_solve.cpp:75`: Indica se uma expressão menciona um símbolo específico.
- `symmath::mat03_allowed_entry` — `src/linalg/solve.cpp:351`: Indica se uma entrada é símbolo ou racional.

## 0.876 — mesmo modulo
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.

## 0.876 — INTERMODULO
- `symmath::pattern_kind_name` — `include/symmath/engine/patterns.hpp:48`: Devolve o nome textual de uma espécie de padrão.
- `symmath::consistency_name` — `include/symmath/linalg/solve.hpp:50`: Devolve o nome textual de uma consistência.

## 0.876 — mesmo modulo
- `symmath::Integer::operator>` — `include/symmath/core/integer.hpp:411`: Testa se a é maior que b.
- `symmath::Integer::operator>=` — `include/symmath/core/integer.hpp:418`: Testa se a é maior ou igual a b.

## 0.876 — mesmo modulo
- `symmath::Integer::operator>` — `include/symmath/core/integer.hpp:411`: Testa se a é maior que b.
- `symmath::Rational::operator>=` — `include/symmath/core/rational_value.hpp:142`: Testa se a é maior ou igual a b.

## 0.876 — mesmo modulo
- `symmath::Integer::operator>=` — `include/symmath/core/integer.hpp:418`: Testa se a é maior ou igual a b.
- `symmath::Rational::operator>` — `include/symmath/core/rational_value.hpp:135`: Testa se a é maior que b.

## 0.876 — mesmo modulo
- `symmath::Rational::operator>` — `include/symmath/core/rational_value.hpp:135`: Testa se a é maior que b.
- `symmath::Rational::operator>=` — `include/symmath/core/rational_value.hpp:142`: Testa se a é maior ou igual a b.

## 0.876 — mesmo modulo
- `symmath::gauss_add` — `src/internal/gauss_detail.cpp:35`: Soma dois pares gaussianos componente a componente.
- `symmath::gauss_sub` — `src/internal/gauss_detail.cpp:42`: Subtrai dois pares gaussianos componente a componente.

## 0.875 — mesmo modulo
- `symmath::Assumptions::has_positive` — `include/symmath/core/assumptions.hpp:114`: Testa se x foi declarado positivo ou se isso decorre de declaração maior que racional não negativo.
- `symmath::Assumptions::implies_positive` — `include/symmath/core/assumptions.hpp:177`: Testa se x foi declarado positivo, sem inferência além da declaração.

## 0.875 — mesmo modulo
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.875 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.

## 0.875 — mesmo modulo
- `symmath::trace` — `include/symmath/linalg/matrix.hpp:198`: Calcula o traço (soma da diagonal) de uma matriz quadrada.
- `symmath::inverse` — `include/symmath/linalg/solve.hpp:171`: Calcula a inversa de uma matriz quadrada.

## 0.875 — mesmo modulo
- `symmath::fsub` — `src/numeric/transcendent.cpp:70`: Subtrai duas frações normalizadas.
- `symmath::fmul` — `src/numeric/transcendent.cpp:78`: Multiplica duas frações normalizadas.

## 0.875 — mesmo modulo
- `symmath::factor` — `include/symmath/algebra/factor.hpp:30`: Fatora um polinômio sobre Q sob hipóteses.
- `symmath::factor_complete` — `include/symmath/algebra/factor.hpp:59`: Fatora completamente um polinômio sobre Q.

## 0.875 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.

## 0.875 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.875 — mesmo modulo
- `symmath::symbol` — `include/symmath/core/expression.hpp:576`: Cria um nó Symbol a partir de texto.
- `symmath::make_symbol_node` — `src/core/expression.cpp:396`: Constrói um nó Symbol a partir de texto.

## 0.875 — mesmo modulo
- `symmath::extended_kind_name` — `include/symmath/core/expression.hpp:59`: Retorna o nome diagnóstico de um ExtendedKind.
- `symmath::hold_kind_name` — `include/symmath/core/expression.hpp:701`: Retorna o nome diagnóstico de um HoldKind.

## 0.875 — INTERMODULO
- `symmath::Rational::is_zero` — `include/symmath/core/rational_value.hpp:86`: Testa se o racional é zero.
- `symmath::base_is_zero_literal` — `src/internal/poly_canon.cpp:1196`: Testa se uma base é o literal racional zero.

## 0.875 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.875 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.875 — mesmo modulo
- `symmath::flat_ordered_map::end` — `src/internal/canon_flat_map.hpp:122`: Devolve um iterador mutável um passo além do último elemento.
- `symmath::flat_ordered_map::rend` — `src/internal/canon_flat_map.hpp:152`: Devolve um iterador reverso mutável um passo além do primeiro elemento.

## 0.874 — mesmo modulo
- `symmath::Assumptions::has_injective` — `include/symmath/core/assumptions.hpp:144`: Testa se f foi declarado injetivo.
- `symmath::Assumptions::has_decreasing` — `include/symmath/core/assumptions.hpp:156`: Testa se f foi declarado decrescente.

## 0.874 — mesmo modulo
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.874 — mesmo modulo
- `symmath::newton_once` — `src/numeric/roots.cpp:539`: Executa um passo de Newton racional exato.
- `symmath::newton_component` — `src/numeric/roots.cpp:701`: Executa Newton por componente a partir de um ponto racional.

## 0.874 — mesmo modulo
- `symmath::Assumptions::has_nonzero` — `include/symmath/core/assumptions.hpp:126`: Testa se x foi declarado não nulo.
- `symmath::Assumptions::has_injective` — `include/symmath/core/assumptions.hpp:144`: Testa se f foi declarado injetivo.

## 0.874 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.874 — mesmo modulo
- `symmath::Integer::is_zero` — `include/symmath/core/integer.hpp:273`: Testa se o inteiro é zero.
- `symmath::Rational::is_zero` — `include/symmath/core/rational_value.hpp:86`: Testa se o racional é zero.

## 0.874 — mesmo modulo
- `symmath::factor_report` — `include/symmath/algebra/factor.hpp:87`: Relata a fatoração sobre Q nomeando interrupções da varredura de raízes.
- `symmath::factor_report` — `include/symmath/algebra/factor.hpp:92`: Relata a fatoração sobre Q sob hipóteses nomeando interrupções da varredura de raízes.

## 0.874 — mesmo modulo
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.874 — mesmo modulo
- `symmath::GroebnerExpressionResult::ok` — `include/symmath/algebra/groebner.hpp:301`: Indica se o resultado de uma operação elementar de Groebner é válido.
- `symmath::GroebnerVerificationResult::valid` — `include/symmath/algebra/groebner.hpp:362`: Indica se o veredito de verificação de base de Groebner é de validade.

## 0.874 — mesmo modulo
- `symmath::ode_solution_method_name` — `include/symmath/solver/ode_families.hpp:114`: Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
- `symmath::solve_status_name` — `include/symmath/solver/solve.hpp:55`: Devolve o literal ASCII canônico de um status de solução.

## 0.874 — INTERMODULO
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.874 — mesmo modulo
- `symmath::injective` — `include/symmath/core/assumptions.hpp:244`: Cria a hipótese de injetividade de f em um domínio.
- `symmath::function_of` — `include/symmath/core/assumptions.hpp:269`: Cria a hipótese de que f é função da variável indicada.

## 0.874 — mesmo modulo
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.

## 0.874 — INTERMODULO
- `symmath::reduce_one_poly` — `src/algebra/rational_reduce.cpp:95`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_const` — `src/calculus/limit_detail.cpp:190`: Monta um polinômio canônico constante a partir de um racional.

## 0.874 — INTERMODULO
- `symmath::algebra_detail::poly_one` — `src/algebra/simplify_detail.cpp:18`: Constrói o polinômio canônico constante 1.
- `symmath::limit_detail::poly_const` — `src/calculus/limit_detail.cpp:190`: Monta um polinômio canônico constante a partir de um racional.

## 0.874 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.874 — INTERMODULO
- `symmath::detail::exact_sqrt` — `src/internal/sqrt_detail.cpp:31`: Calcula a raiz quadrada exata de um racional, quando existe.
- `symmath::solver_detail::exact_sqrt` — `src/solver/solve_detail.hpp:44`: Calcula a raiz quadrada exata de um racional quando numerador e denominador são quadrados perfeitos.

## 0.873 — mesmo modulo
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.873 — mesmo modulo
- `symmath::LinearSystem::failed` — `include/symmath/linalg/solve.hpp:106`: Indica se o sistema carregado carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.873 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.873 — mesmo modulo
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.873 — mesmo modulo
- `symmath::add_magnitude` — `src/core/integer.cpp:208`: Soma duas magnitudes sem sinal.
- `symmath::mul_magnitude` — `src/core/integer.cpp:251`: Multiplica duas magnitudes sem sinal.

## 0.873 — mesmo modulo
- `symmath::collect` — `include/symmath/algebra/polynomial.hpp:29`: Agrupa os termos de uma expressão pela variável indicada.
- `symmath::collect_powers` — `src/algebra/polynomial.cpp:507`: Agrupa os termos de um polinômio por potência de uma variável.

## 0.873 — mesmo modulo
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.

## 0.873 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.

## 0.873 — mesmo modulo
- `symmath::RewriteTable::with_rule` — `include/symmath/engine/definitions.hpp:110`: Devolve uma tabela nova com uma regra acrescentada sob um símbolo.
- `symmath::RuleSet::with_rule` — `include/symmath/engine/rules.hpp:82`: Devolve um conjunto novo com uma regra acrescentada.

## 0.873 — mesmo modulo
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:82`: Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.873 — mesmo modulo
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:82`: Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.

## 0.873 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:62`: Cria uma coleção de hipóteses vazia.
- `symmath::assumptions` — `include/symmath/core/assumptions.hpp:293`: Cria uma coleção de hipóteses a partir de uma lista de inicialização.

## 0.873 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.872 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.

## 0.872 — mesmo modulo
- `symmath::algebraic_rules` — `include/symmath/engine/rules.hpp:109`: Cria o conjunto padrão de regras algébricas de identidade.
- `symmath::special_function_rules` — `include/symmath/engine/rules.hpp:134`: Cria o conjunto padrão de regras de funções especiais.

## 0.872 — mesmo modulo
- `symmath::flat_ordered_map::rbegin` — `src/internal/canon_flat_map.hpp:147`: Devolve um iterador reverso mutável para o elemento final.
- `symmath::flat_ordered_map::rend` — `src/internal/canon_flat_map.hpp:152`: Devolve um iterador reverso mutável um passo além do primeiro elemento.

## 0.872 — mesmo modulo
- `symmath::positive` — `include/symmath/core/assumptions.hpp:213`: Cria a hipótese de que x é positivo.
- `symmath::nonzero` — `include/symmath/core/assumptions.hpp:218`: Cria a hipótese de que x é não nulo.

## 0.872 — mesmo modulo
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.
- `symmath::ei` — `include/symmath/core/expression.hpp:1111`: Constrói o nó Fn ei sem avaliar.

## 0.872 — mesmo modulo
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.
- `symmath::make_function_parity` — `src/core/assumptions.cpp:196`: Fabrica uma hipótese de paridade para uma função abstrata.

## 0.872 — mesmo modulo
- `symmath::try_map_thread` — `include/symmath/engine/composition.hpp:208`: Aplica uma função nas posições correspondentes de várias listas com canal nomeado.
- `symmath::try_map_list` — `include/symmath/engine/composition.hpp:243`: Aplica uma função a cada elemento de um nó List com canal nomeado.

## 0.872 — mesmo modulo
- `symmath::rat_of` — `src/internal/poly_canon.cpp:1299`: Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
- `symmath::canon_rational_form` — `src/internal/poly_canon.cpp:1348`: Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo.

## 0.872 — mesmo modulo
- `symmath::canon_rational_form` — `src/internal/poly_canon.cpp:1338`: Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
- `symmath::canon_rational_form` — `src/internal/poly_canon.cpp:1348`: Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo.

## 0.872 — mesmo modulo
- `symmath::Matrix::at` — `include/symmath/linalg/matrix.hpp:97`: Lê a entrada na coordenada 1-based.
- `symmath::Matrix::try_at` — `include/symmath/linalg/matrix.hpp:105`: Lê a entrada na coordenada 1-based sem reportar erro.

## 0.872 — INTERMODULO
- `symmath::calc_detail::merge_exp_factors` — `src/algebra/arith_fold.cpp:240`: Funde fatores exponenciais da mesma identidade somando seus expoentes.
- `symmath::exp_arg_add` — `src/internal/exp_rules.cpp:49`: Soma dois expoentes de exponenciais, fundindo termos fatoriais idênticos.

## 0.872 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.871 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.871 — mesmo modulo
- `symmath::complex_conjugate_report` — `include/symmath/algebra/complex.hpp:38`: Relata o conjugado de um valor com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.871 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::canon_poly_sub` — `src/internal/poly_canon.cpp:629`: Subtrai dois polinômios canônicos pela aritmética privada.

## 0.871 — INTERMODULO
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.871 — mesmo modulo
- `symmath::flat_ordered_map::begin` — `src/internal/canon_flat_map.hpp:117`: Devolve um iterador mutável para o primeiro elemento.
- `symmath::flat_ordered_map::rbegin` — `src/internal/canon_flat_map.hpp:147`: Devolve um iterador reverso mutável para o elemento final.

## 0.871 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.871 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.871 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.871 — mesmo modulo
- `symmath::numeric_add` — `include/symmath/core/numeric_facade.hpp:122`: Soma dois valores promovendo para o mundo aproximado quando necessário.
- `symmath::numeric_div` — `include/symmath/core/numeric_facade.hpp:146`: Divide dois valores promovendo para o mundo aproximado quando necessário.

## 0.871 — mesmo modulo
- `symmath::integer` — `include/symmath/core/assumptions.hpp:208`: Cria a hipótese de que n é inteiro.
- `symmath::positive` — `include/symmath/core/assumptions.hpp:213`: Cria a hipótese de que x é positivo.

## 0.871 — mesmo modulo
- `symmath::Limbs::Limbs` — `include/symmath/core/integer.hpp:55`: Copia uma magnitude.
- `symmath::Limbs::operator=` — `include/symmath/core/integer.hpp:66`: Atribui uma cópia de uma magnitude.

## 0.871 — INTERMODULO
- `symmath::split_fraction` — `src/algebra/structural.cpp:212`: Separa uma expressão racional em numerador e denominador canônicos.
- `symmath::split_rational_form` — `src/inequalities/inequality_solve.cpp:413`: Separa uma forma racional em numerador e denominador.

## 0.871 — mesmo modulo
- `symmath::complex_conjugate_report` — `include/symmath/algebra/complex.hpp:38`: Relata o conjugado de um valor com canal estruturado de recusa.
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.

## 0.871 — mesmo modulo
- `symmath::direction_kind_name` — `include/symmath/calculus/limit.hpp:37`: Devolve o literal diagnóstico estável do tipo de direção de limite indicado.
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.

## 0.871 — mesmo modulo
- `symmath::abs` — `include/symmath/core/expression.hpp:1116`: Constrói o nó Fn abs sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.870 — mesmo modulo
- `symmath::piecewise_expand` — `include/symmath/algebra/expand.hpp:83`: Expande Add, Mul e potências de expoente inteiro não negativo literal sobre os casos de um Piecewise.
- `symmath::piecewise_expand_node` — `src/algebra/expand.cpp:476`: Expande recursivamente um nó Piecewise distribuindo Add, Mul e potências inteiras não negativas sobre seus casos.

## 0.870 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.870 — mesmo modulo
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.870 — mesmo modulo
- `symmath::ode_method_name` — `include/symmath/numeric/ode.hpp:49`: Devolve o nome diagnóstico do método de EDO.
- `symmath::numerical_method_name` — `include/symmath/numeric/result.hpp:51`: Devolve o nome diagnóstico do método numérico.

## 0.870 — mesmo modulo
- `symmath::fadd` — `src/numeric/transcendent.cpp:62`: Soma duas frações normalizadas.
- `symmath::fsub` — `src/numeric/transcendent.cpp:70`: Subtrai duas frações normalizadas.

## 0.870 — mesmo modulo
- `symmath::derivative_is_zero` — `src/solver/ode_special.cpp:273`: Indica se uma derivada é provadamente nula, isto é, racional zero.
- `symmath::coefficient_is_provably_zero` — `src/solver/ode_special.cpp:512`: Indica se um coeficiente é provadamente nulo, isto é, simplifica para racional zero.

## 0.870 — mesmo modulo
- `symmath::polynomial_discriminant_report` — `include/symmath/algebra/polynomial.hpp:191`: Relata o discriminante de um polinômio com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.870 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:62`: Cria uma coleção de hipóteses vazia.
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:67`: Cria uma coleção a partir de uma lista de hipóteses.

## 0.870 — mesmo modulo
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.
- `symmath::rational_product` — `src/solver/ode_exact.cpp:146`: Multiplica dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.

## 0.870 — INTERMODULO
- `symmath::has_elementary_fn` — `src/algebra/polynomial.cpp:69`: Testa se uma árvore contém nó de função elementar.
- `symmath::has_fn_node` — `src/internal/ast_args.cpp:195`: Testa se uma expressão contém algum nó de função, em qualquer profundidade.

## 0.870 — INTERMODULO
- `symmath::limit_detail::parse_power` — `src/calculus/limit_detail.cpp:316`: Decompõe uma potência de expoente inteiro em partes canônicas elevando o par da base.
- `symmath::rational_pow` — `src/solver/recurrence.cpp:77`: Eleva uma base racional a um expoente inteiro não negativo por multiplicação canônica iterada.

## 0.870 — mesmo modulo
- `symmath::IntegrationResult::resolved` — `include/symmath/calculus/integrate.hpp:190`: Indica se o resultado de integração contém uma primitiva publicada.
- `symmath::IntegrationResult::unverified` — `include/symmath/calculus/integrate.hpp:200`: Indica se o resultado de integração publica convergência apenas assumida.

## 0.870 — mesmo modulo
- `symmath::IntrusivePtr::get` — `include/symmath/core/expression.hpp:248`: Retorna o ponteiro armazenado.
- `symmath::Expression::node` — `include/symmath/core/expression.hpp:563`: Retorna o ponteiro de nó interno.

## 0.870 — INTERMODULO
- `symmath::RuleSet::empty` — `include/symmath/engine/rules.hpp:98`: Indica se o conjunto de regras está vazio.
- `symmath::SolutionSet::empty` — `include/symmath/solver/solve.hpp:167`: Indica se o conjunto de soluções está vazio.

## 0.870 — mesmo modulo
- `symmath::poly_monomial_content` — `src/internal/poly_canon.cpp:748`: Calcula o maior monômio que divide todo termo de um polinômio.
- `symmath::poly_constant_content` — `src/internal/poly_canon.cpp:808`: Calcula o maior racional que divide todos os coeficientes de um polinômio.

## 0.870 — mesmo modulo
- `symmath::ok` — `include/symmath/core/error.hpp:43`: Testa se um Result contém o valor.
- `symmath::NumericValue::is_machine` — `include/symmath/core/numeric_facade.hpp:93`: Testa se o valor é aproximado.

## 0.870 — mesmo modulo
- `symmath::ResourceLimits::exceeds` — `include/symmath/engine/limits.hpp:52`: Indica se uma contagem de nós excede o teto de nós.
- `symmath::over_node_budget` — `src/engine/rules.cpp:485`: Testa se uma contagem de nós excede o teto de nós das opções.

## 0.870 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::make_function_parity` — `src/core/assumptions.cpp:196`: Fabrica uma hipótese de paridade para uma função abstrata.

## 0.869 — mesmo modulo
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.869 — mesmo modulo
- `symmath::GroebnerResult::ok` — `include/symmath/algebra/groebner.hpp:113`: Indica se o resultado de GroebnerResult corresponde a uma base válida.
- `symmath::GroebnerExpressionResult::ok` — `include/symmath/algebra/groebner.hpp:301`: Indica se o resultado de uma operação elementar de Groebner é válido.

## 0.869 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.

## 0.869 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.869 — mesmo modulo
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.
- `symmath::horizontal_asymptote_case_name` — `include/symmath/calculus/rational_shape.hpp:62`: Devolve o literal diagnóstico estável do caso de assíntota horizontal indicado.

## 0.869 — mesmo modulo
- `symmath::n_sum` — `include/symmath/numeric/sum.hpp:58`: Calcula numericamente a soma do termo sobre o índice dado.
- `symmath::n_product` — `include/symmath/numeric/sum.hpp:69`: Calcula numericamente o produto do fator sobre o índice dado.

## 0.869 — INTERMODULO
- `symmath::DoubleView::fold_rat_int_pow` — `src/algebra/structural.cpp:513`: Eleva uma base racional a expoente inteiro exato.
- `symmath::num_detail::exact_power` — `src/numeric/num_detail.hpp:113`: Calcula potência inteira exata de uma base racional.

## 0.869 — mesmo modulo
- `symmath::canon_poly_sub` — `src/internal/poly_canon.cpp:629`: Subtrai dois polinômios canônicos pela aritmética privada.
- `symmath::canon_rat_sub` — `src/internal/poly_canon.cpp:853`: Subtrai dois racionais pela aritmética canônica única.

## 0.869 — mesmo modulo
- `symmath::canon_poly_sub` — `src/internal/poly_canon.cpp:629`: Subtrai dois polinômios canônicos pela aritmética privada.
- `symmath::detail::rat_sub` — `src/internal/rat_detail.cpp:211`: Subtrai dois racionais pela aritmética canônica única.

## 0.869 — mesmo modulo
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.868 — mesmo modulo
- `symmath::Assumptions::has_nonzero` — `include/symmath/core/assumptions.hpp:126`: Testa se x foi declarado não nulo.
- `symmath::Assumptions::implies_positive` — `include/symmath/core/assumptions.hpp:177`: Testa se x foi declarado positivo, sem inferência além da declaração.

## 0.868 — mesmo modulo
- `symmath::candidate_forms` — `include/symmath/algebra/simplify.hpp:136`: Lista todas as formas candidatas geradas para uma expressão.
- `symmath::already_listed` — `src/algebra/simplify.cpp:538`: Testa se uma candidata já está na lista de formas geradas.

## 0.868 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.868 — INTERMODULO
- `symmath::calc_detail::exact_power` — `src/algebra/arith_fold.cpp:276`: Calcula potência exata de base racional com expoente inteiro ou racional.
- `symmath::fold_rational_power` — `src/engine/rules.cpp:72`: Dobra uma potência racional exata de base e expoente inteiros.

## 0.868 — mesmo modulo
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.868 — INTERMODULO
- `eval_dense_desc` — `src/calculus/integrate.cpp:3191`: Avalia um polinômio denso em ordem decrescente de coeficientes em um ponto racional por Horner.
- `symmath::evaluate_at` — `src/solver/algebraic.cpp:25`: Avalia um polinômio inteiro com coeficientes em ordem ascendente num ponto racional.

## 0.868 — mesmo modulo
- `symmath::number` — `include/symmath/core/expression.hpp:635`: Cria um nó Rational inteiro a partir de um long long.
- `symmath::make_number_node` — `src/core/expression.cpp:385`: Constrói um nó Rational a partir de um long long.

## 0.868 — INTERMODULO
- `symmath::calc_detail::notable_fn_value` — `src/algebra/arith_fold.cpp:292`: Obtém o valor racional exato de uma função em ponto notável.
- `symmath::limit_detail::eval_fn` — `src/calculus/limit_detail.cpp:141`: Avalia uma função de um argumento em alvo racional exato por pontos notáveis exatos.

## 0.868 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.868 — INTERMODULO
- `symmath::ef::negate_poly` — `src/algebra/expand_factor_detail.cpp:122`: Nega todos os coeficientes de um polinômio canônico.
- `symmath::mat03_negated` — `src/linalg/solve.cpp:403`: Negra os coeficientes de um polinômio.

## 0.868 — mesmo modulo
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.868 — mesmo modulo
- `symmath::gaussian_neg` — `include/symmath/core/gaussian_value.hpp:121`: Nega um valor gaussiano.
- `symmath::numeric_neg` — `include/symmath/core/numeric_facade.hpp:153`: Nega um valor.

## 0.867 — mesmo modulo
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.867 — mesmo modulo
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.

## 0.867 — mesmo modulo
- `symmath::GaussianValue::is_zero` — `include/symmath/core/gaussian_value.hpp:88`: Testa se o valor é o zero exato.
- `symmath::NumericValue::is_machine` — `include/symmath/core/numeric_facade.hpp:93`: Testa se o valor é aproximado.

## 0.867 — mesmo modulo
- `symmath::monomial_lcm` — `include/symmath/algebra/groebner.hpp:281`: Calcula o mínimo múltiplo comum de dois monômios dados por vetores de expoentes.
- `symmath::exp_lcm` — `src/algebra/groebner.cpp:294`: Calcula o mínimo múltiplo comum componente a componente de dois vetores de expoentes.

## 0.867 — mesmo modulo
- `symmath::machine_working_digits` — `include/symmath/core/machine_precision.hpp:79`: Retorna os dígitos decimais garantidos pela mantissa.
- `symmath::derive_decimal_digits` — `src/core/machine_precision.cpp:44`: Deriva os dígitos decimais distinguíveis a partir da mantissa.

## 0.867 — mesmo modulo
- `symmath::pv_degree` — `src/algebra/polynomial.cpp:288`: Obtém o grau de um polinômio sobre o corpo K pela maior posição não nula.
- `symmath::rat_deg` — `src/algebra/polynomial.cpp:1001`: Obtém o grau de um polinômio denso racional pela maior posição não nula.

## 0.866 — mesmo modulo
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:70`: Relata a expansão recursiva completa com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.866 — INTERMODULO
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.
- `symmath::rational_product` — `src/solver/ode_exact.cpp:146`: Multiplica dois racionais por aritmética canônica, como fachada fina sobre a aritmética única da casa.

## 0.866 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.

## 0.866 — mesmo modulo
- `symmath::ode_problem_type_name` — `include/symmath/solver/ode_families.hpp:120`: Devolve o literal ASCII canônico de um tipo de problema de EDO.
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.

## 0.866 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.866 — mesmo modulo
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.
- `symmath::is_symbol` — `include/symmath/core/symbol.hpp:18`: Testa se a expressão é um nó Symbol.

## 0.866 — mesmo modulo
- `symmath::make_add` — `include/symmath/core/expression.hpp:660`: Cria um nó Add sobre os termos dados, sem simplificação.
- `symmath::make_mul` — `include/symmath/core/expression.hpp:665`: Cria um nó Mul sobre os fatores dados, sem simplificação.

## 0.866 — mesmo modulo
- `symmath::any` — `include/symmath/engine/patterns.hpp:80`: Cria o padrão curinga que casa qualquer expressão.
- `symmath::except` — `include/symmath/engine/patterns.hpp:149`: Cria um padrão que casa qualquer expressão exceto aquelas que casam com uma exceção.

## 0.866 — mesmo modulo
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.866 — mesmo modulo
- `symmath::transform` — `include/symmath/engine/rules.hpp:218`: Transforma uma expressão com regras e opções padrão.
- `symmath::transform` — `include/symmath/engine/rules.hpp:237`: Transforma uma expressão com regras, opções e hipóteses do chamador.

## 0.866 — mesmo modulo
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.866 — mesmo modulo
- `symmath::Integer::operator<=` — `include/symmath/core/integer.hpp:404`: Testa se a é menor ou igual a b.
- `symmath::Rational::operator<=` — `include/symmath/core/rational_value.hpp:128`: Testa se a é menor ou igual a b por produto cruzado exato.

## 0.865 — mesmo modulo
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.865 — mesmo modulo
- `symmath::algebra_detail::add_terms` — `src/algebra/simplify_detail.cpp:65`: Converte e soma termos como razão de polinômios canônicos.
- `symmath::algebra_detail::rf_from_expr` — `src/algebra/simplify_detail.cpp:290`: Converte uma expressão em razão de polinômios canônicos.

## 0.865 — mesmo modulo
- `symmath::cosh` — `include/symmath/core/expression.hpp:1131`: Constrói o nó Fn cosh sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.865 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.

## 0.865 — mesmo modulo
- `symmath::direction_kind_name` — `include/symmath/calculus/limit.hpp:37`: Devolve o literal diagnóstico estável do tipo de direção de limite indicado.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.865 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.865 — mesmo modulo
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.865 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.865 — mesmo modulo
- `symmath::evaluation_strategy_name` — `include/symmath/engine/definitions.hpp:39`: Devolve o nome textual de uma estratégia de avaliação.
- `symmath::pattern_kind_name` — `include/symmath/engine/patterns.hpp:48`: Devolve o nome textual de uma espécie de padrão.

## 0.865 — mesmo modulo
- `symmath::estimate_footprint` — `include/symmath/core/complexity.hpp:53`: Estima a ocupação em bytes da representação de uma expressão.
- `symmath::identifier_bytes` — `src/core/complexity.cpp:57`: Estima os bytes de um identificador na ocupação.

## 0.864 — mesmo modulo
- `symmath::is_conditional` — `include/symmath/core/expression.hpp:878`: Testa se a expressão é um relacional ou lógico nível expressão.
- `symmath::make_relation` — `src/core/nodes.cpp:206`: Constrói um relacional ou lógico nível expressão.

## 0.864 — mesmo modulo
- `symmath::rat_mul` — `src/internal/poly_canon.cpp:61`: Multiplica dois racionais pela aritmética privada.
- `symmath::rat_div` — `src/internal/poly_canon.cpp:839`: Divide dois racionais pela aritmética privada.

## 0.864 — INTERMODULO
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.864 — INTERMODULO
- `symmath::RuleOutcome::ok` — `include/symmath/inequalities/transformations.hpp:35`: Indica se o resultado de uma regra não é uma falha.
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.

## 0.864 — INTERMODULO
- `symmath::RuleOutcome::ok` — `include/symmath/inequalities/transformations.hpp:35`: Indica se o resultado de uma regra não é uma falha.
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.

## 0.864 — mesmo modulo
- `symmath::NIntegrationResult::converged` — `include/symmath/numeric/integrate.hpp:46`: Verifica se a integração convergiu sem falha tipada.
- `symmath::NSumResult::converged` — `include/symmath/numeric/sum.hpp:46`: Verifica se a soma convergiu sem falha tipada.

## 0.864 — mesmo modulo
- `symmath::combine_sum` — `src/inequalities/analysis.cpp:278`: Combina conservadoramente os sinais dos filhos de uma soma.
- `symmath::combine_product` — `src/inequalities/analysis.cpp:307`: Combina os sinais dos filhos de um produto.

## 0.864 — mesmo modulo
- `symmath::polynomial_resultant_report` — `include/symmath/algebra/polynomial.hpp:177`: Relata a resultante de dois polinômios com canal estruturado de recusa.
- `symmath::polynomial_discriminant_report` — `include/symmath/algebra/polynomial.hpp:191`: Relata o discriminante de um polinômio com canal estruturado de recusa.

## 0.864 — mesmo modulo
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.
- `symmath::is_conditional` — `include/symmath/core/expression.hpp:878`: Testa se a expressão é um relacional ou lógico nível expressão.

## 0.864 — mesmo modulo
- `symmath::ReductionResult::ReductionResult` — `include/symmath/solver/solve.hpp:134`: Constrói um ReductionResult copiando outro.
- `symmath::SolutionSet::SolutionSet` — `include/symmath/solver/solve.hpp:198`: Constrói um SolutionSet copiando outro.

## 0.864 — INTERMODULO
- `symmath::calc_integ::deflate_rational_roots` — `src/calculus/integ_detail.hpp:276`: Extrai todas as raízes racionais de um polinômio denso sobre Q por teorema das raízes racionais e deflação, reportando o cofator residual.
- `symmath::densepoly::scan_rational_roots` — `src/internal/dense_rat_poly.cpp:70`: Varre todas as raízes racionais de um polinômio denso pelo teorema da raiz racional.

## 0.864 — INTERMODULO
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.864 — mesmo modulo
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.
- `symmath::is_inactive` — `include/symmath/core/expression.hpp:820`: Testa se a expressão é um nó Inactive.

## 0.864 — mesmo modulo
- `symmath::Integer::is_negative` — `include/symmath/core/integer.hpp:278`: Testa se o inteiro é negativo.
- `symmath::Rational::is_integer` — `include/symmath/core/rational_value.hpp:101`: Testa se o racional é inteiro.

## 0.864 — INTERMODULO
- `symmath::DoubleView::rational_to_double` — `src/algebra/structural.cpp:438`: Converte um racional em visão double defensiva.
- `symmath::num_detail::rational_to_double` — `src/numeric/num_detail.hpp:106`: Converte um racional em double quando o alcance permite.

## 0.864 — mesmo modulo
- `symmath::ode_class_name` — `include/symmath/solver/ode_exact.hpp:69`: Devolve o literal ASCII canônico de uma classe de EDO.
- `symmath::ode_support_status_name` — `include/symmath/solver/ode_families.hpp:126`: Devolve o literal ASCII canônico de um status de suporte de família de EDO.

## 0.864 — mesmo modulo
- `symmath::canon_rat_add` — `src/internal/poly_canon.cpp:848`: Soma dois racionais pela aritmética canônica única.
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.

## 0.863 — INTERMODULO
- `symmath::length` — `include/symmath/algebra/structural.hpp:64`: Conta as partes diretas da raiz de uma expressão.
- `symmath::ast_arg_count` — `src/internal/ast_args.cpp:14`: Conta os operandos diretos de uma expressão.

## 0.863 — mesmo modulo
- `symmath::canon_polynomial` — `src/internal/poly_canon.cpp:565`: Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo.
- `symmath::canon_rational_form` — `src/internal/poly_canon.cpp:1348`: Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo.

## 0.863 — mesmo modulo
- `symmath::rat_div` — `src/internal/poly_canon.cpp:839`: Divide dois racionais pela aritmética privada.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.863 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.

## 0.863 — mesmo modulo
- `symmath::n_maximize` — `include/symmath/numeric/optimize.hpp:87`: Encontra um máximo local da função objetivo a partir de zero em cada variável.
- `symmath::extremum_via_negation` — `src/numeric/optimize.cpp:240`: Encontra um máximo local minimizando o negativo da função objetivo.

## 0.863 — mesmo modulo
- `symmath::result_from_approximation` — `include/symmath/numeric/result.hpp:129`: Converte uma aproximação genérica no contrato unificado.
- `symmath::bridge_component` — `src/numeric/result.cpp:39`: Converte um componente de aproximação no contrato unificado.

## 0.863 — INTERMODULO
- `symmath::decompose_fraction` — `src/algebra/parity.cpp:26`: Decompõe uma forma já normalizada em numerador e denominador.
- `symmath::split_rational_form` — `src/inequalities/inequality_solve.cpp:413`: Separa uma forma racional em numerador e denominador.

## 0.863 — mesmo modulo
- `symmath::together_report` — `include/symmath/algebra/rational.hpp:71`: Relata a colocação sobre denominador comum com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.863 — mesmo modulo
- `symmath::integer` — `include/symmath/core/assumptions.hpp:208`: Cria a hipótese de que n é inteiro.
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.

## 0.863 — INTERMODULO
- `symmath::calc_detail::pi_angle` — `src/algebra/arith_fold.cpp:305`: Lê o coeficiente de um ângulo na forma c·π.
- `symmath::angle_coefficient` — `src/inequalities/analysis.cpp:47`: Extrai o coeficiente racional c de um argumento da forma c·π.

## 0.863 — INTERMODULO
- `symmath::calc_integ::coeff_is_zero` — `src/calculus/integ_detail.cpp:756`: Indica se um coeficiente paramétrico é o racional zero.
- `symmath::coefficient_is_provably_zero` — `src/solver/ode_special.cpp:512`: Indica se um coeficiente é provadamente nulo, isto é, simplifica para racional zero.

## 0.863 — mesmo modulo
- `symmath::expand_all_report` — `include/symmath/algebra/expand.hpp:75`: Relata a expansão recursiva completa sob hipóteses com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.863 — mesmo modulo
- `symmath::Head::Head` — `include/symmath/core/head.hpp:24`: Cria um cabeçalho estrutural padrão.
- `symmath::Head::structural` — `include/symmath/core/head.hpp:30`: Cria um cabeçalho estrutural a partir de um tipo de nó.

## 0.863 — mesmo modulo
- `symmath::ode_class_name` — `include/symmath/solver/ode_exact.hpp:69`: Devolve o literal ASCII canônico de uma classe de EDO.
- `symmath::ode_classification_reason_name` — `include/symmath/solver/ode_exact.hpp:142`: Devolve o literal ASCII canônico de um motivo de classificação de EDO por equação.

## 0.863 — INTERMODULO
- `symmath::limit_detail::leading_coefficient` — `src/calculus/limit_detail.cpp:389`: Lê o coeficiente do termo de grau dado de um polinômio canônico na variável indicada.
- `symmath::sld05_accumulate` — `src/solver/solve.cpp:2077`: Acumula um coeficiente racional em um polinômio canônico na chave dada, somando à entrada existente.

## 0.863 — mesmo modulo
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.863 — mesmo modulo
- `symmath::sech` — `include/symmath/core/expression.hpp:1185`: Constrói sech(x) como açúcar estrutural pow(cosh(x), -1).
- `symmath::csch` — `include/symmath/core/expression.hpp:1191`: Constrói csch(x) como açúcar estrutural pow(sinh(x), -1).

## 0.862 — mesmo modulo
- `symmath::LinearSolution::failed` — `include/symmath/linalg/solve.hpp:70`: Indica se a solução carrega uma falha nomeada.
- `symmath::DetResult::failed` — `include/symmath/linalg/solve.hpp:180`: Indica se o resultado de determinante carrega uma falha nomeada.

## 0.862 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.862 — INTERMODULO
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.
- `symmath::solver_detail::rs` — `src/solver/cardano_detail.cpp:30`: Subtrai dois racionais por aritmética canônica.

## 0.862 — INTERMODULO
- `symmath::rational_minus_one` — `src/calculus/diff_detail.cpp:31`: Subtrai 1 de um racional exato usando a aritmética canônica compartilhada.
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.

## 0.862 — mesmo modulo
- `symmath::real` — `include/symmath/core/assumptions.hpp:203`: Cria a hipótese de que x é real.
- `symmath::nonzero` — `include/symmath/core/assumptions.hpp:218`: Cria a hipótese de que x é não nulo.

## 0.862 — mesmo modulo
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.862 — INTERMODULO
- `symmath::Assumptions::has_even` — `include/symmath/core/assumptions.hpp:132`: Testa se f foi declarado par por identidade de função abstrata.
- `symmath::internal::covered_kind` — `src/internal/fn_catalog.cpp:84`: Testa se um tipo de função pertence à superfície de identidades.

## 0.862 — INTERMODULO
- `symmath::apart` — `include/symmath/algebra/rational.hpp:27`: Decompõe uma expressão racional em frações parciais.
- `symmath::lu_decompose` — `src/linalg/solve.cpp:131`: Decompõe uma matriz racional em LU com pivoteamento parcial.

## 0.862 — INTERMODULO
- `symmath::full_simplify` — `include/symmath/algebra/simplify.hpp:111`: Simplifica uma expressão em escopo estendido.
- `symmath::ineq_mentions` — `src/inequalities/inequality_solve.cpp:75`: Indica se uma expressão menciona um símbolo específico.

## 0.862 — mesmo modulo
- `symmath::is_derivative` — `include/symmath/core/expression.hpp:921`: Testa se a expressão é um nó Derivative.
- `symmath::is_symbol` — `include/symmath/core/symbol.hpp:18`: Testa se a expressão é um nó Symbol.

## 0.862 — mesmo modulo
- `symmath::ode_method_name` — `include/symmath/numeric/ode.hpp:49`: Devolve o nome diagnóstico do método de EDO.
- `symmath::ode_advanced_face_name` — `include/symmath/numeric/ode_advanced.hpp:56`: Devolve o nome diagnóstico da face avançada de EDO.

## 0.862 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.

## 0.861 — mesmo modulo
- `symmath::integer` — `include/symmath/core/assumptions.hpp:208`: Cria a hipótese de que n é inteiro.
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.

## 0.861 — mesmo modulo
- `symmath::cond_less` — `include/symmath/core/expression.hpp:839`: Cria o relacional nível expressão <.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.861 — mesmo modulo
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.861 — INTERMODULO
- `symmath::gaussian_mul` — `include/symmath/core/gaussian_value.hpp:142`: Multiplica dois valores gaussianos.
- `symmath::gauss_mul` — `src/internal/gauss_detail.cpp:49`: Multiplica dois pares gaussianos em Q(i).

## 0.861 — mesmo modulo
- `symmath::num_detail::eval_node` — `src/numeric/num_detail.cpp:790`: Avalia exatamente um nó da árvore em var=ponto por recursão.
- `symmath::num_detail::sample_node` — `src/numeric/num_detail.cpp:890`: Amostra um nó da árvore em var=ponto por recursão, com bindings opcionais.

## 0.861 — mesmo modulo
- `symmath::integer` — `include/symmath/core/assumptions.hpp:208`: Cria a hipótese de que n é inteiro.
- `symmath::function_of` — `include/symmath/core/assumptions.hpp:269`: Cria a hipótese de que f é função da variável indicada.

## 0.861 — mesmo modulo
- `symmath::tan` — `include/symmath/core/expression.hpp:1080`: Constrói o nó Fn tan sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.861 — mesmo modulo
- `symmath::Integer::is_zero` — `include/symmath/core/integer.hpp:273`: Testa se o inteiro é zero.
- `symmath::Integer::is_negative` — `include/symmath/core/integer.hpp:278`: Testa se o inteiro é negativo.

## 0.861 — mesmo modulo
- `symmath::cond_geq` — `include/symmath/core/expression.hpp:851`: Cria o relacional nível expressão >=.
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.

## 0.861 — mesmo modulo
- `symmath::Assumptions::has_integer` — `include/symmath/core/assumptions.hpp:108`: Testa se n foi declarado inteiro.
- `symmath::Assumptions::implies_positive` — `include/symmath/core/assumptions.hpp:177`: Testa se x foi declarado positivo, sem inferência além da declaração.

## 0.861 — mesmo modulo
- `symmath::exponent` — `include/symmath/algebra/polynomial.hpp:118`: Obtém o expoente máximo de uma variável na expressão.
- `symmath::exponent_of_variable` — `src/algebra/polynomial.cpp:157`: Obtém o expoente de uma variável em um monômio.

## 0.861 — mesmo modulo
- `symmath::NumericValue::is_exact` — `include/symmath/core/numeric_facade.hpp:98`: Testa se o valor é exato.
- `symmath::Numeric::is_zero` — `include/symmath/core/numeric_value.hpp:51`: Testa se o valor é zero.

## 0.860 — mesmo modulo
- `symmath::ode_solution_method_name` — `include/symmath/solver/ode_families.hpp:114`: Devolve o literal ASCII canônico de um método de solução simbólica de EDO.
- `symmath::ode_support_status_name` — `include/symmath/solver/ode_families.hpp:126`: Devolve o literal ASCII canônico de um status de suporte de família de EDO.

## 0.860 — mesmo modulo
- `symmath::fadd` — `src/numeric/transcendent.cpp:62`: Soma duas frações normalizadas.
- `symmath::fmul` — `src/numeric/transcendent.cpp:78`: Multiplica duas frações normalizadas.

## 0.860 — mesmo modulo
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.
- `symmath::full_simplify_report` — `include/symmath/algebra/simplify.hpp:182`: Relata a simplificação em escopo estendido com canal estruturado de recusa.

## 0.860 — mesmo modulo
- `symmath::Integer::operator-` — `include/symmath/core/integer.hpp:310`: Retorna o oposto do inteiro.
- `symmath::Integer::abs` — `include/symmath/core/integer.hpp:357`: Retorna o valor absoluto do inteiro.

## 0.860 — mesmo modulo
- `symmath::GaussianValue::~GaussianValue` — `include/symmath/core/gaussian_value.hpp:41`: Destrói o valor gaussiano.
- `symmath::gaussian_neg` — `include/symmath/core/gaussian_value.hpp:121`: Nega um valor gaussiano.

## 0.860 — INTERMODULO
- `symmath::calc_detail::free_of` — `src/algebra/arith_fold.cpp:758`: Testa se um símbolo não aparece livre em uma expressão.
- `symmath::mentions_symbol` — `src/internal/ast_args.cpp:173`: Testa se uma expressão contém o símbolo indicado em qualquer profundidade.

## 0.860 — mesmo modulo
- `symmath::Expression::operatorbool` — `include/symmath/core/expression.hpp:488`: Testa se a expressão não é nula.
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.

## 0.860 — mesmo modulo
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.

## 0.860 — mesmo modulo
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.
- `symmath::together_report` — `include/symmath/algebra/rational.hpp:71`: Relata a colocação sobre denominador comum com canal estruturado de recusa.

## 0.860 — INTERMODULO
- `symmath::detail::eliminate_column` — `src/internal/rat_detail.cpp:33`: Zera a coluna-pivô em todas as demais linhas usando a linha fonte já normalizada.
- `symmath::sld05_clear_row` — `src/linalg/solve.cpp:560`: Zera a coluna-pivô da linha-alvo usando a linha-pivô normalizada.

## 0.860 — mesmo modulo
- `symmath::is_unit_power_of` — `src/solver/ode_exact.cpp:1477`: Indica se um termo é uma potência ao quadrado de uma função trigonométrica da família dada, extraindo seu ângulo.
- `symmath::solver_detail::trig_term_coefficient` — `src/solver/trig_solve.cpp:69`: Lê o coeficiente racional de um termo trigonométrico de uma família dada, extraindo o argumento da função única presente.

## 0.859 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::is_inactive` — `include/symmath/core/expression.hpp:820`: Testa se a expressão é um nó Inactive.

## 0.859 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.859 — mesmo modulo
- `symmath::Expression::operatorbool` — `include/symmath/core/expression.hpp:488`: Testa se a expressão não é nula.
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.

## 0.859 — mesmo modulo
- `symmath::cond_equal` — `include/symmath/core/expression.hpp:827`: Cria o relacional nível expressão ==.
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.

## 0.859 — mesmo modulo
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.
- `symmath::convergence_verdict_name` — `include/symmath/calculus/sum_product.hpp:255`: Devolve o literal diagnóstico estável do veredito de convergência indicado.

## 0.859 — mesmo modulo
- `symmath::RewriteTable::RewriteTable` — `include/symmath/engine/definitions.hpp:102`: Cria uma tabela de definições vazia.
- `symmath::RewriteTable::empty` — `include/symmath/engine/definitions.hpp:123`: Indica se a tabela de definições está vazia.

## 0.859 — mesmo modulo
- `symmath::solver_detail::ferrari_from_resolvent_root` — `src/solver/cardano_detail.cpp:531`: Calcula as quatro raízes de uma quártica depressada a partir de uma raiz quadrada racional s da resolvente, fatorando em duas quadráticas racionais.
- `symmath::quartic_stuck_set` — `src/solver/solve.cpp:296`: Calcula as raízes de um resíduo quártico: bicadráticas por radicais aninhados, Ferrari com resolvente racional quadrada ou fatoração explícita em duas quadráticas inteiras.

## 0.859 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.859 — mesmo modulo
- `symmath::rat_neg` — `src/internal/poly_canon.cpp:48`: Nega um racional pela aritmética privada.
- `symmath::rat_mul` — `src/internal/poly_canon.cpp:61`: Multiplica dois racionais pela aritmética privada.

## 0.859 — mesmo modulo
- `symmath::evaluation_strategy_name` — `include/symmath/engine/definitions.hpp:39`: Devolve o nome textual de uma estratégia de avaliação.
- `symmath::operation_name` — `include/symmath/engine/status.hpp:139`: Devolve o nome textual de uma operação do catálogo.

## 0.859 — mesmo modulo
- `symmath::RuleResult::not_applicable` — `include/symmath/engine/rules.hpp:42`: Cria um resultado indicando que a regra não se aplicou.
- `symmath::RuleResult::produced` — `include/symmath/engine/rules.hpp:48`: Cria um resultado indicando que a regra produziu uma forma.

## 0.859 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.859 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.

## 0.859 — mesmo modulo
- `symmath::flat_ordered_map::operator=` — `src/internal/canon_flat_map.hpp:78`: Atribui o conteúdo de outro mapa ordenado a este.
- `symmath::flat_ordered_map::~flat_ordered_map` — `src/internal/canon_flat_map.hpp:86`: Destroi o mapa ordenado.

## 0.858 — mesmo modulo
- `symmath::GroebnerResult::ok` — `include/symmath/algebra/groebner.hpp:113`: Indica se o resultado de GroebnerResult corresponde a uma base válida.
- `symmath::GroebnerReductionResult::ok` — `include/symmath/algebra/groebner.hpp:143`: Indica se o resultado de redução de Groebner corresponde a um resto válido.

## 0.858 — mesmo modulo
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.
- `symmath::injective` — `include/symmath/core/assumptions.hpp:244`: Cria a hipótese de injetividade de f em um domínio.

## 0.858 — mesmo modulo
- `symmath::attributes` — `include/symmath/core/attributes.hpp:97`: Cria um SymbolAttributes a partir de uma lista de inicialização.
- `symmath::add` — `include/symmath/core/expression.hpp:941`: Cria um nó Add a partir de uma lista de inicialização.

## 0.858 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::canon_rat_div` — `src/internal/poly_canon.cpp:871`: Divide dois racionais pela aritmética canônica única.

## 0.858 — mesmo modulo
- `symmath::sign_name` — `include/symmath/inequalities/analysis.hpp:28`: Retorna o nome ASCII canônico de um sinal.
- `symmath::relation_verdict_name` — `include/symmath/inequalities/analysis.hpp:60`: Retorna o nome ASCII canônico de um veredicto de relação.

## 0.858 — mesmo modulo
- `symmath::Expression::operatorbool` — `include/symmath/core/expression.hpp:488`: Testa se a expressão não é nula.
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.

## 0.858 — mesmo modulo
- `symmath::RationalInterval::is_point` — `include/symmath/core/interval.hpp:60`: Testa se o intervalo é um ponto.
- `symmath::RationalInterval::contains` — `include/symmath/core/interval.hpp:132`: Testa se um ponto pertence ao intervalo, limites inclusos.

## 0.858 — mesmo modulo
- `symmath::ef::negate_poly` — `src/algebra/expand_factor_detail.cpp:122`: Nega todos os coeficientes de um polinômio canônico.
- `symmath::algebra_detail::atom_keys_of` — `src/algebra/simplify_detail.cpp:258`: Lista os átomos distintos de um polinômio canônico.

## 0.858 — mesmo modulo
- `symmath::GroebnerReductionResult::ok` — `include/symmath/algebra/groebner.hpp:143`: Indica se o resultado de redução de Groebner corresponde a um resto válido.
- `symmath::GroebnerVerificationResult::valid` — `include/symmath/algebra/groebner.hpp:362`: Indica se o veredito de verificação de base de Groebner é de validade.

## 0.858 — INTERMODULO
- `symmath::simplify` — `include/symmath/algebra/simplify.hpp:95`: Simplifica uma expressão sob hipóteses.
- `symmath::sign_of` — `include/symmath/inequalities/analysis.hpp:46`: Classifica o sinal de uma expressão sob hipóteses declaradas.

## 0.858 — mesmo modulo
- `symmath::rat_neg` — `src/internal/poly_canon.cpp:48`: Nega um racional pela aritmética privada.
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.

## 0.858 — mesmo modulo
- `symmath::mat03_identity_proven` — `src/linalg/solve.cpp:467`: Prova que A·B = I entrada a entrada como função racional.
- `symmath::sld05_solution_proven` — `src/linalg/solve.cpp:745`: Prova que A·x − b == 0 entrada a entrada como função racional.

## 0.858 — mesmo modulo
- `symmath::cond_greater` — `include/symmath/core/expression.hpp:845`: Cria o relacional nível expressão >.
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.

## 0.858 — mesmo modulo
- `symmath::num_detail::sample_fn` — `src/numeric/num_detail.cpp:853`: Amostra um nó Fn com bindings opcionais.
- `symmath::num_detail::sample_pow` — `src/numeric/num_detail.cpp:876`: Amostra um nó Pow com bindings opcionais.

## 0.858 — mesmo modulo
- `symmath::polynomial_rules` — `include/symmath/engine/rules.hpp:114`: Cria o conjunto padrão de regras polinomiais.
- `symmath::rational_rules` — `include/symmath/engine/rules.hpp:119`: Cria o conjunto padrão de regras racionais.

## 0.858 — mesmo modulo
- `symmath::monic_poly` — `src/algebra/groebner.cpp:397`: Normaliza um polinômio interno dividindo todos os coeficientes pelo líder.
- `symmath::pv_leading_is_rational` — `src/algebra/polynomial.cpp:427`: Testa se o coeficiente líder de um polinômio sobre K é racional não nulo.

## 0.858 — mesmo modulo
- `symmath::pi_half` — `src/internal/conditional_rules.cpp:99`: Constrói o valor π/2 na forma canônica da casa.
- `symmath::pi_scaled` — `src/internal/special_values.cpp:497`: Constrói o múltiplo (num/den)·π na forma canônica da casa.

## 0.858 — mesmo modulo
- `symmath::kf_zero` — `src/algebra/polynomial.cpp:196`: Constrói a fração de coeficiente K nula.
- `symmath::kf_is_zero` — `src/algebra/polynomial.cpp:205`: Testa se uma fração de coeficiente K é nula.

## 0.858 — mesmo modulo
- `symmath::algebraic_refusal_name` — `include/symmath/solver/algebraic.hpp:35`: Devolve o literal ASCII canônico de uma causa de recusa ao reconhecer um número algébrico.
- `symmath::root_isolation_refusal_name` — `include/symmath/solver/root_isolation.hpp:51`: Devolve o literal ASCII canônico de uma causa de recusa do isolamento de raízes reais.

## 0.858 — mesmo modulo
- `symmath::extended_sum_value` — `src/internal/ast_args.cpp:117`: Decide se uma soma de termos já dobrados é um infinito real estendido.
- `symmath::extended_product_value` — `src/internal/ast_args.cpp:137`: Decide se um produto de fatores já dobrados é um infinito real estendido.

## 0.857 — mesmo modulo
- `symmath::infeasible_result` — `src/linalg/linear_programming.cpp:386`: Cria um LpResult de status Infeasible.
- `symmath::unbounded_result` — `src/linalg/linear_programming.cpp:396`: Cria um LpResult de status Unbounded.

## 0.857 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:62`: Cria uma coleção de hipóteses vazia.
- `symmath::even` — `include/symmath/core/assumptions.hpp:224`: Cria a hipótese de paridade par para uma função abstrata.

## 0.857 — mesmo modulo
- `symmath::cond_or` — `include/symmath/core/expression.hpp:867`: Cria o relacional lógico nível expressão or.
- `symmath::is_conditional` — `include/symmath/core/expression.hpp:878`: Testa se a expressão é um relacional ou lógico nível expressão.

## 0.857 — mesmo modulo
- `symmath::Integer::gcd` — `include/symmath/core/integer.hpp:370`: Calcula o máximo divisor comum dos valores absolutos.
- `symmath::igcd` — `include/symmath/core/rational_value.hpp:163`: Calcula o máximo divisor comum de dois inteiros.

## 0.857 — mesmo modulo
- `symmath::cos` — `include/symmath/core/expression.hpp:1075`: Constrói o nó Fn cos sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.857 — mesmo modulo
- `symmath::AlgebraicNumber::algebraic_from_expression` — `include/symmath/solver/algebraic.hpp:83`: Declaração de amizade do fabricante de AlgebraicNumber dentro da classe, permitindo-lhe escrever os campos do testemunho bem-formado.
- `symmath::AlgebraicNumber::algebraic_compare` — `include/symmath/solver/algebraic.hpp:89`: Declaração de amizade do comparador de AlgebraicNumber dentro da classe, permitindo-lhe acessar o testemunho para comparação e refinamento.

## 0.857 — INTERMODULO
- `symmath::algebra_detail::degree_in` — `src/algebra/simplify_detail.cpp:154`: Obtém o expoente de um átomo em um monômio.
- `symmath::mono_single` — `src/internal/poly_canon.cpp:251`: Constrói um monômio de um único átomo com expoente 1.

## 0.857 — mesmo modulo
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.
- `symmath::horizontal_asymptote_case_name` — `include/symmath/calculus/rational_shape.hpp:62`: Devolve o literal diagnóstico estável do caso de assíntota horizontal indicado.

## 0.857 — mesmo modulo
- `symmath::GaussianValue::~GaussianValue` — `include/symmath/core/gaussian_value.hpp:41`: Destrói o valor gaussiano.
- `symmath::GaussianValue::GaussianValue` — `include/symmath/core/gaussian_value.hpp:46`: Copia um valor gaussiano.

## 0.857 — mesmo modulo
- `symmath::ratz_add` — `src/internal/rat_z.cpp:58`: Soma duas frações canônicas por produto cruzado.
- `symmath::rational_difference_zero` — `src/internal/rat_z.cpp:274`: Testa se duas frações canônicas representam o mesmo valor, por produto cruzado.

## 0.857 — mesmo modulo
- `symmath::init_kernel` — `src/numeric/integrate.cpp:320`: Inicializa o kernel de Simpson adaptativo sobre [lo, hi].
- `symmath::LadderStep::integrate_kernel` — `src/numeric/integrate.cpp:473`: Integra por Simpson adaptativo sobre [lo, hi].

## 0.857 — mesmo modulo
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.
- `symmath::is_inactive` — `include/symmath/core/expression.hpp:820`: Testa se a expressão é um nó Inactive.

## 0.857 — mesmo modulo
- `symmath::try_map_list` — `include/symmath/engine/composition.hpp:243`: Aplica uma função a cada elemento de um nó List com canal nomeado.
- `symmath::try_apply_fn` — `include/symmath/engine/composition.hpp:272`: Aplica um termo funcional a uma lista com canal nomeado de recusa.

## 0.857 — mesmo modulo
- `symmath::Matrix::at` — `include/symmath/linalg/matrix.hpp:97`: Lê a entrada na coordenada 1-based.
- `symmath::entry_or_null` — `src/linalg/matrix.cpp:72`: Lê uma entrada por coordenadas 1-based.

## 0.857 — mesmo modulo
- `symmath::points_up` — `src/inequalities/transformations.cpp:58`: Indica se uma relação aponta para cima.
- `symmath::points_down` — `src/inequalities/transformations.cpp:66`: Indica se uma relação aponta para baixo.

## 0.857 — mesmo modulo
- `symmath::cond_not_equal` — `include/symmath/core/expression.hpp:833`: Cria o relacional nível expressão !=.
- `symmath::cond_and` — `include/symmath/core/expression.hpp:862`: Cria o relacional lógico nível expressão and.

## 0.857 — mesmo modulo
- `symmath::OptimizationResult::converged` — `include/symmath/numeric/optimize.hpp:43`: Verifica se a otimização convergiu sem falha tipada.
- `symmath::NSumResult::converged` — `include/symmath/numeric/sum.hpp:46`: Verifica se a soma convergiu sem falha tipada.

## 0.857 — mesmo modulo
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.
- `symmath::injective` — `include/symmath/core/assumptions.hpp:244`: Cria a hipótese de injetividade de f em um domínio.

## 0.857 — mesmo modulo
- `symmath::ef::negate_poly` — `src/algebra/expand_factor_detail.cpp:122`: Nega todos os coeficientes de um polinômio canônico.
- `symmath::ef::to_dense` — `src/algebra/expand_factor_detail.cpp:217`: Projeta um polinômio canônico univariado em vetor denso de coeficientes.

## 0.857 — mesmo modulo
- `symmath::pv_split` — `src/algebra/polynomial.cpp:301`: Converte um polinômio canônico em polinômio sobre o corpo K na variável principal.
- `symmath::algebra_detail::rf_from_expr` — `src/algebra/simplify_detail.cpp:290`: Converte uma expressão em razão de polinômios canônicos.

## 0.857 — INTERMODULO
- `symmath::algebra_detail::is_negative_integer_power` — `src/algebra/simplify_detail.cpp:118`: Testa se uma expressão é uma potência com expoente inteiro negativo.
- `symmath::mentions` — `src/internal/ast_args.cpp:161`: Testa se uma expressão contém o alvo em qualquer profundidade.

## 0.856 — mesmo modulo
- `symmath::ode_problem_type_name` — `include/symmath/solver/ode_families.hpp:120`: Devolve o literal ASCII canônico de um tipo de problema de EDO.
- `symmath::ode_support_status_name` — `include/symmath/solver/ode_families.hpp:126`: Devolve o literal ASCII canônico de um status de suporte de família de EDO.

## 0.856 — mesmo modulo
- `symmath::collect_report` — `include/symmath/algebra/polynomial.hpp:45`: Relata a coleta de termos por uma variável com canal estruturado de recusa.
- `symmath::apart_report` — `include/symmath/algebra/rational.hpp:76`: Relata a decomposição em frações parciais com canal estruturado de recusa.

## 0.856 — mesmo modulo
- `symmath::Expression::is_null` — `include/symmath/core/expression.hpp:483`: Testa se a expressão é nula.
- `symmath::is_symbol` — `include/symmath/core/symbol.hpp:18`: Testa se a expressão é um nó Symbol.

## 0.856 — mesmo modulo
- `symmath::solver_detail::trig_term_coefficient` — `src/solver/trig_solve.cpp:69`: Lê o coeficiente racional de um termo trigonométrico de uma família dada, extraindo o argumento da função única presente.
- `symmath::solver_detail::gated_family` — `src/solver/trig_solve.cpp:205`: Publica uma família trigonométrica com geradores e condição de integralidade do parâmetro, marcando completude quando o valor é racional concreto e ramo limitado caso contrário.

## 0.856 — mesmo modulo
- `symmath::is_held` — `include/symmath/core/expression.hpp:720`: Testa se a expressão é um nó Hold.
- `symmath::is_symbol` — `include/symmath/core/symbol.hpp:18`: Testa se a expressão é um nó Symbol.

## 0.856 — mesmo modulo
- `symmath::GaussianValue::is_zero` — `include/symmath/core/gaussian_value.hpp:88`: Testa se o valor é o zero exato.
- `symmath::Numeric::is_finite` — `include/symmath/core/numeric_value.hpp:56`: Testa se o valor é finito.

## 0.856 — mesmo modulo
- `symmath::polynomial_quotient` — `include/symmath/algebra/polynomial.hpp:134`: Calcula o quociente da divisão polinomial sobre Q[v].
- `symmath::polynomial_gcd` — `include/symmath/algebra/polynomial.hpp:151`: Calcula o MDC polinomial de dois polinômios sobre Q[v].

## 0.856 — mesmo modulo
- `symmath::calc_integ::node_collect_poles` — `src/calculus/integ_detail.cpp:1469`: Coleta polos genuínos de um nó no intervalo fechado, separando polos de borda de polos interiores com multiplicidade total.
- `symmath::calc_integ::audit_poles` — `src/calculus/integ_detail.hpp:175`: Audita singularidades genuínas de um integrando no intervalo fechado, separando polos de borda e polos interiores com multiplicidade total.

## 0.856 — mesmo modulo
- `symmath::integration_status_name` — `include/symmath/calculus/integrate.hpp:79`: Devolve o literal diagnóstico estável do status de integração indicado.
- `symmath::convergence_test_name` — `include/symmath/calculus/sum_product.hpp:261`: Devolve o literal diagnóstico estável do teste de convergência indicado.

## 0.856 — mesmo modulo
- `symmath::cond_leq` — `include/symmath/core/expression.hpp:857`: Cria o relacional nível expressão <=.
- `symmath::cond_not` — `include/symmath/core/expression.hpp:872`: Cria o relacional lógico nível expressão not.

## 0.856 — mesmo modulo
- `symmath::AlgebraicNumber::equals` — `include/symmath/solver/algebraic.hpp:76`: Compara dois números algébricos por igualdade exata estrutural, exigindo mesmo polinômio mínimo e mesmo testemunho de isolamento.
- `symmath::algebraic_numbers_equal` — `include/symmath/solver/algebraic.hpp:149`: Indica se dois números algébricos representam exatamente o mesmo número, por igualdade estrutural de polinômio mínimo e testemunho.

## 0.856 — INTERMODULO
- `symmath::rational_integer_power` — `src/internal/special_values.cpp:310`: Eleva uma base racional a um expoente inteiro pequeno.
- `symmath::num_detail::exact_power` — `src/numeric/num_detail.hpp:113`: Calcula potência inteira exata de uma base racional.

## 0.856 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.

## 0.856 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.856 — mesmo modulo
- `symmath::recurrence_verdict_name` — `include/symmath/solver/recurrence.hpp:69`: Devolve o literal ASCII canônico do veredito de uma recorrência linear.
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.

## 0.855 — mesmo modulo
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.
- `symmath::arccos` — `include/symmath/core/expression.hpp:1146`: Constrói o nó Fn arccos sem avaliar.

## 0.855 — mesmo modulo
- `symmath::RuleSet::RuleSet` — `include/symmath/engine/rules.hpp:69`: Cria um conjunto de regras vazio.
- `symmath::RuleSet::empty` — `include/symmath/engine/rules.hpp:98`: Indica se o conjunto de regras está vazio.

## 0.855 — mesmo modulo
- `symmath::LUFactors::failed` — `include/symmath/linalg/solve.hpp:83`: Indica se a fatoração carrega uma falha nomeada.
- `symmath::InverseResult::failed` — `include/symmath/linalg/solve.hpp:163`: Indica se o resultado de inversa carrega uma falha nomeada.

## 0.855 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `symmath::real_root_completeness_name` — `include/symmath/calculus/rational_shape.hpp:82`: Devolve o literal diagnóstico estável da completude de enumeração de raízes reais indicada.

## 0.855 — INTERMODULO
- `rat_diff` — `src/calculus/integrate.cpp:3181`: Subtrai dois racionais exatos pela aritmética canônica compartilhada.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.855 — mesmo modulo
- `symmath::RationalInterval::disjoint` — `include/symmath/core/interval.hpp:114`: Testa se os intervalos são disjuntos.
- `symmath::RationalInterval::overlaps` — `include/symmath/core/interval.hpp:120`: Testa se os intervalos se sobrepõem.

## 0.855 — INTERMODULO
- `symmath::SymbolAttributes::with` — `include/symmath/core/attributes.hpp:64`: Retorna um novo conjunto com o atributo acrescentado.
- `symmath::RuleSet::with_rule` — `include/symmath/engine/rules.hpp:82`: Devolve um conjunto novo com uma regra acrescentada.

## 0.855 — mesmo modulo
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.
- `symmath::is_root_object` — `include/symmath/core/expression.hpp:891`: Testa se a expressão é um nó RootOf.

## 0.855 — INTERMODULO
- `symmath::even_exponent_at_least_two` — `src/algebra/trigonometric.cpp:147`: Obtém um expoente inteiro par maior ou igual a dois de um nó Pow.
- `symmath::num_detail::eval_pow_exact` — `src/numeric/num_detail.cpp:775`: Avalia exatamente um nó Pow com expoente inteiro.

## 0.855 — mesmo modulo
- `symmath::GroebnerExpressionResult::ok` — `include/symmath/algebra/groebner.hpp:301`: Indica se o resultado de uma operação elementar de Groebner é válido.
- `symmath::validate_domain` — `src/algebra/groebner.cpp:877`: Valida o domínio de coeficientes de um cálculo de Groebner.

## 0.855 — mesmo modulo
- `symmath::map_list` — `include/symmath/engine/composition.hpp:232`: Aplica uma função a cada elemento de um nó List.
- `symmath::map_term` — `include/symmath/engine/composition.hpp:253`: Aplica um termo funcional simbólico a cada elemento de um nó List.

## 0.855 — mesmo modulo
- `symmath::Assumptions::Assumptions` — `include/symmath/core/assumptions.hpp:62`: Cria uma coleção de hipóteses vazia.
- `symmath::odd` — `include/symmath/core/assumptions.hpp:230`: Cria a hipótese de paridade ímpar para uma função abstrata.

## 0.855 — mesmo modulo
- `symmath::ef::rr` — `src/algebra/expand_factor_detail.cpp:92`: Constrói um Rational a partir de um inteiro.
- `symmath::Coeff::qq` — `src/algebra/groebner.cpp:34`: Constrói um coeficiente sobre os racionais a partir de um Rational.

## 0.854 — mesmo modulo
- `symmath::Numeric::is_zero` — `include/symmath/core/numeric_value.hpp:51`: Testa se o valor é zero.
- `symmath::Numeric::is_finite` — `include/symmath/core/numeric_value.hpp:56`: Testa se o valor é finito.

## 0.854 — mesmo modulo
- `symmath::limit_detail::parts_of` — `src/calculus/limit_detail.cpp:230`: Decompõe uma expressão atômica racional ou a própria variável em partes numerador/denominador canônicas.
- `symmath::limit_detail::parse_expr` — `src/calculus/limit_detail.cpp:336`: Decompõe uma expressão em partes numerador/denominador canônicas despachando por soma, produto, potência ou átomo.

## 0.854 — mesmo modulo
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.
- `symmath::sign` — `include/symmath/core/expression.hpp:1166`: Constrói o nó Fn sign sem avaliar.

## 0.854 — mesmo modulo
- `symmath::solver_detail::exact_cbrt` — `src/solver/cardano_detail.cpp:101`: Calcula a raiz cúbica exata de um racional quando numerador e denominador são cubos perfeitos.
- `symmath::solver_detail::cube_root_expr` — `src/solver/cardano_detail.cpp:118`: Constrói a raiz cúbica de uma expressão como numeral exato quando o valor é um cubo racional perfeito, e como potência de expoente 1/3 caso contrário.

## 0.854 — mesmo modulo
- `symmath::solver_detail::scaled_constant_local` — `src/solver/cardano_detail.cpp:209`: Escala o termo constante de um polinômio racional para um inteiro, usando o mmc dos denominadores como escala comum.
- `symmath::solver_detail::scale_quartic_to_integers` — `src/solver/cardano_detail.cpp:589`: Escala uma quártica racional para coeficientes inteiros monômios, usando o mmc dos denominadores como escala comum.

## 0.854 — INTERMODULO
- `symmath::last` — `include/symmath/algebra/structural.hpp:50`: Extrai a última parte de uma expressão.
- `symmath::flatten_add` — `src/internal/poly_canon.cpp:1482`: Achata somente nós Add de uma expressão.

## 0.854 — mesmo modulo
- `symmath::Assumptions::has_positive` — `include/symmath/core/assumptions.hpp:114`: Testa se x foi declarado positivo ou se isso decorre de declaração maior que racional não negativo.
- `symmath::Assumptions::has_negative` — `include/symmath/core/assumptions.hpp:120`: Testa se foi declarado explicitamente que x é negativo.

## 0.854 — mesmo modulo
- `symmath::calc_detail::fold_sum` — `src/algebra/arith_fold.cpp:485`: Dobra exatamente a soma de uma lista de termos.
- `symmath::calc_detail::fold_product` — `src/algebra/arith_fold.cpp:513`: Dobra exatamente o produto de uma lista de fatores.

## 0.854 — mesmo modulo
- `symmath::EigenResult::failed` — `include/symmath/linalg/eigen.hpp:37`: Indica se o resultado carrega uma falha nomeada.
- `symmath::MatrixReadReport::failed` — `include/symmath/linalg/matrix.hpp:168`: Indica se o relatório de leitura carrega uma falha.

## 0.854 — mesmo modulo
- `symmath::LpResult::failed` — `include/symmath/linalg/linear_programming.hpp:60`: Indica se o resultado carrega uma falha nomeada.
- `symmath::MatrixReadReport::failed` — `include/symmath/linalg/matrix.hpp:168`: Indica se o relatório de leitura carrega uma falha.

## 0.854 — mesmo modulo
- `symmath::Expression::try_rational` — `include/symmath/core/expression.hpp:526`: Retorna o racional do nó somente quando é racional.
- `symmath::Rational::sign` — `include/symmath/core/rational_value.hpp:106`: Retorna o sinal do racional.

## 0.854 — INTERMODULO
- `symmath::operation_name` — `include/symmath/engine/status.hpp:139`: Devolve o nome textual de uma operação do catálogo.
- `symmath::consistency_name` — `include/symmath/linalg/solve.hpp:50`: Devolve o nome textual de uma consistência.

## 0.853 — mesmo modulo
- `symmath::Assumptions::has_integer` — `include/symmath/core/assumptions.hpp:108`: Testa se n foi declarado inteiro.
- `symmath::Rational::is_integer` — `include/symmath/core/rational_value.hpp:101`: Testa se o racional é inteiro.

## 0.853 — INTERMODULO
- `symmath::canon_rat_neg` — `src/internal/poly_canon.cpp:860`: Nega um racional pela aritmética canônica única.
- `symmath::solver_detail::rm` — `src/solver/cardano_detail.cpp:40`: Multiplica dois racionais por aritmética canônica.

## 0.853 — mesmo modulo
- `Buffer::str` — `src/internal/text.cpp:188`: Devolve o texto acumulado no buffer.
- `Buffer::take` — `src/internal/text.cpp:194`: Transfere o texto acumulado, esvaziando o buffer.

## 0.853 — mesmo modulo
- `Buffer::str` — `src/internal/text.cpp:188`: Devolve o texto acumulado no buffer.
- `symmath::text::Buffer::take` — `src/internal/text.hpp:75`: Transfere o texto acumulado, esvaziando o buffer.

## 0.853 — mesmo modulo
- `Buffer::take` — `src/internal/text.cpp:194`: Transfere o texto acumulado, esvaziando o buffer.
- `symmath::text::Buffer::str` — `src/internal/text.hpp:70`: Devolve o texto acumulado no buffer.

## 0.853 — mesmo modulo
- `symmath::text::Buffer::str` — `src/internal/text.hpp:70`: Devolve o texto acumulado no buffer.
- `symmath::text::Buffer::take` — `src/internal/text.hpp:75`: Transfere o texto acumulado, esvaziando o buffer.

## 0.853 — mesmo modulo
- `symmath::erf` — `include/symmath/core/expression.hpp:1156`: Constrói o nó Fn erf sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.853 — mesmo modulo
- `symmath::algebraic_refusal_name` — `include/symmath/solver/algebraic.hpp:35`: Devolve o literal ASCII canônico de uma causa de recusa ao reconhecer um número algébrico.
- `symmath::algebraic_order_name` — `include/symmath/solver/algebraic.hpp:126`: Devolve o literal ASCII canônico de uma ordenação entre algébricos.

## 0.853 — mesmo modulo
- `symmath::collect_ids` — `src/solver/ode_common.hpp:51`: Coleta, em ordem determinística de primeira ocorrência e sem duplicatas, os identificadores de símbolo presentes numa árvore de expressão.
- `symmath::solver_detail::collect_symbol_leaves` — `src/solver/solve_detail.cpp:543`: Coleta as folhas de símbolo de uma árvore em ordem de primeira aparição, sem duplicatas.

## 0.853 — mesmo modulo
- `symmath::polynomial_remainder` — `include/symmath/algebra/polynomial.hpp:143`: Calcula o resto da divisão polinomial sobre Q[v].
- `symmath::polynomial_gcd` — `include/symmath/algebra/polynomial.hpp:151`: Calcula o MDC polinomial de dois polinômios sobre Q[v].

## 0.853 — mesmo modulo
- `symmath::power_even_exponent` — `include/symmath/inequalities/transformations.hpp:137`: Eleva os dois lados de uma constraint a um expoente par positivo.
- `symmath::reciprocal_transform` — `include/symmath/inequalities/transformations.hpp:148`: Substitui os dois lados de uma constraint por seus recíprocos.

## 0.853 — mesmo modulo
- `symmath::Assumptions::has_integer` — `include/symmath/core/assumptions.hpp:108`: Testa se n foi declarado inteiro.
- `symmath::Assumptions::has_nonzero` — `include/symmath/core/assumptions.hpp:126`: Testa se x foi declarado não nulo.

## 0.853 — mesmo modulo
- `symmath::rat_mul` — `src/internal/poly_canon.cpp:61`: Multiplica dois racionais pela aritmética privada.
- `symmath::canon_rat_mul` — `src/internal/poly_canon.cpp:865`: Multiplica dois racionais pela aritmética canônica única.

## 0.853 — mesmo modulo
- `symmath::Assumptions::has_injective` — `include/symmath/core/assumptions.hpp:144`: Testa se f foi declarado injetivo.
- `symmath::Assumptions::has_increasing` — `include/symmath/core/assumptions.hpp:150`: Testa se f foi declarado crescente.

## 0.853 — mesmo modulo
- `symmath::system_from_expression` — `include/symmath/inequalities/inequality.hpp:153`: Reconstrói um sistema de desigualdades a partir de uma expressão lógica.
- `symmath::system_to_expression` — `include/symmath/inequalities/inequality.hpp:160`: Converte um sistema de desigualdades para sua expressão lógica.

## 0.853 — mesmo modulo
- `symmath::exp` — `include/symmath/core/expression.hpp:1085`: Constrói o nó Fn exp sem avaliar.
- `symmath::arctan` — `include/symmath/core/expression.hpp:1151`: Constrói o nó Fn arctan sem avaliar.

## 0.853 — mesmo modulo
- `symmath::match_with_bindings` — `include/symmath/engine/patterns.hpp:310`: Casa um padrão em uma expressão e devolve as ligações coletadas.
- `symmath::match_node` — `src/engine/patterns.cpp:444`: Casa um padrão contra um nó, coletando ligações consistentes.

## 0.853 — mesmo modulo
- `symmath::negative_infinity` — `include/symmath/core/expression.hpp:754`: Cria um nó Extended de infinito negativo.
- `symmath::complex_infinity` — `include/symmath/core/expression.hpp:758`: Cria um nó Extended de infinito complexo.

## 0.853 — mesmo modulo
- `symmath::fixed_point` — `include/symmath/engine/composition.hpp:136`: Itera uma função até estabilizar em um ponto fixo ou esgotar os tetos.
- `symmath::fixed_point_report` — `include/symmath/engine/composition.hpp:184`: Itera uma função até o ponto fixo com canal estruturado de parada.

## 0.853 — mesmo modulo
- `symmath::fixed_point` — `include/symmath/engine/composition.hpp:136`: Itera uma função até estabilizar em um ponto fixo ou esgotar os tetos.
- `symmath::fixed_point_core` — `src/engine/composition.cpp:131`: Itera uma função até o ponto fixo com canal estruturado de parada.

## 0.853 — mesmo modulo
- `symmath::hold_kind_name` — `include/symmath/core/expression.hpp:701`: Retorna o nome diagnóstico de um HoldKind.
- `symmath::head_kind_name` — `include/symmath/core/head.hpp:91`: Retorna o nome diagnóstico de um HeadKind.

## 0.853 — mesmo modulo
- `symmath::is_list` — `include/symmath/core/expression.hpp:737`: Testa se a expressão é um nó List.
- `symmath::is_extended` — `include/symmath/core/expression.hpp:769`: Testa se a expressão é um nó Extended.

## 0.853 — INTERMODULO
- `symmath::RationalInterval::scale` — `include/symmath/core/interval.hpp:90`: Escala o intervalo por um fator racional.
- `symmath::ef::scale_coefficient` — `src/algebra/expand_factor_detail.cpp:722`: Escala um coeficiente racional por um fator racional.

## 0.853 — INTERMODULO
- `symmath::DoubleView::fold_rat_int_pow` — `src/algebra/structural.cpp:513`: Eleva uma base racional a expoente inteiro exato.
- `symmath::fold_rational_power` — `src/engine/rules.cpp:72`: Dobra uma potência racional exata de base e expoente inteiros.

## 0.853 — mesmo modulo
- `symmath::algebra_detail::add_terms` — `src/algebra/simplify_detail.cpp:65`: Converte e soma termos como razão de polinômios canônicos.
- `symmath::algebra_detail::rf_add` — `src/algebra/simplify_detail.cpp:326`: Soma duas razões de polinômios canônicos.

## 0.852 — mesmo modulo
- `symmath::over_memory_estimate` — `include/symmath/engine/limits.hpp:34`: Indica se uma forma excede o orçamento de memória estimado.
- `symmath::ResourceLimits::exceeds_memory` — `include/symmath/engine/limits.hpp:59`: Indica se um tamanho estimado em bytes excede o orçamento de memória.

## 0.852 — mesmo modulo
- `symmath::rat_exact_quotient` — `src/algebra/polynomial.cpp:1056`: Calcula o quociente exato de polinômios densos racionais.
- `symmath::rat_gcd` — `src/algebra/polynomial.cpp:1126`: Calcula o MDC mônico de dois polinômios densos sobre os racionais.

## 0.852 — mesmo modulo
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.
- `symmath::rational_shape_verdict_name` — `include/symmath/calculus/rational_shape.hpp:45`: Devolve o literal diagnóstico estável do veredito de análise racional indicado.

## 0.852 — mesmo modulo
- `symmath::is_complex_number` — `include/symmath/core/expression.hpp:629`: Testa se a expressão é um nó Complex.
- `symmath::is_root_object` — `include/symmath/core/expression.hpp:891`: Testa se a expressão é um nó RootOf.

## 0.852 — INTERMODULO
- `symmath::calc_detail::fold_rational_powers` — `src/algebra/arith_fold.cpp:550`: Dobra recursivamente potências de base racional com expoente racional exato.
- `symmath::fold_rational_power` — `src/engine/rules.cpp:72`: Dobra uma potência racional exata de base e expoente inteiros.

## 0.852 — mesmo modulo
- `symmath::tanh` — `include/symmath/core/expression.hpp:1136`: Constrói o nó Fn tanh sem avaliar.
- `symmath::floor` — `include/symmath/core/expression.hpp:1161`: Constrói o nó Fn floor sem avaliar.

## 0.852 — INTERMODULO
- `symmath::pattern_kind_name` — `include/symmath/engine/patterns.hpp:48`: Devolve o nome textual de uma espécie de padrão.
- `symmath::constraint_sense_name` — `include/symmath/linalg/linear_programming.hpp:26`: Devolve o nome textual do sentido de uma restrição.

## 0.852 — INTERMODULO
- `symmath::fold_rational_power_transform` — `src/algebra/simplify.cpp:58`: Dobra potências de base e expoente racionais exatos como transformação.
- `symmath::fold_rational_power` — `src/engine/rules.cpp:72`: Dobra uma potência racional exata de base e expoente inteiros.

## 0.852 — mesmo modulo
- `symmath::add_magnitude` — `src/core/integer.cpp:208`: Soma duas magnitudes sem sinal.
- `symmath::sub_magnitude` — `src/core/integer.cpp:227`: Subtrai duas magnitudes sem sinal.

## 0.852 — INTERMODULO
- `symmath::mentions_symbol` — `src/internal/ast_args.cpp:173`: Testa se uma expressão contém o símbolo indicado em qualquer profundidade.
- `symmath::sld05_has_symbol` — `src/solver/solve.cpp:2208`: Indica se uma árvore contém algum símbolo livre em qualquer profundidade.

## 0.852 — mesmo modulo
- `symmath::build_mul` — `src/core/expression.cpp:356`: Constrói um nó Mul a partir de um vetor de fatores.
- `symmath::flat_mul_factors` — `src/core/format.cpp:488`: Achatta fatores de um Mul em um vetor de saída.

## 0.852 — INTERMODULO
- `symmath::Integer::pow` — `include/symmath/core/integer.hpp:363`: Eleva o inteiro a uma potência inteira por quadrados binários.
- `symmath::matrix_power` — `include/symmath/linalg/matrix.hpp:206`: Eleva uma matriz quadrada a uma potência inteira.

## 0.852 — mesmo modulo
- `symmath::power_even_exponent` — `include/symmath/inequalities/transformations.hpp:137`: Eleva os dois lados de uma constraint a um expoente par positivo.
- `symmath::exp_monotone` — `include/symmath/inequalities/transformations.hpp:159`: Aplica a função exponencial aos dois lados de uma constraint.

## 0.852 — mesmo modulo
- `symmath::gauss_neg` — `src/internal/gauss_detail.cpp:28`: Nega um par gaussiano componente a componente.
- `symmath::gauss_add` — `src/internal/gauss_detail.cpp:35`: Soma dois pares gaussianos componente a componente.

## 0.852 — mesmo modulo
- `symmath::solver_detail::trig_term_coefficient` — `src/solver/trig_solve.cpp:69`: Lê o coeficiente racional de um termo trigonométrico de uma família dada, extraindo o argumento da função única presente.
- `symmath::solver_detail::AffineArgument::trig_family_folder` — `src/solver/trig_solve.cpp:378`: Publica a família de soluções de uma dobra trigonométrica mono-termo ou de argumento afim, decidindo completude ou ramo limitado conforme o valor ser racional concreto ou simbólico

## 0.852 — mesmo modulo
- `symmath::kf_den_is_one` — `src/algebra/polynomial.cpp:214`: Testa se o denominador de uma fração de coeficiente K é o polinômio unitário.
- `symmath::unit_denominator` — `src/algebra/simplify.cpp:83`: Testa se o denominador de uma forma racional é o polinômio unitário.

## 0.852 — mesmo modulo
- `symmath::is_inactive` — `include/symmath/core/expression.hpp:820`: Testa se a expressão é um nó Inactive.
- `symmath::is_symbol` — `include/symmath/core/symbol.hpp:18`: Testa se a expressão é um nó Symbol.

## 0.851 — mesmo modulo
- `symmath::TranscendentDigits::refusal_name_or_empty` — `include/symmath/numeric/transcendent.hpp:58`: Devolve o nome da recusa, ou "" quando a digitalização está disponível.
- `symmath::NumvEvaluated::refusal_name_or_empty` — `include/symmath/numeric/transcendent.hpp:124`: Devolve o nome da recusa, ou "" quando a avaliação está disponível.

## 0.851 — mesmo modulo
- `symmath::continuity_class_name` — `include/symmath/calculus/continuity.hpp:34`: Devolve o literal diagnóstico estável da classe de continuidade indicada.
- `limit_status_name` — `include/symmath/calculus/limit.hpp:70`: Devolve o literal diagnóstico estável do status de limite indicado.

## 0.851 — mesmo modulo
- `symmath::hessian` — `include/symmath/calculus/vector_ops.hpp:172`: Calcula a Hessiana de uma função escalar em relação às variáveis dadas.
- `symmath::hessian_impl` — `src/calculus/vector_ops.cpp:247`: Calcula a Hessiana de uma função escalar e verifica sua simetria par a par por expansão e equivalência.

## 0.851 — mesmo modulo
- `symmath::transform` — `include/symmath/engine/rules.hpp:226`: Transforma uma expressão com regras e opções explícitas.
- `symmath::transform` — `include/symmath/engine/rules.hpp:237`: Transforma uma expressão com regras, opções e hipóteses do chamador.

## 0.851 — mesmo modulo
- `symmath::recurrence_verdict_name` — `include/symmath/solver/recurrence.hpp:69`: Devolve o literal ASCII canônico do veredito de uma recorrência linear.
- `symmath::root_isolation_refusal_name` — `include/symmath/solver/root_isolation.hpp:51`: Devolve o literal ASCII canônico de uma causa de recusa do isolamento de raízes reais.

## 0.851 — mesmo modulo
- `symmath::solver_detail::linear_coefficient` — `src/solver/trig_solve.cpp:266`: Lê um termo linear q·x com coeficiente racional, exigindo exatamente uma ocorrência da incógnita.
- `symmath::solver_detail::HarmonicRead::symbolic_slope_of` — `src/solver/trig_solve.cpp:606`: Lê um termo linear estrutural aceitando coeficiente simbólico, exigindo exatamente uma ocorrência da incógnita e fator livre dela.

## 0.851 — mesmo modulo
- `symmath::cancel_report` — `include/symmath/algebra/rational.hpp:87`: Relata o cancelamento de fatores comuns com canal estruturado de recusa.
- `symmath::simplify_report` — `include/symmath/algebra/simplify.hpp:175`: Relata a simplificação com canal estruturado de recusa.

## 0.851 — mesmo modulo
- `symmath::gaussian_sub` — `include/symmath/core/gaussian_value.hpp:135`: Subtrai dois valores gaussianos.
- `symmath::gaussian_mul` — `include/symmath/core/gaussian_value.hpp:142`: Multiplica dois valores gaussianos.

## 0.851 — INTERMODULO
- `symmath::algebra_detail::rf_pow` — `src/algebra/simplify_detail.cpp:366`: Eleva uma razão de polinômios a expoente inteiro.
- `symmath::int_pow` — `src/internal/poly_canon.cpp:460`: Eleva um polinômio canônico a um expoente inteiro não negativo por expoente binário.

## 0.851 — mesmo modulo
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.
- `symmath::beta` — `include/symmath/core/expression.hpp:1101`: Constrói o nó Fn beta sem avaliar.

## 0.851 — mesmo modulo
- `symmath::gamma` — `include/symmath/core/expression.hpp:1095`: Constrói o nó Fn gamma sem avaliar.
- `symmath::sinh` — `include/symmath/core/expression.hpp:1126`: Constrói o nó Fn sinh sem avaliar.

## 0.851 — mesmo modulo
- `symmath::NumericValue::is_machine` — `include/symmath/core/numeric_facade.hpp:93`: Testa se o valor é aproximado.
- `symmath::Numeric::is_zero` — `include/symmath/core/numeric_value.hpp:51`: Testa se o valor é zero.

## 0.851 — mesmo modulo
- `symmath::radius_unknown` — `src/calculus/series_extensions.cpp:166`: Monta um resultado de raio de convergência indeterminado, com falha nomeada em vez de palpite.
- `symmath::unknown` — `src/calculus/sum_product.cpp:1540`: Monta um resultado de convergência indeterminado, com teste nenhum e falha nomeada.

## 0.851 — mesmo modulo
- `symmath::Expression::node` — `include/symmath/core/expression.hpp:563`: Retorna o ponteiro de nó interno.
- `symmath::Integer::operator-` — `include/symmath/core/integer.hpp:310`: Retorna o oposto do inteiro.

## 0.851 — mesmo modulo
- `symmath::sin` — `include/symmath/core/expression.hpp:1070`: Constrói o nó Fn sin sem avaliar.
- `symmath::log` — `include/symmath/core/expression.hpp:1090`: Constrói o nó Fn log sem avaliar.

## 0.851 — mesmo modulo
- `symmath::si` — `include/symmath/core/expression.hpp:1106`: Constrói o nó Fn si sem avaliar.
- `symmath::arcsin` — `include/symmath/core/expression.hpp:1141`: Constrói o nó Fn arcsin sem avaliar.

## 0.851 — mesmo modulo
- `symmath::relation_is_strict` — `include/symmath/inequalities/inequality.hpp:63`: Indica se uma relação é estrita.
- `symmath::points_up` — `src/inequalities/transformations.cpp:58`: Indica se uma relação aponta para cima.

## 0.850 — mesmo modulo
- `symmath::dot` — `include/symmath/linalg/matrix.hpp:193`: Calcula o produto interno de dois vetores.
- `symmath::angle_cos` — `include/symmath/linalg/vector_geometry.hpp:65`: Calcula o cosseno do ângulo entre dois vetores.

## 0.850 — INTERMODULO
- `symmath::NumericValue::NumericValue` — `include/symmath/core/numeric_facade.hpp:43`: Cria o zero exato como identidade canônica.
- `symmath::canon_rat_form_is_zero` — `src/internal/poly_canon.cpp:1358`: Testa se uma forma racional canônica é identicamente zero.

## 0.850 — mesmo modulo
- `symmath::algebraic_order_name` — `include/symmath/solver/algebraic.hpp:126`: Devolve o literal ASCII canônico de uma ordenação entre algébricos.
- `symmath::solve_domain_name` — `include/symmath/solver/solve.hpp:43`: Devolve o literal ASCII canônico de um domínio de resolução.

## 0.850 — mesmo modulo
- `symmath::num_detail::eval_node` — `src/numeric/num_detail.cpp:790`: Avalia exatamente um nó da árvore em var=ponto por recursão.
- `symmath::num_detail::eval_exact` — `src/numeric/num_detail.hpp:76`: Avalia exatamente a expressão em var=ponto usando aritmética racional.
