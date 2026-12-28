# Modulo: inequalities — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 115 funcoes · 88 definicoes · 74 com `///` · 38 sem doc.

## Public (36)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::InequalityReductionResult::resolved` (bool · 0 param) | `include/symmath/inequalities/inequality_solve.hpp:53` | 1 | `/**` Indica se a redução concluiu sem recusa. |
| `symmath::RuleOutcome::ok` (bool · 0 param) | `include/symmath/inequalities/transformations.hpp:35` | 1 | `/**` Indica se o resultado de uma regra não é uma falha. |
| `symmath::absolute_value_expansion` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:170` | 2 | `/**` Expande uma desigualdade com valor absoluto no lado esquerdo em casos estruturais. |
| `symmath::add_both_sides` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:55` | 2 | `/**` Soma o mesmo valor aos dois lados de uma constraint. |
| `symmath::combine_additive` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:89` | 2 | `/**` Soma os lados correspondentes de duas constraints. |
| `symmath::combine_multiplicative` (RuleOutcome · 3 param) | `include/symmath/inequalities/transformations.hpp:99` | 3 | `/**` Multiplica os lados correspondentes de duas constraints. |
| `symmath::constraint_from_expression` (std::optional<InequalityConstraint> · 1 param) | `include/symmath/inequalities/inequality.hpp:129` | 2 | `/**` Reconstrói uma constraint a partir de um nó relacional binário. |
| `symmath::constraint_to_expression` (std::optional<Expression> · 1 param) | `include/symmath/inequalities/inequality.hpp:122` | 1 | `/**` Converte uma constraint para seu nó AST relacional. |
| `symmath::divide_both_sides` (RuleOutcome · 3 param) | `include/symmath/inequalities/transformations.hpp:78` | 3 | `/**` Divide os dois lados de uma constraint por um divisor. |
| `symmath::exp_monotone` (RuleOutcome · 1 param) | `include/symmath/inequalities/transformations.hpp:159` | 1 | `/**` Aplica a função exponencial aos dois lados de uma constraint. |
| `symmath::is_valid_constraint` (bool · 1 param) | `include/symmath/inequalities/inequality.hpp:91` | 1 | `/**` Indica se uma constraint tem ambos os lados presentes. |
| `symmath::make_constraint` (InequalityConstraint · 3 param) | `include/symmath/inequalities/inequality.hpp:115` | 2 | `/**` Constrói uma InequalityConstraint a partir de dois lados e de uma relação. |
| `symmath::multiply_both_sides` (RuleOutcome · 3 param) | `include/symmath/inequalities/transformations.hpp:66` | 3 | `/**` Multiplica os dois lados de uma constraint por um fator. |
| `symmath::normalize_linear` (RuleOutcome · 3 param) | `include/symmath/inequalities/transformations.hpp:113` | 3 | `/**` Isola a variável numa desigualdade afim. |
| `symmath::operator!=` (bool · 2 param) | `include/symmath/inequalities/inequality.hpp:106` | 1 | `/**` Indica se duas constraints diferem estruturalmente. |
| `symmath::operator==` (bool · 2 param) | `include/symmath/inequalities/inequality.hpp:99` | 1 | `/**` Compara estruturalmente duas constraints. |
| `symmath::power_even_exponent` (RuleOutcome · 3 param) | `include/symmath/inequalities/transformations.hpp:137` | 3 | `/**` Eleva os dois lados de uma constraint a um expoente par positivo. |
| `symmath::power_odd_exponent` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:126` | 2 | `/**` Eleva os dois lados de uma constraint a um expoente ímpar. |
| `symmath::reciprocal_transform` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:148` | 2 | `/**` Substitui os dois lados de uma constraint por seus recíprocos. |
| `symmath::reduce_inequality` (InequalityReductionResult · 2 param) | `include/symmath/inequalities/inequality_solve.hpp:63` | 2 | `/**` Resolve uma desigualdade atômica univariada em ℝ. |
| `symmath::reduce_inequality_system` (InequalityReductionResult · 2 param) | `include/symmath/inequalities/inequality_solve.hpp:73` | 2 | `/**` Resolve uma conjunção de desigualdades atômicas intersectando as soluções. |
| `symmath::relation_from_expression` (std::optional<Relation> · 1 param) | `include/symmath/inequalities/inequality.hpp:55` | 1 | `/**` Reconhece um nó AST relacional binário e extrai a relação correspondente. |
| `symmath::relation_is_strict` (bool · 1 param) | `include/symmath/inequalities/inequality.hpp:62` | 1 | `/**` Indica se uma relação é estrita. |
| `symmath::relation_negate` (Relation · 1 param) | `include/symmath/inequalities/inequality.hpp:76` | 1 | `/**` Retorna o complemento lógico de uma relação. |
| `symmath::relation_reverse` (Relation · 1 param) | `include/symmath/inequalities/inequality.hpp:69` | 1 | `/**` Inverte o sentido de uma relação ao trocar os lados. |
| `symmath::relation_symbol` (std::string_view · 1 param) | `include/symmath/inequalities/inequality.hpp:39` | 1 | `/**` Retorna o símbolo ASCII canônico de uma relação. |
| `symmath::relation_to_expression` (std::optional<Expression> · 3 param) | `include/symmath/inequalities/inequality.hpp:47` | 2 | `/**` Constrói o nó AST relacional para uma relação e seus dois lados. |
| `symmath::relation_verdict_name` (const char* · 1 param) | `include/symmath/inequalities/analysis.hpp:60` | 1 | `/**` Retorna o nome ASCII canônico de um veredicto de relação. |
| `symmath::sign_implies` (bool · 2 param) | `include/symmath/inequalities/analysis.hpp:37` | 1 | `/**` Indica se todo valor com sinal conhecido também tem o sinal desejado. |
| `symmath::sign_name` (std::string_view · 1 param) | `include/symmath/inequalities/analysis.hpp:28` | 1 | `/**` Retorna o nome ASCII canônico de um sinal. |
| `symmath::sign_of` (Sign · 2 param) | `include/symmath/inequalities/analysis.hpp:46` | 1 | `/**` Classifica o sinal de uma expressão sob hipóteses declaradas. |
| `symmath::system_from_expression` (std::optional<InequalitySystem> · 1 param) | `include/symmath/inequalities/inequality.hpp:150` | 2 | `/**` Reconstrói um sistema de desigualdades a partir de uma expressão lógica. |
| `symmath::system_to_expression` (std::optional<Expression> · 1 param) | `include/symmath/inequalities/inequality.hpp:158` | 1 | `/**` Converte um sistema de desigualdades para sua expressão lógica. |
| `symmath::transitive_chain` (RuleOutcome · 2 param) | `include/symmath/inequalities/transformations.hpp:45` | 2 | `/**` Combina duas constraints encadeadas pelo termo do meio em uma única constraint. |
| `symmath::verify_constraint` (RelationWitness · 2 param) | `include/symmath/inequalities/analysis.hpp:95` | 2 | `/**` Verifica um InequalityConstraint após substituição simultânea das ligações. |
| `symmath::verify_relation` (RelationWitness · 2 param) | `include/symmath/inequalities/analysis.hpp:85` | 2 | `/**` Verifica uma relação binária após substituição simultânea das ligações. |

## Internal (79)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::absolute_value_expansion` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:460` | 70 | ⚠️ **sem doc** |
| `symmath::accepted` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:43` | 9 | `/**` Constrói um RuleOutcome de sucesso com uma constraint equivalente. |
| `symmath::add_both_sides` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:109` | 11 | ↪ doc na declaração (header) |
| `symmath::angle_mul_coefficient` (std::optional<Rational> · 1 param) | `src/inequalities/analysis.cpp:48` | 20 | `/**` Extrai o coeficiente racional c de um argumento da forma c·π. |
| `symmath::atom_relation_bound` (bool · 4 param) | `src/inequalities/inequality_solve.cpp:881` | 20 | `/**` Extrai um limite de um átomo relacional com a variável à esquerda. |
| `symmath::boundary_less` (bool · 2 param) | `src/inequalities/inequality_solve.cpp:191` | 4 | `/**` Ordena fronteiras críticas por posição certificada. |
| `symmath::child_is_constraint` (std::optional<InequalityConstraint> · 1 param) | `src/inequalities/inequality.cpp:112` | 3 | `/**` Indica se um filho é uma constraint atômica válida. |
| `symmath::classify` (Sign · 2 param) | `src/inequalities/analysis.cpp:522` | 239 | `/**` Classifica o sinal de uma expressão sob hipóteses, de forma conservadora. |
| `symmath::collect_constraints` (bool · 3 param) | `src/inequalities/inequality.cpp:123` | 14 | `/**` Coleta constraints de um filho do agregador, achatando aninhamentos do MESMO |
| `symmath::collect_critical_boundaries` (std::optional<const char*> · 3 param) | `src/inequalities/inequality_solve.cpp:204` | 195 | `/**` Coleta as fronteiras críticas exatas de um polinômio univariado. |
| `symmath::combine_additive` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:194` | 14 | ↪ doc na declaração (header) |
| `symmath::combine_multiplicative` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:209` | 32 | ⚠️ **sem doc** |
| `symmath::combine_product` (Sign · 1 param) | `src/inequalities/analysis.cpp:449` | 23 | `/**` Combina os sinais dos filhos de um produto. |
| `symmath::combine_sum` (Sign · 1 param) | `src/inequalities/analysis.cpp:418` | 24 | `/**` Combina conservadoramente os sinais dos filhos de uma soma. |
| `symmath::compare_piece_bounds` (std::optional<int> · 2 param) | `src/inequalities/inequality_solve.cpp:856` | 16 | `/**` Compara duas fronteiras de peças de intervalo. |
| `symmath::constraint_from_expression` (std::optional<InequalityConstraint> · 1 param) | `src/inequalities/inequality.cpp:99` | 5 | ↪ doc na declaração (header) |
| `symmath::constraint_to_expression` (std::optional<Expression> · 1 param) | `src/inequalities/inequality.cpp:95` | 3 | ↪ doc na declaração (header) |
| `symmath::contains_complex` (bool · 1 param) | `src/inequalities/analysis.cpp:505` | 9 | `/**` Indica se alguma folha da expressão é um nó Complex. |
| `symmath::decide_by_order` (std::optional<RelationVerdict> · 2 param) | `src/inequalities/analysis.cpp:398` | 14 | `/**` Mapeia um resultado de ordenação para o veredicto de uma relação. |
| `symmath::divide_both_sides` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:185` | 8 | ⚠️ **sem doc** |
| `symmath::eval_double` (std::optional<double> · 1 param) | `src/inequalities/analysis.cpp:246` | 1 | `/**` Avalia aproximadamente uma expressão em double sobre formas suportadas. |
| `symmath::eval_double` (std::optional<double> · 1 param) | `src/inequalities/analysis.cpp:275` | 116 | ↪ doc na declaração (header) |
| `symmath::eval_double_add` (std::optional<double> · 1 param) | `src/inequalities/analysis.cpp:247` | 9 | ⚠️ **sem doc** |
| `symmath::eval_double_mul` (std::optional<double> · 1 param) | `src/inequalities/analysis.cpp:257` | 9 | ⚠️ **sem doc** |
| `symmath::eval_double_pow` (std::optional<double> · 1 param) | `src/inequalities/analysis.cpp:267` | 7 | ⚠️ **sem doc** |
| `symmath::eval_exact` (std::optional<Rational> · 1 param) | `src/inequalities/analysis.cpp:75` | 135 | `/**` Avalia exatamente uma expressão como racional canônico quando sua forma dobra em ℚ. |
| `symmath::exp_monotone` (RuleOutcome · 1 param) | `src/inequalities/transformations.cpp:450` | 9 | ↪ doc na declaração (header) |
| `symmath::failure_kind_for_reason` (FailureKind · 1 param) | `src/inequalities/inequality_solve.cpp:814` | 14 | `/**` Mapeia um literal de recusa do motor interno para FailureKind. |
| `symmath::flatten_pieces` (std::optional<std::vector<PieceInterval>> · 2 param) | `src/inequalities/inequality_solve.cpp:910` | 26 | `/**` Converte uma peça (átomo ou conjunção de átomos) em intervalo. |
| `symmath::ineq_collect_symbols` (void · 2 param) | `src/inequalities/inequality_solve.cpp:56` | 8 | `/**` Coleta, sem duplicatas, os símbolos livres de uma expressão. |
| `symmath::ineq_full_line_piece` (Expression · 1 param) | `src/inequalities/inequality_solve.cpp:127` | 4 | `/**` Constrói a peça que representa todos os reais para uma variável. |
| `symmath::ineq_mentions` (bool · 2 param) | `src/inequalities/inequality_solve.cpp:71` | 7 | `/**` Indica se uma expressão menciona um símbolo específico. |
| `symmath::inequality_solve_constant_boundary` (std::optional<std::variant<InequalityReductionResult, const char*>> · 4 param) | `src/inequalities/inequality_solve.cpp:534` | 38 | `//` Fronteira constante: variável isolada de um lado e expressão sem a |
| `symmath::inequality_solve_constant_relation` (std::optional<std::variant<InequalityReductionResult, const char*>> · 3 param) | `src/inequalities/inequality_solve.cpp:577` | 35 | `//` Passo 1b: SEM símbolos livres => relação constante: decidida POR EVALUAÇÃO EXATA |
| `symmath::inequality_solve_extended_boundary` (std::optional<std::variant<InequalityReductionResult, const char*>> · 3 param) | `src/inequalities/inequality_solve.cpp:459` | 69 | `/**` Fronteira estendida (±∞): qualquer expressão finita é < +∞ e > -∞ sempre. |
| `symmath::inequality_solve_impl` (std::variant<InequalityReductionResult, const char*> · 2 param) | `src/inequalities/inequality_solve.cpp:613` | 191 | ⚠️ **sem doc** |
| `symmath::intersect_intervals` (std::optional<PieceInterval> · 2 param) | `src/inequalities/inequality_solve.cpp:944` | 37 | `/**` Intersecta dois intervalos de peças de desigualdade. |
| `symmath::is_valid_constraint` (bool · 1 param) | `src/inequalities/inequality.cpp:82` | 3 | ↪ doc na declaração (header) |
| `symmath::machin_pi` (double · 0 param) | `src/inequalities/analysis.cpp:216` | 4 | `/**` Calcula π pela fórmula de Machin. |
| `symmath::make_constraint` (InequalityConstraint · 3 param) | `src/inequalities/inequality.cpp:86` | 8 | ↪ doc na declaração (header) |
| `symmath::multiply_both_sides` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:180` | 4 | ⚠️ **sem doc** |
| `symmath::normalize_linear` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:256` | 118 | ⚠️ **sem doc** |
| `symmath::operator!=` (bool · 2 param) | `src/inequalities/inequality.cpp:187` | 3 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool · 2 param) | `src/inequalities/inequality.cpp:183` | 3 | `//`  |
| `symmath::points_down` (bool · 1 param) | `src/inequalities/transformations.cpp:66` | 3 | `/**` Indica se uma relação aponta para baixo. |
| `symmath::points_up` (bool · 1 param) | `src/inequalities/transformations.cpp:58` | 3 | `/**` Indica se uma relação aponta para cima. |
| `symmath::power_even_exponent` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:392` | 32 | ⚠️ **sem doc** |
| `symmath::power_odd_exponent` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:377` | 14 | ↪ doc na declaração (header) |
| `symmath::rat_midpoint` (Rational · 2 param) | `src/inequalities/inequality_solve.cpp:165` | 5 | `/**` Calcula o ponto médio de dois racionais. |
| `symmath::rat_shift` (Rational · 2 param) | `src/inequalities/inequality_solve.cpp:155` | 3 | `/**` Soma um deslocamento inteiro a um Rational. |
| `symmath::rat_to_double_checked` (double · 2 param) | `src/inequalities/inequality_solve.cpp:138` | 9 | `/**` Converte um Rational para double verificando overflow. |
| `symmath::rational_to_expr` (Expression · 1 param) | `src/inequalities/inequality_solve.cpp:85` | 3 | `/**` Converte um Rational canônico para um nó Expression canônico. |
| `symmath::rebuild_piece` (Expression · 2 param) | `src/inequalities/inequality_solve.cpp:988` | 21 | `/**` Reconstrói uma peça de desigualdade a partir de um intervalo. |
| `symmath::reciprocal_transform` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:425` | 24 | ⚠️ **sem doc** |
| `symmath::reduce_inequality` (InequalityReductionResult · 2 param) | `src/inequalities/inequality_solve.cpp:1070` | 16 | ↪ doc na declaração (header) |
| `symmath::reduce_inequality_system` (InequalityReductionResult · 2 param) | `src/inequalities/inequality_solve.cpp:1012` | 57 | ↪ doc na declaração (header) |
| `symmath::refused` (RuleOutcome · 3 param) | `src/inequalities/transformations.cpp:28` | 7 | `/**` Constrói um RuleOutcome de recusa ecoando a constraint recebida. |
| `symmath::relation_accepts_sign` (bool · 2 param) | `src/inequalities/inequality_solve.cpp:96` | 16 | `/**` Indica se uma relação é satisfeita por um segmento aberto de sinal dado. |
| `symmath::relation_from_expression` (std::optional<Relation> · 1 param) | `src/inequalities/inequality.cpp:35` | 17 | ↪ doc na declaração (header) |
| `symmath::relation_includes_zero` (bool · 1 param) | `src/inequalities/inequality_solve.cpp:118` | 3 | `/**` Indica se uma relação é satisfeita por f(r)=0. |
| `symmath::relation_is_strict` (bool · 1 param) | `src/inequalities/inequality.cpp:53` | 3 | ↪ doc na declaração (header) |
| `symmath::relation_negate` (Relation · 1 param) | `src/inequalities/inequality.cpp:70` | 11 | ↪ doc na declaração (header) |
| `symmath::relation_reverse` (Relation · 1 param) | `src/inequalities/inequality.cpp:57` | 12 | ↪ doc na declaração (header) |
| `symmath::relation_symbol` (std::string_view · 1 param) | `src/inequalities/inequality.cpp:9` | 11 | ↪ doc na declaração (header) |
| `symmath::relation_to_expression` (std::optional<Expression> · 3 param) | `src/inequalities/inequality.cpp:21` | 13 | ↪ doc na declaração (header) |
| `symmath::relation_verdict_name` (const char* · 1 param) | `src/inequalities/analysis.cpp:805` | 8 | ↪ doc na declaração (header) |
| `symmath::scale_both_sides` (RuleOutcome · 5 param) | `src/inequalities/transformations.cpp:135` | 44 | `/**` Multiplica ou divide os dois lados de uma constraint decidindo o sentido pelo sinal do fator. |
| `symmath::series_e` (double · 0 param) | `src/inequalities/analysis.cpp:226` | 12 | `/**` Calcula e pela série de Taylor de 20 termos. |
| `symmath::sign_from_hypotheses` (Sign · 2 param) | `src/inequalities/analysis.cpp:480` | 18 | `/**` Determina o sinal de uma expressão apenas a partir de hipóteses declaradas. |
| `symmath::sign_implies` (bool · 2 param) | `src/inequalities/analysis.cpp:777` | 23 | ↪ doc na declaração (header) |
| `symmath::sign_name` (std::string_view · 1 param) | `src/inequalities/analysis.cpp:764` | 12 | ↪ doc na declaração (header) |
| `symmath::sign_of` (Sign · 2 param) | `src/inequalities/analysis.cpp:801` | 3 | ⚠️ **sem doc** |
| `symmath::split_rational_form` (std::optional<RationalForm> · 1 param) | `src/inequalities/inequality_solve.cpp:413` | 33 | `/**` Separa uma forma racional em numerador e denominador. |
| `symmath::system_from_expression` (std::optional<InequalitySystem> · 1 param) | `src/inequalities/inequality.cpp:140` | 21 | ↪ doc na declaração (header) |
| `symmath::system_to_expression` (std::optional<Expression> · 1 param) | `src/inequalities/inequality.cpp:162` | 19 | ↪ doc na declaração (header) |
| `symmath::transitive_chain` (RuleOutcome · 2 param) | `src/inequalities/transformations.cpp:90` | 18 | ↪ doc na declaração (header) |
| `symmath::verify_constraint` (RelationWitness · 2 param) | `src/inequalities/analysis.cpp:889` | 10 | ↪ doc na declaração (header) |
| `symmath::verify_relation` (RelationWitness · 2 param) | `src/inequalities/analysis.cpp:814` | 74 | ↪ doc na declaração (header) |
| `symmath::weakest_of` (Relation · 2 param) | `src/inequalities/transformations.cpp:77` | 10 | `/**` Escolhe a relação mais fraca entre duas da mesma orientação. |
