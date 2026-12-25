# Modulo: engine — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 295 funcoes · 194 definicoes · 192 com `///` · 94 sem doc.

## Public (116)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::CompositionOutcome::failed` (bool · 0 param) | `include/symmath/engine/composition.hpp:174` | 1 | `/**` Indica se o resultado de uma rota iterativa não convergiu ou registrou falha. |
| `symmath::MatchResult::MatchResult` (— · 0 param) | `include/symmath/engine/patterns.hpp:236` | 1 | `/**` Cria um resultado de casamento vazio e não casado. |
| `symmath::MatchResult::bind` (void · 2 param) | `include/symmath/engine/patterns.hpp:282` | 1 | `/**` Acrescenta uma ligação ao resultado e marca o resultado como casado. |
| `symmath::MatchResult::bindings` (const std::vector<std::pair<Identifier, Expression>>& · 0 param) | `include/symmath/engine/patterns.hpp:273` | 1 | `/**` Lista as ligações do resultado em ordem de captura. |
| `symmath::MatchResult::bound` (std::optional<Expression> · 1 param) | `include/symmath/engine/patterns.hpp:268` | 1 | `/**` Consulta a expressão ligada a um nome. |
| `symmath::MatchResult::has` (bool · 1 param) | `include/symmath/engine/patterns.hpp:262` | 1 | `/**` Indica se há uma ligação para um nome. |
| `symmath::MatchResult::made_from` (MatchResult · 1 param) | `include/symmath/engine/patterns.hpp:250` | 1 | `/**` Cria um resultado de casamento casado com as ligações coletadas. |
| `symmath::MatchResult::matched` (bool · 0 param) | `include/symmath/engine/patterns.hpp:256` | 1 | `/**` Indica se o resultado de casamento foi casado. |
| `symmath::MatchResult::unmatched` (MatchResult · 0 param) | `include/symmath/engine/patterns.hpp:243` | 1 | `/**` Cria um resultado de casamento com as ligações na ordem de captura. |
| `symmath::ResourceLimits::exceeds` (bool · 1 param) | `include/symmath/engine/limits.hpp:52` | 1 | `/**` Indica se uma contagem de nós excede o teto de nós. |
| `symmath::ResourceLimits::exceeds_memory` (bool · 1 param) | `include/symmath/engine/limits.hpp:59` | 1 | `/**` Indica se um tamanho estimado em bytes excede o orçamento de memória. |
| `symmath::ResourceLimits::exceeds_memory_estimate` (bool · 1 param) | `include/symmath/engine/limits.hpp:66` | 1 | `/**` Indica se uma estimativa de pegada excede o orçamento de memória após o fator de segurança. |
| `symmath::RewriteOutcome::failed` (bool · 0 param) | `include/symmath/engine/definitions.hpp:169` | 1 | `/**` Indica se a reescrita registrou uma falha tipada. |
| `symmath::RewriteTable::RewriteTable` (— · 0 param) | `include/symmath/engine/definitions.hpp:102` | 1 | `/**` Cria uma tabela de definições vazia. |
| `symmath::RewriteTable::empty` (bool · 0 param) | `include/symmath/engine/definitions.hpp:123` | 1 | `/**` Indica se a tabela de definições está vazia. |
| `symmath::RewriteTable::rules_for` (std::vector<RewriteRule> · 1 param) | `include/symmath/engine/definitions.hpp:117` | 1 | `/**` Lista as regras declaradas para um símbolo, em ordem de tentativa. |
| `symmath::RewriteTable::size` (std::size_t · 0 param) | `include/symmath/engine/definitions.hpp:128` | 1 | `/**` Conta as entradas da tabela de definições. |
| `symmath::RewriteTable::with_rule` (RewriteTable · 2 param) | `include/symmath/engine/definitions.hpp:110` | 1 | `/**` Devolve uma tabela nova com uma regra acrescentada sob um símbolo. |
| `symmath::RuleResult::not_applicable` (RuleResult · 0 param) | `include/symmath/engine/rules.hpp:42` | 1 | `/**` Cria um resultado indicando que a regra não se aplicou. |
| `symmath::RuleResult::produced` (RuleResult · 1 param) | `include/symmath/engine/rules.hpp:48` | 6 | `/**` Cria um resultado indicando que a regra produziu uma forma. |
| `symmath::RuleSet::RuleSet` (— · 0 param) | `include/symmath/engine/rules.hpp:69` | 1 | `/**` Cria um conjunto de regras vazio. |
| `symmath::RuleSet::RuleSet` (— · 1 param) | `include/symmath/engine/rules.hpp:75` | 1 | `/**` Cria um conjunto de regras a partir de uma lista de regras. |
| `symmath::RuleSet::empty` (bool · 0 param) | `include/symmath/engine/rules.hpp:98` | 1 | `/**` Indica se o conjunto de regras está vazio. |
| `symmath::RuleSet::rules` (const std::vector<Rule>& · 0 param) | `include/symmath/engine/rules.hpp:88` | 1 | `/**` Lista as regras do conjunto em ordem. |
| `symmath::RuleSet::size` (std::size_t · 0 param) | `include/symmath/engine/rules.hpp:93` | 1 | `/**` Conta as regras do conjunto. |
| `symmath::RuleSet::with_rule` (RuleSet · 1 param) | `include/symmath/engine/rules.hpp:82` | 1 | `/**` Devolve um conjunto novo com uma regra acrescentada. |
| `symmath::TransformResult::failed` (bool · 0 param) | `include/symmath/engine/rules.hpp:208` | 1 | `/**` Indica se o resultado de transformação registrou uma falha tipada. |
| `symmath::algebraic_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:109` | 1 | `/**` Cria o conjunto padrão de regras algébricas de identidade. |
| `symmath::alternative` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:105` | 1 | `/**` Cria um padrão alternativo de várias ramificações. |
| `symmath::any` (Pattern · 0 param) | `include/symmath/engine/patterns.hpp:80` | 1 | `/**` Cria o padrão curinga que casa qualquer expressão. |
| `symmath::apply_at_levels` (Expression · 3 param) | `include/symmath/engine/patterns.hpp:361` | 2 | `/**` Troca a cabeça dos nós nos níveis endereçados, preservando os operandos. |
| `symmath::apply_fn` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:262` | 1 | `/**` Troca a cabeça de uma lista pelos argumentos fornecidos pelo termo funcional. |
| `symmath::apply_term` (ExprFunction · 1 param) | `include/symmath/engine/composition.hpp:48` | 1 | `/**` Embrulha um termo simbólico como função executável em C++. |
| `symmath::apply_term_report` (CompositionOutcome · 2 param) | `include/symmath/engine/composition.hpp:338` | 2 | `/**` Aplica um termo simbólico a um argumento com canal nomeado de teto beta. |
| `symmath::at_depth` (LevelSpec · 1 param) | `include/symmath/engine/traversal.hpp:32` | 1 | `/**` Cria uma especificação de níveis para uma profundidade exata. |
| `symmath::complex_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:129` | 1 | `/**` Cria o conjunto padrão de regras de números complexos. |
| `symmath::compose` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:76` | 2 | `/**` Encadeia passos à esquerda, aplicando cada passo ao resultado anterior. |
| `symmath::compose_functions` (ExprFunction · 2 param) | `include/symmath/engine/composition.hpp:85` | 1 | `/**` Compõe duas funções como valor executável. |
| `symmath::compose_report` (CompositionOutcome · 2 param) | `include/symmath/engine/composition.hpp:317` | 2 | `/**` Encadeia passos à esquerda com canal nomeado de recusa. |
| `symmath::conditional` (Pattern · 2 param) | `include/symmath/engine/patterns.hpp:99` | 1 | `/**` Cria um padrão filtrado por um predicado identificado. |
| `symmath::declared_operations` (std::vector<Operation> · 0 param) | `include/symmath/engine/status.hpp:133` | 1 | `/**` Lista as operações públicas declaradas no catálogo. |
| `symmath::default_limits` (ResourceLimits · 0 param) | `include/symmath/engine/limits.hpp:83` | 1 | `/**` Devolve os limites padrão de recursos vigentes. |
| `symmath::evaluation_strategy_name` (const char* · 1 param) | `include/symmath/engine/definitions.hpp:39` | 1 | `/**` Devolve o nome textual de uma estratégia de avaliação. |
| `symmath::every_level` (LevelSpec · 0 param) | `include/symmath/engine/traversal.hpp:21` | 1 | `/**` Cria uma especificação de níveis para todos os níveis, excluindo a raiz. |
| `symmath::except` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:149` | 1 | `/**` Cria um padrão que casa qualquer expressão exceto aquelas que casam com uma exceção. |
| `symmath::except` (Pattern · 2 param) | `include/symmath/engine/patterns.hpp:156` | 1 | `/**` Cria um padrão que casa um padrão interno exceto quando uma exceção também casa. |
| `symmath::first_level` (LevelSpec · 0 param) | `include/symmath/engine/traversal.hpp:37` | 1 | `/**` Cria uma especificação de níveis para o primeiro nível, excluindo a raiz. |
| `symmath::fixed_point` (Expression · 2 param) | `include/symmath/engine/composition.hpp:136` | 1 | `/**` Itera uma função até estabilizar em um ponto fixo ou esgotar os tetos. |
| `symmath::fixed_point_report` (CompositionOutcome · 2 param) | `include/symmath/engine/composition.hpp:184` | 2 | `/**` Itera uma função até o ponto fixo com canal estruturado de parada. |
| `symmath::fold_left` (Expression · 3 param) | `include/symmath/engine/composition.hpp:126` | 2 | `/**` Acumula elementos com uma operação binária na ordem da lista. |
| `symmath::fold_left_report` (CompositionOutcome · 3 param) | `include/symmath/engine/composition.hpp:350` | 2 | `/**` Acumula elementos com uma operação binária e canal nomeado de recusa. |
| `symmath::format` (std::string · 1 param) | `include/symmath/engine/patterns.hpp:294` | 1 | `/**` Formata um resultado de casamento como texto estável de diagnóstico. |
| `symmath::headed` (Pattern · 2 param) | `include/symmath/engine/patterns.hpp:130` | 1 | `/**` Cria um padrão com cabeça e argumentos posicionais. |
| `symmath::including_root` (LevelSpec · 0 param) | `include/symmath/engine/traversal.hpp:26` | 1 | `/**` Cria uma especificação de níveis para todos os níveis, incluindo a raiz. |
| `symmath::is_debug_stub_build` (bool · 0 param) | `include/symmath/engine/status.hpp:127` | 1 | `/**` Indica se o build é um build de stub de depuração. |
| `symmath::level_spec_equal` (bool · 2 param) | `include/symmath/engine/traversal.hpp:45` | 1 | `/**` Compara duas especificações de níveis estruturalmente. |
| `symmath::limit_exceeded_name` (const char* · 1 param) | `include/symmath/engine/limits.hpp:76` | 1 | `/**` Devolve o nome textual de um motivo de limite excedido. |
| `symmath::literal` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:136` | 1 | `/**` Cria um padrão que casa somente por igualdade estrutural com uma expressão concreta. |
| `symmath::map_at_levels` (std::optional<Expression> · 3 param) | `include/symmath/engine/composition.hpp:67` | 1 | `/**` Aplica uma função somente nos níveis endereçados por uma especificação de níveis. |
| `symmath::map_list` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:232` | 1 | `/**` Aplica uma função a cada elemento de um nó List. |
| `symmath::map_term` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:253` | 1 | `/**` Aplica um termo funcional simbólico a cada elemento de um nó List. |
| `symmath::map_terms` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:58` | 1 | `/**` Aplica uma função a cada termo da AST. |
| `symmath::map_thread` (std::optional<Expression> · 2 param) | `include/symmath/engine/composition.hpp:154` | 2 | `/**` Aplica uma função nas posições correspondentes de várias listas. |
| `symmath::match` (bool · 2 param) | `include/symmath/engine/patterns.hpp:303` | 1 | `/**` Testa se um padrão casa na raiz de uma expressão. |
| `symmath::match_q` (bool · 2 param) | `include/symmath/engine/patterns.hpp:317` | 1 | `/**` Testa se um padrão casa, reservado para padrões com predicado. |
| `symmath::match_with_bindings` (MatchResult · 2 param) | `include/symmath/engine/patterns.hpp:310` | 1 | `/**` Casa um padrão em uma expressão e devolve as ligações coletadas. |
| `symmath::named` (Pattern · 2 param) | `include/symmath/engine/patterns.hpp:143` | 1 | `/**` Cria um padrão que casa um padrão interno e liga o candidato inteiro a um nome. |
| `symmath::nest` (Expression · 3 param) | `include/symmath/engine/composition.hpp:95` | 1 | `/**` Aplica uma função um número de vezes à expressão. |
| `symmath::nest_list` (std::vector<Expression> · 3 param) | `include/symmath/engine/composition.hpp:105` | 2 | `/**` Aplica uma função repetidamente e devolve todas as etapas em ordem. |
| `symmath::nest_list_report` (CompositionOutcome · 4 param) | `include/symmath/engine/composition.hpp:329` | 2 | `/**` Aplica uma função repetidamente com histórico e canal nomeado de parada. |
| `symmath::nest_while` (Expression · 3 param) | `include/symmath/engine/composition.hpp:116` | 2 | `/**` Aplica uma função enquanto um predicado se mantém verdadeiro sobre o estado corrente. |
| `symmath::nest_while_report` (CompositionOutcome · 3 param) | `include/symmath/engine/composition.hpp:195` | 3 | `/**` Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada. |
| `symmath::of_type` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:86` | 1 | `/**` Cria um padrão que casa somente nós de um tipo. |
| `symmath::operation_is_stub` (bool · 1 param) | `include/symmath/engine/status.hpp:146` | 1 | `/**` Indica se uma operação do catálogo é um stub sem implementação matemática. |
| `symmath::operation_name` (const char* · 1 param) | `include/symmath/engine/status.hpp:139` | 1 | `/**` Devolve o nome textual de uma operação do catálogo. |
| `symmath::operator\|` (RuleSet · 2 param) | `include/symmath/engine/rules.hpp:150` | 1 | `/**` Une dois conjuntos de regras usando o operador de barra. |
| `symmath::optional` (Pattern · 2 param) | `include/symmath/engine/patterns.hpp:112` | 1 | `/**` Cria um padrão de parte opcional com valor de reserva. |
| `symmath::over_memory_estimate` (bool · 2 param) | `include/symmath/engine/limits.hpp:34` | 1 | `/**` Indica se uma forma excede o orçamento de memória estimado. |
| `symmath::pattern_equal` (bool · 2 param) | `include/symmath/engine/patterns.hpp:205` | 1 | `/**` Compara dois padrões puramente por estrutura, ignorando predicados. |
| `symmath::pattern_equality` (PatternEquality · 2 param) | `include/symmath/engine/patterns.hpp:224` | 1 | `/**` Compara dois padrões distinguindo igualdade, diferença e indeterminação por predicado anônimo. |
| `symmath::pattern_equality_name` (const char* · 1 param) | `include/symmath/engine/patterns.hpp:217` | 1 | `/**` Devolve o nome textual de um resultado de comparação de padrões. |
| `symmath::pattern_kind_name` (const char* · 1 param) | `include/symmath/engine/patterns.hpp:48` | 1 | `/**` Devolve o nome textual de uma espécie de padrão. |
| `symmath::polynomial_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:114` | 1 | `/**` Cria o conjunto padrão de regras polinomiais. |
| `symmath::rational_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:119` | 1 | `/**` Cria o conjunto padrão de regras racionais. |
| `symmath::repeated` (Pattern · 5 param) | `include/symmath/engine/patterns.hpp:193` | 2 | `/**` Cria um padrão que repete um elemento entre limites de contagem. |
| `symmath::replace_all` (Expression · 2 param) | `include/symmath/engine/patterns.hpp:337` | 2 | `/**` Reescreve uma expressão em profundidade pelas regras dadas, até estabilizar. |
| `symmath::replace_at_levels` (Expression · 3 param) | `include/symmath/engine/patterns.hpp:371` | 3 | `/**` Reescreve uma expressão pelas regras dadas somente nos níveis endereçados. |
| `symmath::replace_part` (Result<Expression> · 3 param) | `include/symmath/engine/patterns.hpp:348` | 2 | `/**` Substitui a parte endereçada por um índice tipado. |
| `symmath::rewrite` (RewriteOutcome · 2 param) | `include/symmath/engine/definitions.hpp:179` | 1 | `/**` Reescreve uma expressão pelas definições de uma tabela com opções padrão. |
| `symmath::rewrite` (RewriteOutcome · 3 param) | `include/symmath/engine/definitions.hpp:187` | 2 | `/**` Reescreve uma expressão pelas definições de uma tabela com opções explícitas. |
| `symmath::rewrite` (RewriteOutcome · 4 param) | `include/symmath/engine/definitions.hpp:198` | 2 | `/**` Reescreve uma expressão pelas definições de uma tabela em níveis explícitos. |
| `symmath::rule_delayed` (RewriteRule · 3 param) | `include/symmath/engine/definitions.hpp:61` | 2 | `/**` Cria uma regra atrasada cujo lado direito é construído a cada casamento. |
| `symmath::rule_immediate` (RewriteRule · 3 param) | `include/symmath/engine/definitions.hpp:52` | 1 | `/**` Cria uma regra imediata cujo lado direito já é um valor pronto. |
| `symmath::satisfying` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:123` | 1 | `/**` Cria um padrão filtrado somente por um predicado identificado. |
| `symmath::select_subexpressions` (std::vector<Expression> · 2 param) | `include/symmath/engine/composition.hpp:145` | 2 | `/**` Filtra as subexpressões que satisfazem um predicado, em pré-ordem. |
| `symmath::select_subexpressions` (std::vector<Expression> · 2 param) | `include/symmath/engine/composition.hpp:282` | 2 | `/**` Filtra subexpressões por padrão estrutural, em pré-ordem. |
| `symmath::sequence` (Pattern · 5 param) | `include/symmath/engine/patterns.hpp:166` | 2 | `/**` Cria um padrão de sequência com elemento, limites e ligação opcional. |
| `symmath::sequence_any` (Pattern · 0 param) | `include/symmath/engine/patterns.hpp:117` | 1 | `/**` Cria o padrão de sequência zero ou mais elementos. |
| `symmath::sequence_one_or_more` (Pattern · 3 param) | `include/symmath/engine/patterns.hpp:175` | 1 | `/**` Cria um padrão de sequência de uma ou mais repetições de um elemento. |
| `symmath::sequence_zero_or_more` (Pattern · 3 param) | `include/symmath/engine/patterns.hpp:183` | 1 | `/**` Cria um padrão de sequência de zero ou mais repetições de um elemento. |
| `symmath::set_default_limits` (void · 1 param) | `include/symmath/engine/limits.hpp:90` | 1 | `/**` Substitui os limites padrão de recursos vigentes. |
| `symmath::special_function_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:134` | 1 | `/**` Cria o conjunto padrão de regras de funções especiais. |
| `symmath::stop_reason_name` (const char* · 1 param) | `include/symmath/engine/rules.hpp:187` | 1 | `/**` Devolve o nome textual de um motivo de parada do motor de regras. |
| `symmath::symmath_version` (const char* · 0 param) | `include/symmath/engine/status.hpp:122` | 1 | `/**` Devolve a versão textual do SymMath. |
| `symmath::transform` (TransformResult · 2 param) | `include/symmath/engine/rules.hpp:218` | 1 | `/**` Transforma uma expressão com regras e opções padrão. |
| `symmath::transform` (TransformResult · 3 param) | `include/symmath/engine/rules.hpp:226` | 2 | `/**` Transforma uma expressão com regras e opções explícitas. |
| `symmath::transform` (TransformResult · 4 param) | `include/symmath/engine/rules.hpp:237` | 2 | `/**` Transforma uma expressão com regras, opções e hipóteses do chamador. |
| `symmath::transformation_rules` (RuleSet · 1 param) | `include/symmath/engine/rules.hpp:156` | 1 | `/**` Concatena vários conjuntos de regras em ordem determinística. |
| `symmath::trigonometric_rules` (RuleSet · 0 param) | `include/symmath/engine/rules.hpp:124` | 1 | `/**` Cria o conjunto padrão de regras trigonométricas. |
| `symmath::try_apply_fn` (bool · 3 param) | `include/symmath/engine/composition.hpp:272` | 2 | `/**` Aplica um termo funcional a uma lista com canal nomeado de recusa. |
| `symmath::try_map_list` (bool · 4 param) | `include/symmath/engine/composition.hpp:243` | 2 | `/**` Aplica uma função a cada elemento de um nó List com canal nomeado. |
| `symmath::try_map_thread` (bool · 4 param) | `include/symmath/engine/composition.hpp:208` | 3 | `/**` Aplica uma função nas posições correspondentes de várias listas com canal nomeado. |
| `symmath::try_select_subexpressions` (bool · 4 param) | `include/symmath/engine/composition.hpp:221` | 3 | `/**` Filtra subexpressões por predicado com canal nomeado de recusa. |
| `symmath::try_select_subexpressions` (bool · 4 param) | `include/symmath/engine/composition.hpp:294` | 3 | `/**` Filtra subexpressões por padrão estrutural com canal nomeado de recusa. |
| `symmath::union_of` (RuleSet · 2 param) | `include/symmath/engine/rules.hpp:143` | 1 | `/**` Une dois conjuntos de regras sem duplicar identidades. |
| `symmath::variable` (Pattern · 1 param) | `include/symmath/engine/patterns.hpp:92` | 1 | `/**` Cria um padrão que captura uma subárvore sob um nome. |

## Internal (179)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `MatchResult::bind` (void · 2 param) | `src/engine/patterns.cpp:495` | 4 | ⚠️ **sem doc** |
| `MatchResult::bound` (std::optional<Expression> · 1 param) | `src/engine/patterns.cpp:507` | 5 | ⚠️ **sem doc** |
| `MatchResult::has` (bool · 1 param) | `src/engine/patterns.cpp:500` | 6 | ⚠️ **sem doc** |
| `MatchResult::made_from` (MatchResult · 1 param) | `src/engine/patterns.cpp:516` | 6 | `//` Construção do MatchResult casado: fábrica pública feita sob medida para o motor de |
| `ResourceLimits::exceeds` (bool · 1 param) | `src/engine/limits.cpp:36` | 1 | ⚠️ **sem doc** |
| `ResourceLimits::exceeds_memory` (bool · 1 param) | `src/engine/limits.cpp:38` | 3 | ⚠️ **sem doc** |
| `ResourceLimits::exceeds_memory_estimate` (bool · 1 param) | `src/engine/limits.cpp:42` | 3 | ⚠️ **sem doc** |
| `RewriteTable::rules_for` (std::vector<RewriteRule> · 1 param) | `src/engine/definitions.cpp:193` | 5 | ⚠️ **sem doc** |
| `RewriteTable::with_rule` (RewriteTable · 2 param) | `src/engine/definitions.cpp:180` | 12 | ⚠️ **sem doc** |
| `RuleSet::with_rule` (RuleSet · 1 param) | `src/engine/rules.cpp:491` | 5 | ⚠️ **sem doc** |
| `symmath::add_zero_rule` (Rule · 0 param) | `src/engine/rules.cpp:267` | 1 | `/**` Cria a regra que remove zeros de uma soma. |
| `symmath::algebraic_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:497` | 3 | ↪ doc na declaração (header) |
| `symmath::aligned_lengths` (bool · 1 param) | `src/engine/composition.cpp:101` | 9 | `/**` Testa se todos os operandos têm o mesmo número de argumentos. |
| `symmath::all_lists` (bool · 1 param) | `src/engine/composition.cpp:83` | 5 | `/**` Testa se todos os operandos são nós List. |
| `symmath::alpha_rename` (Expression · 2 param) | `src/engine/term_apply.cpp:96` | 6 | `/**` Renomeia um parâmetro para um token gerado determinístico, registrando o novo símbolo. |
| `symmath::alternative` (Pattern · 1 param) | `src/engine/patterns.cpp:93` | 6 | ↪ doc na declaração (header) |
| `symmath::any` (Pattern · 0 param) | `src/engine/patterns.cpp:64` | 5 | ↪ doc na declaração (header) |
| `symmath::apply_at_levels` (Expression · 3 param) | `src/engine/patterns.cpp:710` | 6 | ↪ doc na declaração (header) |
| `symmath::apply_definitions` (std::optional<Expression> · 4 param) | `src/engine/definitions.cpp:47` | 16 | `/**` Aplica as regras do assunto de um nó na ordem de inserção da tabela. |
| `symmath::apply_fn` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:651` | 5 | ↪ doc na declaração (header) |
| `symmath::apply_term` (ExprFunction · 1 param) | `src/engine/composition.cpp:326` | 8 | ↪ doc na declaração (header) |
| `symmath::apply_term_report` (CompositionOutcome · 2 param) | `src/engine/composition.cpp:335` | 18 | ↪ doc na declaração (header) |
| `symmath::beta_once` (Expression · 1 param) | `src/engine/term_apply.cpp:180` | 13 | `/**` Executa uma única rodada beta sobre uma aplicação, somente com cabeça Lambda de aridade exata. |
| `symmath::beta_reduce` (Expression · 1 param) | `src/engine/term_apply.cpp:242` | 3 | ↪ doc na declaração (header) |
| `symmath::beta_reduce` (Expression · 1 param) | `src/engine/term_apply.hpp:24` | 1 | `/**` Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas. |
| `symmath::beta_run` (BetaRun · 1 param) | `src/engine/term_apply.cpp:215` | 24 | `/**` Reduz uma aplicação beta até estabilizar ou até o teto interno de rodadas. |
| `symmath::bind_consistent` (bool · 3 param) | `src/engine/patterns.cpp:254` | 7 | `/**` Registra uma ligação somente se for consistente com as já coletadas. |
| `symmath::collect` (std::vector<RewriteRule> · 1 param) | `src/engine/patterns.cpp:635` | 3 | `/**` Converte uma lista inicial de regras em vetor. |
| `symmath::collect_free_into` (void · 3 param) | `src/engine/term_apply.cpp:44` | 20 | `/**` Coleta os símbolos livres de uma expressão, respeitando parâmetros de Lambda. |
| `symmath::collect_matching` (void · 3 param) | `src/engine/composition.cpp:56` | 7 | `/**` Coleta em pré-ordem as subexpressões que satisfazem um predicado. |
| `symmath::collect_pattern_matches` (void · 3 param) | `src/engine/composition.cpp:71` | 6 | `/**` Coleta em pré-ordem as subexpressões que casam com um padrão. |
| `symmath::commit` (RewriteOutcome · 4 param) | `src/engine/definitions.cpp:98` | 7 | `/**` Consolida um outcome de reescrita com auditoria e status da passada. |
| `symmath::complex_real_rule` (Rule · 0 param) | `src/engine/rules.cpp:399` | 8 | `/**` Cria a regra que reduz complexo de parte imaginária zero ao número real. |
| `symmath::complex_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:511` | 1 | ↪ doc na declaração (header) |
| `symmath::compose` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:383` | 8 | ↪ doc na declaração (header) |
| `symmath::compose_core` (CompositionOutcome · 2 param) | `src/engine/composition.cpp:234` | 31 | `/**` Encadeia passos à esquerda com canal estruturado de recusa. |
| `symmath::compose_functions` (ExprFunction · 2 param) | `src/engine/composition.cpp:392` | 5 | ↪ doc na declaração (header) |
| `symmath::compose_report` (CompositionOutcome · 2 param) | `src/engine/composition.cpp:496` | 4 | ↪ doc na declaração (header) |
| `symmath::conditional` (Pattern · 2 param) | `src/engine/patterns.cpp:84` | 8 | ↪ doc na declaração (header) |
| `symmath::contains_extended_value` (bool · 1 param) | `src/engine/rules.cpp:172` | 8 | `/**` Testa se alguma parte de uma árvore é um valor estendido. |
| `symmath::contains_negative_power` (bool · 1 param) | `src/engine/rules.cpp:148` | 18 | `/**` Testa se alguma potência em uma árvore tem expoente negativo literal ou dobrado. |
| `symmath::count_fixed` (std::size_t · 2 param) | `src/engine/patterns.cpp:348` | 6 | `/**` Conta quantos padrões posicionais, não-sequência, vêm a partir de uma posição. |
| `symmath::declared_operations` (std::vector<Operation> · 0 param) | `src/engine/status.cpp:34` | 28 | ↪ doc na declaração (header) |
| `symmath::default_limits` (ResourceLimits · 0 param) | `src/engine/limits.cpp:25` | 1 | ↪ doc na declaração (header) |
| `symmath::definition_table` (RewriteTable · 1 param) | `src/engine/definitions.cpp:204` | 6 | `/**` Monta uma tabela de definições a partir de pares símbolo-regra, na ordem dada. |
| `symmath::drop_from_mul` (RuleFunction · 1 param) | `src/engine/rules.cpp:243` | 11 | `/**` Cria uma função de regra que remove de um Mul os fatores iguais a uma unidade dada. |
| `symmath::effective_name` (Identifier · 1 param) | `src/engine/patterns.cpp:297` | 14 | `/**` Obtém o nome capturável efetivo de um padrão, encaminhando padrões compostos. |
| `symmath::evaluation_strategy_name` (const char* · 1 param) | `src/engine/definitions.cpp:151` | 8 | ↪ doc na declaração (header) |
| `symmath::except` (Pattern · 1 param) | `src/engine/patterns.cpp:145` | 6 | ↪ doc na declaração (header) |
| `symmath::except` (Pattern · 2 param) | `src/engine/patterns.cpp:152` | 7 | ↪ doc na declaração (header) |
| `symmath::finish` (void · 3 param) | `src/engine/rules.cpp:474` | 4 | `/**` Preenche o motivo de parada e a falha de um resultado de transformação. |
| `symmath::first_rewrite` (std::optional<Expression> · 2 param) | `src/engine/patterns.cpp:548` | 10 | `/**` Aplica a primeira regra que casa em um nó, avaliando o lado direito somente em casamento. |
| `symmath::fixed_point` (Expression · 2 param) | `src/engine/composition.cpp:512` | 3 | ↪ doc na declaração (header) |
| `symmath::fixed_point_core` (CompositionOutcome · 2 param) | `src/engine/composition.cpp:131` | 38 | `/**` Itera uma função até o ponto fixo com canal estruturado de parada. |
| `symmath::fixed_point_report` (CompositionOutcome · 2 param) | `src/engine/composition.cpp:516` | 3 | ↪ doc na declaração (header) |
| `symmath::fold_left` (Expression · 3 param) | `src/engine/composition.cpp:423` | 6 | ↪ doc na declaração (header) |
| `symmath::fold_left_core` (CompositionOutcome · 3 param) | `src/engine/composition.cpp:438` | 57 | `/**` Acumula elementos com uma operação binária e canal estruturado de recusa. |
| `symmath::fold_left_report` (CompositionOutcome · 3 param) | `src/engine/composition.cpp:506` | 5 | ↪ doc na declaração (header) |
| `symmath::fold_rational_chain` (std::optional<Rational> · 2 param) | `src/engine/rules.cpp:53` | 13 | `/**` Dobra uma cadeia aditiva ou multiplicativa de constantes racionais exatas. |
| `symmath::fold_rational_power` (std::optional<Rational> · 1 param) | `src/engine/rules.cpp:72` | 21 | `/**` Dobra uma potência racional exata de base e expoente inteiros. |
| `symmath::folded_constant_value` (std::optional<Rational> · 1 param) | `src/engine/rules.cpp:45` | 1 | `//` [BATCH-engine-diag / SHC-207] Fold-aware constant evaluation for anchor tests. Measured gap before |
| `symmath::folded_constant_value` (std::optional<Rational> · 1 param) | `src/engine/rules.cpp:100` | 16 | `/**` Avalia uma expressão constante racional exata por literal ou dobra exata de Add, Mul e Pow. |
| `symmath::format` (std::string · 1 param) | `src/engine/patterns.cpp:717` | 14 | ↪ doc na declaração (header) |
| `symmath::free_symbols_of` (std::vector<Identifier> · 1 param) | `src/engine/term_apply.cpp:70` | 5 | `/**` Coleta os símbolos livres de uma expressão. |
| `symmath::head_identifier` (Identifier · 1 param) | `src/engine/patterns.cpp:234` | 12 | `/**` Obtém a identidade da cabeça de um termo, quando ele carrega uma. |
| `symmath::head_swap` (Expression · 2 param) | `src/engine/patterns.cpp:624` | 5 | `/**` Troca a cabeça de um nó pelo termo dado, preservando os operandos. |
| `symmath::headed` (Pattern · 2 param) | `src/engine/patterns.cpp:122` | 7 | ↪ doc na declaração (header) |
| `symmath::id_in` (bool · 2 param) | `src/engine/term_apply.cpp:31` | 5 | `/**` Testa se um identificador pertence a uma lista de identificadores. |
| `symmath::indexed_ord` (Result<long long> · 2 param) | `src/engine/patterns.cpp:671` | 22 | `/**` Resolve um índice tipado para o ordinal pré-ordem da parte selecionada. |
| `symmath::integer_literal` (bool · 2 param) | `src/engine/rules.cpp:123` | 11 | `/**` Testa se uma expressão é um literal inteiro de valor dado, dobrando constantes quando preciso. |
| `symmath::is_debug_stub_build` (bool · 0 param) | `src/engine/status.cpp:32` | 1 | `//` [META-LEGACY] Semantica honesta: NAO ha mais esqueleto fiel algum no catalogo apos os |
| `symmath::is_sequence_part` (bool · 1 param) | `src/engine/patterns.cpp:338` | 3 | `/**` Testa se um padrão é uma parte de sequência dentro de uma lista de padrões. |
| `symmath::is_zero` (bool · 1 param) | `src/engine/rules.cpp:140` | 1 | `/**` Testa se uma expressão vale zero. |
| `symmath::level_spec_equal` (bool · 2 param) | `src/engine/traversal.cpp:6` | 3 | ↪ doc na declaração (header) |
| `symmath::limit_exceeded_name` (const char* · 1 param) | `src/engine/limits.cpp:14` | 10 | ↪ doc na declaração (header) |
| `symmath::list_size` (std::size_t · 1 param) | `src/engine/composition.cpp:94` | 1 | `/**` Conta os argumentos de um operando. |
| `symmath::literal` (Pattern · 1 param) | `src/engine/patterns.cpp:130` | 6 | ↪ doc na declaração (header) |
| `symmath::map_at_levels` (std::optional<Expression> · 3 param) | `src/engine/composition.cpp:358` | 24 | ↪ doc na declaração (header) |
| `symmath::map_list` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:621` | 6 | ↪ doc na declaração (header) |
| `symmath::map_list_core` (bool · 4 param) | `src/engine/composition.cpp:601` | 17 | `/**` Aplica uma função a cada elemento de um nó List, com motivo de recusa nomeado. |
| `symmath::map_term` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:640` | 10 | ↪ doc na declaração (header) |
| `symmath::map_terms` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:354` | 3 | ↪ doc na declaração (header) |
| `symmath::map_thread` (std::optional<Expression> · 2 param) | `src/engine/composition.cpp:560` | 7 | ↪ doc na declaração (header) |
| `symmath::map_thread_classify` (bool · 2 param) | `src/engine/composition.cpp:118` | 5 | `/**` Classifica os operandos de MapThread e nomeia a recusa, quando houver. |
| `symmath::match` (bool · 2 param) | `src/engine/patterns.cpp:529` | 3 | ↪ doc na declaração (header) |
| `symmath::match_alternative` (bool · 3 param) | `src/engine/patterns.cpp:281` | 10 | `/**` Testa um padrão alternativo tentado ramificação a ramificação. |
| `symmath::match_arguments` (bool · 3 param) | `src/engine/patterns.cpp:432` | 4 | `/**` Casa uma lista de padrões contra uma lista de argumentos, em ordem. |
| `symmath::match_node` (bool · 3 param) | `src/engine/patterns.cpp:272` | 1 | ⚠️ **sem doc** |
| `symmath::match_node` (bool · 3 param) | `src/engine/patterns.cpp:444` | 46 | `/**` Casa um padrão contra um nó, coletando ligações consistentes. |
| `symmath::match_optional` (bool · 3 param) | `src/engine/patterns.cpp:319` | 13 | `/**` Testa um padrão de parte opcional, usando o fallback quando o interno não casa. |
| `symmath::match_parts` (bool · 5 param) | `src/engine/patterns.cpp:355` | 2 | ⚠️ **sem doc** |
| `symmath::match_parts` (bool · 5 param) | `src/engine/patterns.cpp:412` | 12 | `/**` Casa padrões posicionais contra argumentos, com backtracking nas partes de sequência. |
| `symmath::match_q` (bool · 2 param) | `src/engine/patterns.cpp:534` | 3 | `//` Variante consultiva: mesma semântica de match, com os predicados do padrão avaliados. |
| `symmath::match_sequence_part` (bool · 5 param) | `src/engine/patterns.cpp:368` | 34 | `/**` Casa uma parte de sequência com backtracking sobre contagens, respeitando limites. |
| `symmath::match_with_bindings` (MatchResult · 2 param) | `src/engine/patterns.cpp:523` | 5 | ↪ doc na declaração (header) |
| `symmath::mul_one_rule` (Rule · 0 param) | `src/engine/rules.cpp:302` | 1 | `/**` Cria a regra que remove fatores iguais a 1 de um produto. |
| `symmath::mul_zero_rule` (Rule · 0 param) | `src/engine/rules.cpp:274` | 23 | `/**` Cria a regra que zera um produto com fator zero, recusando polos e valores estendidos nos demais fatores. |
| `symmath::named` (Pattern · 2 param) | `src/engine/patterns.cpp:137` | 7 | ↪ doc na declaração (header) |
| `symmath::nest` (Expression · 3 param) | `src/engine/composition.cpp:398` | 6 | ↪ doc na declaração (header) |
| `symmath::nest_list` (std::vector<Expression> · 3 param) | `src/engine/composition.cpp:405` | 7 | ↪ doc na declaração (header) |
| `symmath::nest_list_core` (CompositionOutcome · 4 param) | `src/engine/composition.cpp:275` | 48 | `/**` Aplica uma função repetidamente com histórico e canal estruturado de parada. |
| `symmath::nest_list_report` (CompositionOutcome · 4 param) | `src/engine/composition.cpp:501` | 4 | ↪ doc na declaração (header) |
| `symmath::nest_while` (Expression · 3 param) | `src/engine/composition.cpp:413` | 4 | ↪ doc na declaração (header) |
| `symmath::nest_while_core` (CompositionOutcome · 3 param) | `src/engine/composition.cpp:178` | 30 | `/**` Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada. |
| `symmath::nest_while_report` (CompositionOutcome · 3 param) | `src/engine/composition.cpp:418` | 4 | ↪ doc na declaração (header) |
| `symmath::of_type` (Pattern · 1 param) | `src/engine/patterns.cpp:70` | 6 | ↪ doc na declaração (header) |
| `symmath::operation_is_stub` (bool · 1 param) | `src/engine/status.cpp:167` | 25 | ↪ doc na declaração (header) |
| `symmath::operation_name` (const char* · 1 param) | `src/engine/status.cpp:63` | 104 | ↪ doc na declaração (header) |
| `symmath::operator\|` (RuleSet · 2 param) | `src/engine/rules.cpp:532` | 1 | ↪ doc na declaração (header) |
| `symmath::optional` (Pattern · 2 param) | `src/engine/patterns.cpp:100` | 7 | ↪ doc na declaração (header) |
| `symmath::over_memory_estimate` (bool · 2 param) | `src/engine/limits.cpp:47` | 4 | `//`  |
| `symmath::over_node_budget` (bool · 2 param) | `src/engine/rules.cpp:485` | 3 | `/**` Testa se uma contagem de nós excede o teto de nós das opções. |
| `symmath::pattern_equal` (bool · 2 param) | `src/engine/patterns.cpp:188` | 13 | `//` Comparação estrutural: ignora totalmente os predicados (closures nao sao |
| `symmath::pattern_equality` (PatternEquality · 2 param) | `src/engine/patterns.cpp:202` | 11 | ↪ doc na declaração (header) |
| `symmath::pattern_equality_name` (const char* · 1 param) | `src/engine/patterns.cpp:214` | 8 | ↪ doc na declaração (header) |
| `symmath::pattern_kind_name` (const char* · 1 param) | `src/engine/patterns.cpp:45` | 18 | ↪ doc na declaração (header) |
| `symmath::polynomial_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:501` | 1 | ↪ doc na declaração (header) |
| `symmath::positive_count` (bool · 1 param) | `src/engine/composition.cpp:37` | 4 | `/**` Valida uma contagem de aplicações, recusando contagem negativa. |
| `symmath::pow_one_rule` (Rule · 0 param) | `src/engine/rules.cpp:308` | 8 | `/**` Cria a regra que reduz potência de expoente 1 à base. |
| `symmath::pow_zero_rule` (Rule · 0 param) | `src/engine/rules.cpp:322` | 11 | `/**` Cria a regra que reduz potência de expoente 0 a 1 somente com base comprovadamente não-nula. |
| `symmath::predicate_holds` (bool · 2 param) | `src/engine/patterns.cpp:268` | 3 | `/**` Testa se um predicado de padrão está presente e é verdadeiro para um candidato. |
| `symmath::proven_nonzero_base` (bool · 2 param) | `src/engine/rules.cpp:188` | 5 | `/**` Testa se uma base é comprovadamente não-nula por literal ou hipótese. |
| `symmath::rational_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:503` | 1 | ↪ doc na declaração (header) |
| `symmath::reciprocal_cancel_rule` (Rule · 0 param) | `src/engine/rules.cpp:339` | 22 | `/**` Cria a regra que cancela um fator com sua potência de expoente -1 no mesmo produto. |
| `symmath::repeated` (Pattern · 5 param) | `src/engine/patterns.cpp:180` | 4 | ⚠️ **sem doc** |
| `symmath::replace_all` (Expression · 2 param) | `src/engine/patterns.cpp:641` | 3 | ↪ doc na declaração (header) |
| `symmath::replace_at_levels` (Expression · 3 param) | `src/engine/patterns.cpp:705` | 4 | ↪ doc na declaração (header) |
| `symmath::replace_at_position` (Expression · 3 param) | `src/engine/patterns.cpp:655` | 9 | `/**` Substitui somente a posição pré-ordem indicada de uma expressão. |
| `symmath::replace_or_append` (void · 3 param) | `src/engine/term_apply.cpp:82` | 6 | `/**` Substitui o valor de uma ligação existente ou acrescenta uma nova ligação. |
| `symmath::replace_part` (Result<Expression> · 3 param) | `src/engine/patterns.cpp:696` | 8 | ↪ doc na declaração (header) |
| `symmath::rewrite` (RewriteOutcome · 2 param) | `src/engine/definitions.cpp:211` | 4 | ↪ doc na declaração (header) |
| `symmath::rewrite` (RewriteOutcome · 3 param) | `src/engine/definitions.cpp:216` | 6 | ↪ doc na declaração (header) |
| `symmath::rewrite` (RewriteOutcome · 4 param) | `src/engine/definitions.cpp:223` | 4 | ↪ doc na declaração (header) |
| `symmath::rewrite_pass` (Expression · 3 param) | `src/engine/patterns.cpp:566` | 6 | `/**` Executa uma passada de reescrita nos níveis dados, uma reescrita por nó. |
| `symmath::rewrite_to_stable` (Expression · 3 param) | `src/engine/patterns.cpp:581` | 35 | `/**` Reescreve iteradamente até estabilizar, acotada por tetos de iteração e nós. |
| `symmath::rule_delayed` (RewriteRule · 3 param) | `src/engine/definitions.cpp:170` | 9 | ↪ doc na declaração (header) |
| `symmath::rule_immediate` (RewriteRule · 3 param) | `src/engine/definitions.cpp:160` | 9 | ↪ doc na declaração (header) |
| `symmath::run_pass` (Expression · 5 param) | `src/engine/definitions.cpp:74` | 13 | `/**` Executa uma passada de reescrita sobre uma árvore nos níveis dados. |
| `symmath::run_pass` (Expression · 5 param) | `src/engine/rules.cpp:456` | 11 | `/**` Executa uma passada de transformação sobre uma árvore, em pré-ordem incluindo a raiz. |
| `symmath::run_rewrites` (RewriteOutcome · 4 param) | `src/engine/definitions.cpp:115` | 33 | `/**` Executa reescritas iteradas até estabilizar, ciclo ou teto. |
| `symmath::satisfying` (Pattern · 1 param) | `src/engine/patterns.cpp:114` | 7 | ↪ doc na declaração (header) |
| `symmath::select_subexpressions` (std::vector<Expression> · 2 param) | `src/engine/composition.cpp:520` | 6 | ↪ doc na declaração (header) |
| `symmath::select_subexpressions` (std::vector<Expression> · 2 param) | `src/engine/composition.cpp:542` | 5 | `//` [DEC-FUT-03] Face por PADRAO ESTRUTURAL: reusa o traversal pre-order acima + match() real de |
| `symmath::sequence` (Pattern · 5 param) | `src/engine/patterns.cpp:160` | 11 | ⚠️ **sem doc** |
| `symmath::sequence_any` (Pattern · 0 param) | `src/engine/patterns.cpp:108` | 5 | ↪ doc na declaração (header) |
| `symmath::sequence_one_or_more` (Pattern · 3 param) | `src/engine/patterns.cpp:172` | 3 | ⚠️ **sem doc** |
| `symmath::sequence_zero_or_more` (Pattern · 3 param) | `src/engine/patterns.cpp:176` | 3 | ⚠️ **sem doc** |
| `symmath::set_default_limits` (void · 1 param) | `src/engine/limits.cpp:27` | 1 | ↪ doc na declaração (header) |
| `symmath::special_function_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:513` | 5 | ↪ doc na declaração (header) |
| `symmath::special_zero_rule` (Rule · 3 param) | `src/engine/rules.cpp:415` | 3 | `/**` Cria uma regra de valor especial em zero, exigindo exatamente um argumento. |
| `symmath::step_node` (std::optional<Expression> · 4 param) | `src/engine/rules.cpp:436` | 10 | `/**` Aplica a primeira regra que produz em um nó, registrando o id vencedor. |
| `symmath::stop_reason_name` (const char* · 1 param) | `src/engine/rules.cpp:540` | 13 | ↪ doc na declaração (header) |
| `symmath::subject_of` (std::optional<Identifier> · 1 param) | `src/engine/definitions.cpp:26` | 12 | `/**` Obtém o assunto de despacho de um nó, quando ele carrega identidade de usuário. |
| `symmath::subst_lambda` (Expression · 2 param) | `src/engine/term_apply.cpp:112` | 23 | `/**` Substitui no corpo de um Lambda, renomeando parâmetros em colisão ou marcando-os como sombra. |
| `symmath::subst_node` (Expression · 2 param) | `src/engine/term_apply.cpp:103` | 1 | ⚠️ **sem doc** |
| `symmath::subst_node` (Expression · 2 param) | `src/engine/term_apply.cpp:143` | 15 | `/**` Substitui em um nó, respeitando sombras, ligações e Lambdas aninhados. |
| `symmath::substitution` (Expression · 3 param) | `src/engine/term_apply.cpp:166` | 7 | `/**` Substitui um parâmetro por um valor em uma expressão, evitando captura. |
| `symmath::symmath_version` (const char* · 0 param) | `src/engine/status.cpp:26` | 1 | `//` [META-LEGACY] Bump 0.2.0-skeleton -> 0.3.0: a era das features completas (solver-engine, |
| `symmath::term_apply` (std::optional<Expression> · 2 param) | `src/engine/term_apply.cpp:246` | 11 | ↪ doc na declaração (header) |
| `symmath::term_apply` (std::optional<Expression> · 2 param) | `src/engine/term_apply.hpp:33` | 1 | `/**` Aplica um termo funcional a um argumento e reduz o que for reduzível. |
| `symmath::term_apply_outcome` (TermApplyOutcome · 2 param) | `src/engine/term_apply.cpp:258` | 15 | ↪ doc na declaração (header) |
| `symmath::term_apply_outcome` (TermApplyOutcome · 2 param) | `src/engine/term_apply.hpp:54` | 1 | `/**` Aplica um termo funcional a um argumento com canal nomeado de teto beta. |
| `symmath::transform` (TransformResult · 2 param) | `src/engine/rules.cpp:560` | 4 | ↪ doc na declaração (header) |
| `symmath::transform` (TransformResult · 3 param) | `src/engine/rules.cpp:565` | 4 | ↪ doc na declaração (header) |
| `symmath::transform` (TransformResult · 4 param) | `src/engine/rules.cpp:570` | 50 | ↪ doc na declaração (header) |
| `symmath::transformation_rules` (RuleSet · 1 param) | `src/engine/rules.cpp:534` | 5 | ↪ doc na declaração (header) |
| `symmath::trig_zero_rule` (Rule · 3 param) | `src/engine/rules.cpp:391` | 3 | `/**` Cria uma regra trigonométrica de valor em zero, aceitando Fn com mais de um argumento. |
| `symmath::trigonometric_rules` (RuleSet · 0 param) | `src/engine/rules.cpp:505` | 5 | ↪ doc na declaração (header) |
| `symmath::try_apply_fn` (bool · 3 param) | `src/engine/composition.cpp:657` | 16 | ↪ doc na declaração (header) |
| `symmath::try_map_list` (bool · 4 param) | `src/engine/composition.cpp:628` | 11 | ↪ doc na declaração (header) |
| `symmath::try_map_thread` (bool · 4 param) | `src/engine/composition.cpp:568` | 15 | ↪ doc na declaração (header) |
| `symmath::try_select_subexpressions` (bool · 4 param) | `src/engine/composition.cpp:527` | 11 | ↪ doc na declaração (header) |
| `symmath::try_select_subexpressions` (bool · 4 param) | `src/engine/composition.cpp:548` | 11 | ↪ doc na declaração (header) |
| `symmath::union_of` (RuleSet · 2 param) | `src/engine/rules.cpp:521` | 10 | `//` Deduplicacao por RuleId: mantem a PRIMEIRA ocorrencia de cada id. Duas closures com o mesmo |
| `symmath::variable` (Pattern · 1 param) | `src/engine/patterns.cpp:77` | 6 | ↪ doc na declaração (header) |
| `symmath::without` (std::optional<std::vector<Expression>> · 2 param) | `src/engine/rules.cpp:200` | 9 | `/**` Remove os elementos que satisfazem um predicado de remoção. |
| `symmath::without` (— · 2 param) | `src/engine/rules.cpp:230` | 1 | ⚠️ **sem doc** |
| `symmath::zero_anchor_rule` (Rule · 4 param) | `src/engine/rules.cpp:371` | 12 | `/**` Cria uma regra de valor-âncora para funções de um argumento, como trigonométricas e especiais. |
| `symmath::zip_positions` (Expression · 3 param) | `src/engine/composition.cpp:216` | 10 | `/**` Aplica uma função nas posições correspondentes de várias listas, por posição. |
