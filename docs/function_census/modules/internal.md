# Modulo: internal — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 551 funcoes · 365 definicoes · 519 com `///` · 25 sem doc.

## Internal (551)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `AtomInterner::atom_less` (bool · 2 param) | `src/internal/poly_canon.cpp:1816` | 4 | `/**` Compara dois identificadores pela ordem léxica de suas chaves. |
| `AtomInterner::find` (std::optional<AtomId> · 1 param) | `src/internal/poly_canon.cpp:1797` | 3 | `/**` Busca o identificador de uma chave sem inserí-la. |
| `AtomInterner::global` (AtomInterner& · 0 param) | `src/internal/poly_canon.cpp:1769` | 4 | `/**` Devolve a instância global do interner de átomos. |
| `AtomInterner::intern` (AtomId · 1 param) | `src/internal/poly_canon.cpp:1780` | 11 | `/**` Interne a chave, inserindo-a se ausente, e devolve seu identificador estável. |
| `AtomInterner::key_of` (const std::string& · 1 param) | `src/internal/poly_canon.cpp:1807` | 4 | `/**` Devolve o texto da chave correspondente a um identificador. |
| `Buffer::character` (void · 1 param) | `src/internal/text.cpp:182` | 1 | `/**` Acrescenta um caractere ao buffer. |
| `Buffer::fixed` (void · 2 param) | `src/internal/text.cpp:131` | 8 | `/**` Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato. |
| `Buffer::integer` (void · 1 param) | `src/internal/text.cpp:23` | 18 | `/**` Acrescenta um inteiro de long long ao buffer em decimal. |
| `Buffer::integer` (void · 1 param) | `src/internal/text.cpp:45` | 5 | `/**` Acrescenta um Integer arbitrário ao buffer em decimal. |
| `Buffer::rational` (void · 1 param) | `src/internal/text.cpp:54` | 9 | `/**` Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d". |
| `Buffer::size` (std::size_t · 0 param) | `src/internal/text.cpp:200` | 1 | `/**` Conta os caracteres acumulados no buffer. |
| `Buffer::str` (const std::string& · 0 param) | `src/internal/text.cpp:188` | 1 | `/**` Devolve o texto acumulado no buffer. |
| `Buffer::take` (std::string · 0 param) | `src/internal/text.cpp:194` | 1 | `/**` Transfere o texto acumulado, esvaziando o buffer. |
| `Buffer::view` (void · 1 param) | `src/internal/text.cpp:177` | 1 | `/**` Acrescenta a vista de texto ao buffer. |
| `__cxa_demangle` ("" char * · 4 param) | `src/internal/embedded_eh_shim.cpp:19` | 4 | `/**` Recusa o demangling de símbolos Itanium devolvendo ausência honesta. |
| `symmath::AtomInterner::atom_less` (bool · 2 param) | `src/internal/atom_intern.hpp:87` | 1 | `/**` Compara dois identificadores pela ordem léxica de suas chaves. |
| `symmath::AtomInterner::find` (std::optional<AtomId> · 1 param) | `src/internal/atom_intern.hpp:73` | 1 | `/**` Busca o identificador de uma chave sem inserí-la. |
| `symmath::AtomInterner::global` (AtomInterner& · 0 param) | `src/internal/atom_intern.hpp:58` | 1 | `/**` Devolve a instância global do interner de átomos. |
| `symmath::AtomInterner::intern` (AtomId · 1 param) | `src/internal/atom_intern.hpp:66` | 1 | `/**` Interne a chave, inserindo-a se ausente, e devolve seu identificador estável. |
| `symmath::AtomInterner::key_of` (const std::string& · 1 param) | `src/internal/atom_intern.hpp:81` | 1 | `/**` Devolve o texto da chave correspondente a um identificador. |
| `symmath::adopt` (NodePtr · 1 param) | `src/internal/node_build.cpp:19` | 1 | `/**` Adota um handle mutável de nó para a forma const sem recontar referências. |
| `symmath::adopt` (NodePtr · 1 param) | `src/internal/node_build.hpp:19` | 1 | `/**` Adota um handle mutável de nó para a forma const sem recontar referências. |
| `symmath::append_args_key` (bool · 4 param) | `src/internal/poly_canon.cpp:139` | 2 | ⚠️ **sem doc** |
| `symmath::append_args_key` (bool · 4 param) | `src/internal/poly_canon.cpp:282` | 5 | `/**` Escreve a chave injetiva de uma expressão, tentando folha e, se preciso, a forma de nó composto. |
| `symmath::append_leaf_key` (bool · 2 param) | `src/internal/poly_canon.cpp:146` | 103 | `/**` Escreve a chave injetiva de uma folha (Rational, Symbol, Constant, Numeric ou Extended) no buffer. |
| `symmath::append_node_fn_key` (bool · 4 param) | `src/internal/poly_canon.cpp:254` | 23 | `/**` Escreve a chave injetiva estrutural de um nó composto, recursivamente sobre seus filhos. |
| `symmath::append_numeric_bits` (void · 2 param) | `src/internal/poly_canon.cpp:128` | 10 | `/**` Anexa os 16 dígitos hex fixos dos bits de um double ao buffer de chave. |
| `symmath::ast_arg_at` (Expression · 2 param) | `src/internal/ast_args.hpp:44` | 5 | `/**` Devolve o operando direto na posição indicada. |
| `symmath::ast_arg_count` (std::size_t · 1 param) | `src/internal/ast_args.hpp:34` | 4 | `/**` Conta os operandos diretos de uma expressão. |
| `symmath::atom_id_of` (std::optional<AtomId> · 1 param) | `src/internal/atom_intern.hpp:110` | 1 | `/**` Busca o identificador de uma chave na instância global sem inserí-la. |
| `symmath::atom_id_of` (std::optional<AtomId> · 1 param) | `src/internal/poly_canon.cpp:1833` | 1 | `/**` Busca o identificador de uma chave na instância global sem inserí-la. |
| `symmath::atom_intern` (AtomId · 1 param) | `src/internal/atom_intern.hpp:99` | 1 | `/**` Interne a chave na instância global e devolve seu identificador estável. |
| `symmath::atom_intern` (AtomId · 1 param) | `src/internal/poly_canon.cpp:1826` | 1 | `/**` Interne a chave na instância global e devolve seu identificador estável. |
| `symmath::atom_key_before` (bool · 2 param) | `src/internal/atom_intern.hpp:104` | 1 | `/**` Testa se a chave de um identificador internado precede estritamente a de outro. |
| `symmath::atom_key_before` (bool · 2 param) | `src/internal/poly_canon.cpp:1852` | 3 | `/**` Testa se a chave de um identificador internado precede estritamente a de outro. |
| `symmath::atom_key_less` (bool · 2 param) | `src/internal/atom_intern.hpp:121` | 1 | `/**` Compara dois identificadores internados pela ordem léxica de suas chaves. |
| `symmath::atom_key_less` (bool · 2 param) | `src/internal/poly_canon.cpp:1846` | 1 | `/**` Compara dois identificadores internados pela ordem léxica de suas chaves. |
| `symmath::atom_key_of` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:71` | 1 | ⚠️ **sem doc** |
| `symmath::atom_key_of` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:221` | 7 | `/**` Devolve a chave-átomo injetiva de uma expressão, tentando folha, compósito e potência. |
| `symmath::atom_key_text` (const std::string& · 1 param) | `src/internal/atom_intern.hpp:116` | 1 | `/**` Devolve o texto da chave correspondente a um identificador internado. |
| `symmath::atom_key_text` (const std::string& · 1 param) | `src/internal/poly_canon.cpp:1840` | 1 | `/**` Devolve o texto da chave correspondente a um identificador internado. |
| `symmath::atom_poly` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.cpp:438` | 11 | `/**` Normaliza uma folha Symbol, Constant ou Fn como polinômio de um único monômio de coeficiente 1. |
| `symmath::base_is_zero_literal` (bool · 1 param) | `src/internal/poly_canon.cpp:1367` | 4 | `/**` Testa se uma base é o literal racional zero. |
| `symmath::bernoulli_number` (Rational · 1 param) | `src/internal/special_values.cpp:35` | 10 | `/**` Calcula o número de Bernoulli B_n exato por Akiyama–Tanigawa. |
| `symmath::beta_rational_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.cpp:148` | 37 | `/**` Avalia a função beta em racionais inteiros positivos ou meios inteiros dentro de um teto. |
| `symmath::beta_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:495` | 10 | `/**` Avalia Beta(a, b) em a, b racionais. |
| `symmath::binder_free_slots` (std::vector<std::size_t> · 1 param) | `src/internal/binders.hpp:152` | 10 | `//` Índices de filhos LIVRES (topo, exceto Sum/Product, cujos livres são os |
| `symmath::binder_of` (bool · 3 param) | `src/internal/ast_args.cpp:343` | 112 | `//` Binder de Sum/Product/Integral/Series: devolve o símbolo ligado, o índice do |
| `symmath::binomial_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:466` | 26 | `/**` Avalia C(n,k) exato para inteiros 0<=k<=n<=2000. |
| `symmath::bound_between` (bool · 2 param) | `src/internal/conditional_rules.cpp:42` | 3 | `/**` Testa se hipóteses declaram uma variável estritamente entre -1 e 1. |
| `symmath::bounded_by` (bool · 4 param) | `src/internal/conditional_rules.cpp:25` | 12 | `/**` Testa se hipóteses declaram uma variável estritamente entre dois limites. |
| `symmath::calculus_binder` (bool · 2 param) | `src/internal/binders.hpp:21` | 127 | ⚠️ **sem doc** |
| `symmath::candidate_impl` (std::optional<Expression> · 2 param) | `src/internal/simplify_candidate.cpp:32` | 117 | `/**` Produz a candidata menor para simplificação por recursão bottom-up e despacho ordenado por família de regra. |
| `symmath::canon_atom_key` (std::optional<std::string> · 2 param) | `src/internal/poly_canon.cpp:1051` | 10 | `/**` Calcula a chave-átomo textual de um átomo expressional (Symbol, Constant ou Fn). |
| `symmath::canon_atom_key` (std::optional<std::string> · 2 param) | `src/internal/poly_canon.hpp:225` | 1 | `/**` Calcula a chave-átomo injetiva de um átomo expressional (Symbol, Constant ou Fn). |
| `symmath::canon_budget_spend` (bool · 2 param) | `src/internal/poly_canon.cpp:29` | 5 | `/**` Desconta unidades do orçamento de trabalho canônico. |
| `symmath::canon_budget_spend` (bool · 2 param) | `src/internal/poly_canon.hpp:76` | 1 | `/**` Desconta unidades do orçamento de trabalho canônico. |
| `symmath::canon_flatten` (void · 3 param) | `src/internal/poly_canon.cpp:1126` | 8 | `/**` Achata somente nós com o head indicado (Add para termos, Mul para fatores), recursivamente. |
| `symmath::canon_flatten` (void · 3 param) | `src/internal/poly_canon.hpp:239` | 1 | `/**` Achata somente nós com o head indicado (Add para termos, Mul para fatores), recursivamente. |
| `symmath::canon_flatten_range` (std::optional<std::vector<Expression>> · 4 param) | `src/internal/poly_canon.cpp:1159` | 9 | `/**` Achata somente nós com o head indicado, abortando cedo quando o número de folhas excede `max`. |
| `symmath::canon_flatten_range` (std::optional<std::vector<Expression>> · 4 param) | `src/internal/poly_canon.hpp:245` | 3 | `/**` Achata somente nós com o head indicado, abortando cedo quando o número de folhas excede `max`. |
| `symmath::canon_is_zero` (bool · 1 param) | `src/internal/poly_canon.cpp:635` | 5 | `/**` Testa se um polinômio canônico é identicamente nulo. |
| `symmath::canon_is_zero` (bool · 1 param) | `src/internal/poly_canon.hpp:115` | 1 | `/**` Testa se um polinômio canônico é identicamente nulo. |
| `symmath::canon_poly_add` (CanonPoly · 2 param) | `src/internal/poly_canon.cpp:785` | 10 | `/**` Soma dois polinômios canônicos, somando coeficientes de monômios comuns e removendo zeros. |
| `symmath::canon_poly_add` (CanonPoly · 2 param) | `src/internal/poly_canon.hpp:150` | 1 | `/**` Soma dois polinômios canônicos, somando coeficientes de monômios comuns. |
| `symmath::canon_poly_div` (— · 3 param) | `src/internal/poly_canon.cpp:1100` | 11 | ⚠️ **sem doc** |
| `symmath::canon_poly_div` (— · 3 param) | `src/internal/poly_canon.hpp:291` | 1 | ⚠️ **sem doc** |
| `symmath::canon_poly_lead_mono` (std::optional<MonoKey> · 1 param) | `src/internal/poly_canon.cpp:847` | 7 | `/**` Devolve o termo líder de um polinômio canônico, o máximo MonoKey na ordem léxica. |
| `symmath::canon_poly_lead_mono` (std::optional<MonoKey> · 1 param) | `src/internal/poly_canon.hpp:253` | 1 | `/**` Devolve o termo líder de um polinômio canônico, o máximo MonoKey na ordem léxica. |
| `symmath::canon_poly_mul` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.cpp:811` | 29 | `/**` Multiplica dois polinômios canônicos distributivamente, descontando orçamento por par de monômios. |
| `symmath::canon_poly_mul` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.hpp:159` | 2 | `/**` Multiplica dois polinômios canônicos distributivamente, descontando orçamento. |
| `symmath::canon_poly_sub` (CanonPoly · 2 param) | `src/internal/poly_canon.cpp:800` | 6 | `/**` Subtrai dois polinômios canônicos pela aritmética privada. |
| `symmath::canon_poly_sub` (CanonPoly · 2 param) | `src/internal/poly_canon.hpp:154` | 1 | `/**` Subtrai dois polinômios canônicos, subtraindo coeficientes de monômios comuns. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.cpp:645` | 4 | `/**` Normaliza uma expressão como polinômio sob as hipóteses dadas. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 4 param) | `src/internal/poly_canon.cpp:654` | 4 | `/**` Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 5 param) | `src/internal/poly_canon.cpp:663` | 116 | `/**` Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.hpp:126` | 2 | `/**` Normaliza uma expressão como polinômio sob as hipóteses dadas. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 4 param) | `src/internal/poly_canon.hpp:133` | 2 | `/**` Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo. |
| `symmath::canon_polynomial` (std::optional<CanonPoly> · 5 param) | `src/internal/poly_canon.hpp:143` | 3 | `/**` Variante opt-in: potências de expoente RACIONAL não inteiro (ex.: x^(1/2), x^(-1), 2^(1/2)) |
| `symmath::canon_rat_add` (Rational · 2 param) | `src/internal/poly_canon.cpp:1019` | 1 | `/**` Soma dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_add` (Rational · 2 param) | `src/internal/poly_canon.hpp:196` | 1 | `/**` Soma dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_div` (std::optional<Rational> · 2 param) | `src/internal/poly_canon.cpp:1042` | 4 | `/**` Divide dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_div` (std::optional<Rational> · 2 param) | `src/internal/poly_canon.hpp:219` | 1 | `/**` Divide dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_expr` (Expression · 1 param) | `src/internal/poly_canon.cpp:1116` | 4 | `/**` Converte um Rational exato para a forma Expression canônica. |
| `symmath::canon_rat_expr` (Expression · 1 param) | `src/internal/poly_canon.hpp:214` | 1 | `/**` Converte um Rational exato para a forma Expression canônica. |
| `symmath::canon_rat_form_from_poly` (CanonRatForm · 1 param) | `src/internal/poly_canon.cpp:1625` | 3 | `/**` Eleva um polinômio canônico a forma racional com denominador 1. |
| `symmath::canon_rat_form_from_poly` (CanonRatForm · 1 param) | `src/internal/poly_canon.hpp:335` | 1 | `/**` Eleva um polinômio canônico a forma racional com denominador 1. |
| `symmath::canon_rat_form_is_zero` (bool · 1 param) | `src/internal/poly_canon.cpp:1619` | 1 | `/**` Testa se uma forma racional canônica é identicamente zero. |
| `symmath::canon_rat_form_is_zero` (bool · 1 param) | `src/internal/poly_canon.hpp:330` | 1 | `/**` Testa se uma forma racional canônica é identicamente zero. |
| `symmath::canon_rat_functions_equal` (bool · 4 param) | `src/internal/poly_canon.cpp:1672` | 10 | `/**` Prova a equivalência de duas expressões por produto cruzado de suas formas racionais normalizadas. |
| `symmath::canon_rat_functions_equal` (bool · 4 param) | `src/internal/poly_canon.hpp:323` | 2 | `/**` Prova a equivalência de duas expressões por produto cruzado de suas formas racionais normalizadas. |
| `symmath::canon_rat_mul` (Rational · 2 param) | `src/internal/poly_canon.cpp:1036` | 1 | `/**` Multiplica dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_mul` (Rational · 2 param) | `src/internal/poly_canon.hpp:209` | 1 | `/**` Multiplica dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_neg` (Rational · 1 param) | `src/internal/poly_canon.cpp:1031` | 1 | `/**` Nega um racional pela aritmética canônica única. |
| `symmath::canon_rat_neg` (Rational · 1 param) | `src/internal/poly_canon.hpp:205` | 1 | `/**` Nega um racional pela aritmética canônica única. |
| `symmath::canon_rat_sub` (Rational · 2 param) | `src/internal/poly_canon.cpp:1024` | 3 | `/**` Subtrai dois racionais pela aritmética canônica única. |
| `symmath::canon_rat_sub` (Rational · 2 param) | `src/internal/poly_canon.hpp:201` | 1 | `/**` Subtrai dois racionais pela aritmética canônica única. |
| `symmath::canon_rational_form` (std::optional<CanonRatForm> · 3 param) | `src/internal/poly_canon.cpp:1599` | 5 | `/**` Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos. |
| `symmath::canon_rational_form` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1609` | 5 | `/**` Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo. |
| `symmath::canon_rational_form` (std::optional<CanonRatForm> · 3 param) | `src/internal/poly_canon.hpp:307` | 3 | `/**` Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos. |
| `symmath::canon_rational_form` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.hpp:315` | 3 | `/**` Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo. |
| `symmath::canon_render` (std::optional<Expression> · 3 param) | `src/internal/poly_canon.cpp:1209` | 21 | `/**` Renderiza um polinômio canônico concreto de forma determinística, na ordem indicada. |
| `symmath::canon_render` (std::optional<Expression> · 3 param) | `src/internal/poly_canon.hpp:283` | 2 | `/**` Renderiza um polinômio canônico concreto de forma determinística, na ordem indicada. |
| `symmath::canon_tower_read` (— · 2 param) | `src/internal/poly_canon.cpp:1067` | 8 | ⚠️ **sem doc** |
| `symmath::canon_tower_read` (— · 2 param) | `src/internal/poly_canon.hpp:232` | 1 | ⚠️ **sem doc** |
| `symmath::canonically_is` (bool · 2 param) | `src/internal/special_values.cpp:20` | 9 | `/**` Testa se uma expressão é canonicamente igual a um inteiro dado. |
| `symmath::capacity` (std::size_t flat_hash_map<Value>:: · 0 param) | `src/internal/flat_hash_map.cpp:58` | 2 | `/**` Conta os slots alocados da tabela. |
| `symmath::collapse_circular` (std::optional<Expression> · 3 param) | `src/internal/square_collapse.cpp:73` | 8 | `/**` Colapsa um par circular sin²/cos² com coeficientes unitários. |
| `symmath::collapse_hit` (std::optional<Expression> · 3 param) | `src/internal/square_collapse.cpp:102` | 7 | `/**` Colapsa um par de quadrados casados, circular ou hiperbólico. |
| `symmath::collapse_hyper` (std::optional<Expression> · 3 param) | `src/internal/square_collapse.cpp:87` | 9 | `/**` Colapsa um par hiperbólico cosh²/sinh² com coeficientes unitários. |
| `symmath::collapse_terms` (std::optional<std::vector<Expression>> · 2 param) | `src/internal/square_collapse.cpp:152` | 16 | `/**` Colapsa pares sin²/cos² e sinh²/cosh² em um vetor de termos, preservando a ordem dos demais. |
| `symmath::collapse_terms` (std::optional<std::vector<Expression>> · 2 param) | `src/internal/square_collapse.hpp:18` | 2 | `/**` Colapsa pares sin²/cos² e sinh²/cosh² em um vetor de termos, preservando a ordem dos demais. |
| `symmath::collect_exp_term` (void · 3 param) | `src/internal/exp_rules.cpp:27` | 14 | `/**` Coleta um termo de um produto exponencial, separando coeficiente racional de fatores. |
| `symmath::collect_symbol_nodes` (void · 2 param) | `src/internal/ast_args.hpp:55` | 7 | `/**` Emite cada nó Symbol encontrado, em ordem de travessia. |
| `symmath::complex_candidate` (std::optional<Expression> · 1 param) | `src/internal/complex_rules.cpp:32` | 192 | `/**` Devolve uma candidata dobrada para um nó Complex, quando a forma permite. |
| `symmath::complex_candidate` (std::optional<Expression> · 1 param) | `src/internal/complex_rules.hpp:19` | 1 | `/**` Devolve uma candidata dobrada para um nó Complex, quando a forma permite. |
| `symmath::composite_atom_key` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:77` | 12 | `/**` Constrói a chave-átomo injetiva de um nó Add ou Mul, preservando a ordem dos operandos. |
| `symmath::conditional_rule` (std::optional<Expression> · 2 param) | `src/internal/conditional_rules.cpp:148` | 100 | `/**` Despacha regras sob hipóteses para logaritmos e composições função∘inversa. |
| `symmath::conditional_rule` (std::optional<Expression> · 2 param) | `src/internal/conditional_rules.hpp:38` | 2 | `/**` Despacha regras sob hipóteses para logaritmos e composições função∘inversa. |
| `symmath::constant_rational_pow` (std::optional<CanonPoly> · 2 param) | `src/internal/poly_canon.cpp:578` | 14 | `/**` Avalia uma potência de base racional literal e expoente inteiro como polinômio constante exata. |
| `symmath::contains_residual` (bool · 1 param) | `src/internal/ast_args.cpp:561` | 7 | `/**` Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade. |
| `symmath::contains_residual` (bool · 1 param) | `src/internal/ast_args.hpp:131` | 1 | `/**` Testa se uma expressão contém algum resíduo O(...), em qualquer profundidade. |
| `symmath::densepoly::DivWithRemainder::poly_div` (std::optional<DivWithRemainder> · 2 param) | `src/internal/dense_rat_poly.hpp:93` | 1 | `/**` Divide um polinômio denso por outro, com quociente e resto. |
| `symmath::densepoly::DivWithRemainder::poly_exact_quotient` (std::optional<Dense> · 2 param) | `src/internal/dense_rat_poly.hpp:101` | 1 | `/**` Divide um polinômio denso por outro exigindo divisão exata. |
| `symmath::densepoly::cauchy_bound` (std::optional<Rational> · 1 param) | `src/internal/dense_rat_poly.cpp:26` | 9 | `/**` Calcula a cota de Cauchy para as raízes de um polinômio denso. |
| `symmath::densepoly::cauchy_bound` (std::optional<Rational> · 1 param) | `src/internal/dense_rat_poly.hpp:59` | 1 | `/**` Calcula a cota de Cauchy para as raízes de um polinômio denso. |
| `symmath::densepoly::horner` (Rational · 2 param) | `src/internal/dense_rat_poly.cpp:42` | 7 | `/**` Avalia um polinômio denso racional em um ponto exato pelo método de Horner. |
| `symmath::densepoly::horner` (Rational · 2 param) | `src/internal/dense_rat_poly.hpp:43` | 1 | `/**` Avalia um polinômio denso racional em um ponto exato pelo método de Horner. |
| `symmath::densepoly::poly_div` (std::optional<DivWithRemainder> · 2 param) | `src/internal/dense_rat_poly.cpp:194` | 17 | `/**` Divide um polinômio denso por outro, com quociente e resto. |
| `symmath::densepoly::poly_exact_quotient` (std::optional<Dense> · 2 param) | `src/internal/dense_rat_poly.cpp:218` | 6 | `/**` Divide um polinômio denso por outro exigindo divisão exata. |
| `symmath::densepoly::poly_gcd_monic` (Dense · 2 param) | `src/internal/dense_rat_poly.cpp:144` | 43 | `/**` Calcula o máximo divisor comum mônico de dois polinômios densos por Euclides exato. |
| `symmath::densepoly::poly_gcd_monic` (Dense · 2 param) | `src/internal/dense_rat_poly.hpp:83` | 1 | `/**` Calcula o máximo divisor comum mônico de dois polinômios densos por Euclides exato. |
| `symmath::densepoly::ruffini_deflate` (Dense · 2 param) | `src/internal/dense_rat_poly.cpp:57` | 7 | `/**` Deflaciona um polinômio denso por uma raiz, devolvendo o quociente por (x − r). |
| `symmath::densepoly::ruffini_deflate` (Dense · 2 param) | `src/internal/dense_rat_poly.hpp:52` | 1 | `/**` Deflaciona um polinômio denso por uma raiz, devolvendo o quociente por (x − r). |
| `symmath::densepoly::scan_rational_roots` (RootScanResult · 1 param) | `src/internal/dense_rat_poly.cpp:70` | 67 | `/**` Varre todas as raízes racionais de um polinômio denso pelo teorema da raiz racional. |
| `symmath::densepoly::scan_rational_roots` (RootScanResult · 1 param) | `src/internal/dense_rat_poly.hpp:75` | 1 | `/**` Varre todas as raízes racionais de um polinômio denso pelo teorema da raiz racional. |
| `symmath::densepoly::trim_high` (void · 1 param) | `src/internal/dense_rat_poly.hpp:33` | 1 | `/**` Remove os coeficientes de maior grau nulos do final de um polinômio denso. |
| `symmath::derive_atom_id` (std::optional<AtomId> · 3 param) | `src/internal/poly_canon.cpp:292` | 26 | `/**` Deriva o AtomId de uma expressão pela chave estrutural, com memoização por identidade de nó dentro do orçamento. |
| `symmath::detail::bareiss_determinant` (Integer · 1 param) | `src/internal/rat_detail.cpp:411` | 11 | `/**` Calcula o determinante de uma matriz de inteiros pelo algoritmo de Bareiss, sem frações intermediárias. |
| `symmath::detail::bareiss_determinant` (Integer · 1 param) | `src/internal/rat_detail.hpp:134` | 1 | `/**` Calcula o determinante de uma matriz de inteiros pelo algoritmo de Bareiss, sem frações intermediárias. |
| `symmath::detail::bareiss_step` (bool · 4 param) | `src/internal/rat_detail.cpp:385` | 19 | `/**` Executa um passo do algoritmo de Bareiss na coluna k, trocando de linha quando o pivô é zero. |
| `symmath::detail::eliminate_column` (void · 3 param) | `src/internal/rat_detail.cpp:33` | 8 | `/**` Zera a coluna-pivô em todas as demais linhas usando a linha fonte já normalizada. |
| `symmath::detail::exact_rational_exponent` (std::optional<Rational> · 1 param) | `src/internal/nonzero_canon.cpp:17` | 4 | `/**` Lê um expoente como Rational exato, dobrando a aritmética quando necessário. |
| `symmath::detail::exact_rational_exponent` (std::optional<Rational> · 1 param) | `src/internal/nonzero_canon.hpp:35` | 1 | `/**` Lê um expoente como Rational exato, dobrando a aritmética quando necessário. |
| `symmath::detail::exact_sqrt` (std::optional<Rational> · 1 param) | `src/internal/sqrt_detail.cpp:31` | 8 | `/**` Calcula a raiz quadrada exata de um racional, quando existe. |
| `symmath::detail::exact_sqrt` (std::optional<Rational> · 1 param) | `src/internal/sqrt_detail.hpp:19` | 1 | `/**` Calcula a raiz quadrada exata de um racional, quando existe. |
| `symmath::detail::fill_solution_and_nullspace` (void · 3 param) | `src/internal/rat_detail.cpp:56` | 20 | `/**` Preenche a solução particular e a base do núcleo a partir da forma escalonada reduzida aumentada. |
| `symmath::detail::find_pivot_row` (long long · 3 param) | `src/internal/rat_detail.cpp:46` | 5 | `/**` Busca a primeira linha a partir de uma linha inicial com entrada não nula na coluna indicada. |
| `symmath::detail::gauss_of_depth` (std::optional<GaussRat> · 2 param) | `src/internal/gauss_rat.hpp:45` | 29 | `/**` Lê uma expressão como racional gaussiano exato dentro de um limite de profundidade. |
| `symmath::detail::grid_to_matrix` (Matrix · 1 param) | `src/internal/rat_detail.cpp:270` | 6 | `/**` Converte uma grade de racionais de volta para uma matriz de expressões. |
| `symmath::detail::grid_to_matrix` (Matrix · 1 param) | `src/internal/rat_detail.hpp:81` | 1 | `/**` Converte uma grade de racionais de volta para uma matriz de expressões. |
| `symmath::detail::grid_to_vector` (Vector · 1 param) | `src/internal/rat_detail.cpp:281` | 6 | `/**` Converte um vetor de racionais de volta para um vetor de expressões. |
| `symmath::detail::grid_to_vector` (Vector · 1 param) | `src/internal/rat_detail.hpp:86` | 1 | `/**` Converte um vetor de racionais de volta para um vetor de expressões. |
| `symmath::detail::integer_lcm` (Integer · 1 param) | `src/internal/rat_detail.cpp:304` | 6 | `/**` Calcula o mínimo múltiplo comum de uma coleção de inteiros. |
| `symmath::detail::integer_lcm` (Integer · 1 param) | `src/internal/rat_detail.hpp:152` | 1 | `/**` Calcula o mínimo múltiplo comum de uma coleção de inteiros. |
| `symmath::detail::integer_nth_root` (std::optional<Integer> · 3 param) | `src/internal/rat_detail.cpp:204` | 13 | `/**` Calcula a raiz n-ésima exata de um inteiro não negativo por busca binária. |
| `symmath::detail::integer_nth_root` (std::optional<Integer> · 3 param) | `src/internal/rat_detail.hpp:55` | 1 | `/**` Calcula a raiz n-ésima exata de um inteiro não negativo por busca binária. |
| `symmath::detail::isqrt_floor` (Integer · 1 param) | `src/internal/sqrt_detail.cpp:13` | 13 | `/**` Calcula a raiz quadrada inteira por defeito de um Integer não negativo. |
| `symmath::detail::isqrt_floor` (Integer · 1 param) | `src/internal/sqrt_detail.hpp:25` | 1 | `/**` Calcula a raiz quadrada inteira por defeito de um Integer não negativo. |
| `symmath::detail::lagrange_coefficients` (std::vector<Rational> · 2 param) | `src/internal/rat_detail.cpp:466` | 18 | `/**` Calcula os coeficientes da interpolação de Lagrange exata pelos pontos dados. |
| `symmath::detail::lagrange_coefficients` (std::vector<Rational> · 2 param) | `src/internal/rat_detail.hpp:146` | 1 | `/**` Calcula os coeficientes da interpolação de Lagrange exata pelos pontos dados. |
| `symmath::detail::literal_rational_of` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.cpp:92` | 105 | `/**` Lê o valor racional de uma forma fechada em aritmética racional pura (literais, Add/Mul de literais e potências inteiras). |
| `symmath::detail::literal_rational_of` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.hpp:47` | 1 | `/**` Lê o valor racional de uma forma fechada em aritmética racional pura (literais, Add/Mul de literais e potências inteiras). |
| `symmath::detail::multiply_by_linear_factor` (RatVec · 2 param) | `src/internal/rat_detail.cpp:451` | 8 | `/**` Multiplica um polinômio de coeficientes ascendentes por (x − root). |
| `symmath::detail::nonzero_canonical` (Assumption · 1 param) | `src/internal/nonzero_canon.cpp:55` | 3 | `/**` Publica uma condição nonzero inferida sobre o sujeito canônico indicado. |
| `symmath::detail::nonzero_canonical` (Assumption · 1 param) | `src/internal/nonzero_canon.hpp:47` | 1 | `/**` Publica uma condição nonzero inferida sobre o sujeito canônico indicado. |
| `symmath::detail::nonzero_item` (Assumption · 1 param) | `src/internal/nonzero_canon.cpp:63` | 6 | `/**` Constrói um item de condição Nonzero sem canonicalizar o sujeito. |
| `symmath::detail::nonzero_item` (Assumption · 1 param) | `src/internal/nonzero_canon.hpp:53` | 1 | `/**` Constrói um item de condição Nonzero sem canonicalizar o sujeito. |
| `symmath::detail::normalize_pivot_row` (void · 2 param) | `src/internal/rat_detail.cpp:22` | 5 | `/**` Normaliza uma linha pelo pivô, fazendo o pivô valer 1. |
| `symmath::detail::peel_nonzero_subject` (Expression · 1 param) | `src/internal/nonzero_canon.cpp:26` | 24 | `/**` Reduz um sujeito de condição nonzero à sua forma canônica, descendo potências racionais e somas com zero. |
| `symmath::detail::peel_nonzero_subject` (Expression · 1 param) | `src/internal/nonzero_canon.hpp:41` | 1 | `/**` Reduz um sujeito de condição nonzero à sua forma canônica, descendo potências racionais e somas com zero. |
| `symmath::detail::rat_abs` (Rational · 1 param) | `src/internal/rat_detail.cpp:493` | 3 | `/**` Calcula o valor absoluto exato de um racional. |
| `symmath::detail::rat_abs` (Rational · 1 param) | `src/internal/rat_detail.hpp:97` | 1 | `/**` Calcula o valor absoluto exato de um racional. |
| `symmath::detail::rat_determinant` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.cpp:427` | 17 | `/**` Calcula o determinante de uma matriz racional por escalamento pelo MMC dos denominadores e Bareiss. |
| `symmath::detail::rat_determinant` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.hpp:140` | 1 | `/**` Calcula o determinante de uma matriz racional por escalamento pelo MMC dos denominadores e Bareiss. |
| `symmath::detail::rat_gauss_solve` (ExactGauss · 2 param) | `src/internal/rat_detail.cpp:350` | 26 | `/**` Resolve A x = b exatamente sobre racionais, com consistência provada, posto, solução particular e base do núcleo. |
| `symmath::detail::rat_gauss_solve` (ExactGauss · 2 param) | `src/internal/rat_detail.hpp:128` | 1 | `/**` Resolve A x = b exatamente sobre racionais, com consistência provada, posto, solução particular e base do núcleo. |
| `symmath::detail::rat_half` (Rational · 1 param) | `src/internal/rat_detail.cpp:296` | 3 | `/**` Calcula a metade exata de um racional. |
| `symmath::detail::rat_half` (Rational · 1 param) | `src/internal/rat_detail.hpp:107` | 1 | `/**` Calcula a metade exata de um racional. |
| `symmath::detail::rat_rref` (RrefResult · 1 param) | `src/internal/rat_detail.cpp:315` | 30 | `/**` Reduz uma matriz de racionais à forma escalonada reduzida por Gauss-Jordan, escolhendo pivôs por prova de não-nulo. |
| `symmath::detail::rat_rref` (RrefResult · 1 param) | `src/internal/rat_detail.hpp:113` | 1 | `/**` Reduz uma matriz de racionais à forma escalonada reduzida por Gauss-Jordan, escolhendo pivôs por prova de não-nulo. |
| `symmath::detail::rat_sub` (Rational · 2 param) | `src/internal/rat_detail.cpp:291` | 1 | `/**` Subtrai dois racionais pela aritmética canônica única. |
| `symmath::detail::rat_sub` (Rational · 2 param) | `src/internal/rat_detail.hpp:102` | 1 | `/**` Subtrai dois racionais pela aritmética canônica única. |
| `symmath::detail::rational_nth_root` (std::optional<Rational> · 3 param) | `src/internal/rat_detail.cpp:224` | 7 | `/**` Calcula a raiz n-ésima exata de um Rational não negativo, separadamente em numerador e denominador. |
| `symmath::detail::rational_nth_root` (std::optional<Rational> · 3 param) | `src/internal/rat_detail.hpp:63` | 1 | `/**` Calcula a raiz n-ésima exata de um Rational não negativo, separadamente em numerador e denominador. |
| `symmath::detail::try_rational_entry` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.cpp:83` | 4 | `/**` Lê uma expressão como Rational exato, somente quando é um literal Rational. |
| `symmath::detail::try_rational_entry` (std::optional<Rational> · 1 param) | `src/internal/rat_detail.hpp:41` | 1 | `/**` Lê uma expressão como Rational exato, somente quando é um literal Rational. |
| `symmath::detail::try_rational_grid` (std::optional<RatGrid> · 1 param) | `src/internal/rat_detail.cpp:251` | 14 | `/**` Converte uma matriz em grade de racionais exatos. |
| `symmath::detail::try_rational_grid` (std::optional<RatGrid> · 1 param) | `src/internal/rat_detail.hpp:75` | 1 | `/**` Converte uma matriz em grade de racionais exatos. |
| `symmath::detail::try_rational_vector` (std::optional<RatVec> · 1 param) | `src/internal/rat_detail.cpp:236` | 10 | `/**` Converte um vetor de expressões em vetor de racionais exatos. |
| `symmath::detail::try_rational_vector` (std::optional<RatVec> · 1 param) | `src/internal/rat_detail.hpp:69` | 1 | `/**` Converte um vetor de expressões em vetor de racionais exatos. |
| `symmath::digamma_rational_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:190` | 24 | `/**` Avalia a função digama em um racional positivo, para inteiros e meios inteiros dentro de um teto. |
| `symmath::division_step` (bool · 4 param) | `src/internal/poly_canon.cpp:1080` | 14 | `/**` Executa um passo da divisão polinomial, zerando o termo líder do resto com um termo de quociente. |
| `symmath::empty` (bool flat_hash_map<Value>:: · 0 param) | `src/internal/flat_hash_map.cpp:51` | 2 | `/**` Testa se a tabela está vazia. |
| `symmath::exp_arg_add` (Expression · 3 param) | `src/internal/exp_rules.cpp:49` | 29 | `/**` Soma dois expoentes de exponenciais, fundindo termos fatoriais idênticos. |
| `symmath::exp_imaginary_pi_mul_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:566` | 26 | `//` [C-F14] exp(I·q·π) via Euler: cos(qπ) + I·sin(qπ), publicado SOMENTE quando |
| `symmath::exp_power_rule` (std::optional<Expression> · 3 param) | `src/internal/exp_rules.cpp:113` | 13 | `/**` Reescreve (e^t)^r como e^(r·t) quando a forma e as hipóteses permitem. |
| `symmath::exp_power_rule` (std::optional<Expression> · 3 param) | `src/internal/exp_rules.hpp:27` | 2 | `/**` Reescreve (e^t)^r como e^(r·t) quando a forma e as hipóteses permitem. |
| `symmath::exp_product_rule` (std::optional<Expression> · 2 param) | `src/internal/exp_rules.cpp:85` | 20 | `/**` Funde todos os fatores exponenciais de um produto em uma única exponencial. |
| `symmath::exp_product_rule` (std::optional<Expression> · 2 param) | `src/internal/exp_rules.hpp:19` | 1 | `/**` Funde todos os fatores exponenciais de um produto em uma única exponencial. |
| `symmath::exponent_overflow` (bool · 2 param) | `src/internal/poly_canon.cpp:337` | 4 | `/**` Testa se a soma de dois expoentes excede o teto anti-soufflement de monômios. |
| `symmath::extended_fn_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.cpp:758` | 25 | `/**` Devolve o valor de um tipo de função em ±∞, quando tabelado. |
| `symmath::extended_fn_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.hpp:37` | 1 | `/**` Devolve o valor de um tipo de função em ±∞, quando tabelado. |
| `symmath::extended_pow_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.cpp:788` | 11 | `/**` Devolve (±∞) elevado a um expoente racional, quando tabelado. |
| `symmath::extended_pow_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.hpp:43` | 1 | `/**` Devolve (±∞) elevado a um expoente racional, quando tabelado. |
| `symmath::extended_product_value` (std::optional<Expression> · 1 param) | `src/internal/ast_args.cpp:298` | 18 | `/**` Decide se um produto de fatores já dobrados é um infinito real estendido. |
| `symmath::extended_product_value` (std::optional<Expression> · 1 param) | `src/internal/ast_args.hpp:101` | 1 | `/**` Decide se um produto de fatores já dobrados é um infinito real estendido. |
| `symmath::extended_sum_value` (std::optional<Expression> · 1 param) | `src/internal/ast_args.cpp:278` | 14 | `/**` Decide se uma soma de termos já dobrados é um infinito real estendido. |
| `symmath::extended_sum_value` (std::optional<Expression> · 1 param) | `src/internal/ast_args.hpp:94` | 1 | `/**` Decide se uma soma de termos já dobrados é um infinito real estendido. |
| `symmath::extended_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:804` | 14 | `/**` Avalia um nó de função cujo argumento é um infinito real estendido. |
| `symmath::extended_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.hpp:49` | 1 | `/**` Avalia um nó de função cujo argumento é um infinito real estendido. |
| `symmath::factorial_rat` (Rational · 1 param) | `src/internal/special_values.cpp:82` | 5 | `/**` Calcula n! exato em Rational. |
| `symmath::find` (std::optional<Value> flat_hash_map<Value>:: · 1 param) | `src/internal/flat_hash_map.cpp:14` | 7 | `/**` Busca o valor associado à chave sem inseri-lo. |
| `symmath::finite_real_sign` (std::optional<int> · 1 param) | `src/internal/ast_args.cpp:153` | 119 | `/**` Determina o sinal (-1, 0 ou +1) de um termo finito real. |
| `symmath::finite_real_sign` (std::optional<int> · 1 param) | `src/internal/ast_args.hpp:87` | 1 | `/**` Determina o sinal (-1, 0 ou +1) de um termo finito real. |
| `symmath::flat_factors` (std::vector<Expression> · 2 param) | `src/internal/complex_rules.cpp:19` | 5 | `/**` Achata uma expressão pelo head indicado em um vetor de fatores ou termos. |
| `symmath::flat_hash_map::capacity` (std::size_t · 0 param) | `src/internal/flat_hash_map.hpp:79` | 1 | `/**` Conta os slots alocados da tabela. |
| `symmath::flat_hash_map::empty` (bool · 0 param) | `src/internal/flat_hash_map.hpp:64` | 1 | `/**` Testa se a tabela está vazia. |
| `symmath::flat_hash_map::find` (std::optional<Value> · 1 param) | `src/internal/flat_hash_map.hpp:45` | 1 | `/**` Busca o valor associado à chave sem inseri-lo. |
| `symmath::flat_hash_map::flat_hash_map` (— · 0 param) | `src/internal/flat_hash_map.hpp:38` | 1 | `/**` Constrói uma tabela hash vazia. |
| `symmath::flat_hash_map::grow` (void · 0 param) | `src/internal/flat_hash_map.hpp:98` | 1 | `/**` Dobra a capacidade da tabela e reinsere todas as entradas ocupadas. |
| `symmath::flat_hash_map::hash` (std::uint64_t · 1 param) | `src/internal/flat_hash_map.hpp:86` | 1 | `/**` Calcula o hash FNV-1a de 64 bits da chave. |
| `symmath::flat_hash_map::insert` (bool · 2 param) | `src/internal/flat_hash_map.hpp:53` | 1 | `/**` Insere o par somente quando a chave está ausente. |
| `symmath::flat_hash_map::probe` (std::size_t · 1 param) | `src/internal/flat_hash_map.hpp:93` | 1 | `/**` Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem. |
| `symmath::flat_hash_map::size` (std::size_t · 0 param) | `src/internal/flat_hash_map.hpp:59` | 1 | `/**` Conta os pares inseridos na tabela. |
| `symmath::flat_ordered_map::at` (Value& · 1 param) | `src/internal/canon_flat_map.hpp:292` | 5 | `/**` Acessa o valor associado à chave sem inseri-lo. |
| `symmath::flat_ordered_map::at` (const Value& · 1 param) | `src/internal/canon_flat_map.hpp:303` | 5 | `/**` Acessa o valor associado à chave sem inseri-lo, em iteração constante. |
| `symmath::flat_ordered_map::begin` (iterator · 0 param) | `src/internal/canon_flat_map.hpp:117` | 1 | `/**` Devolve um iterador mutável para o primeiro elemento. |
| `symmath::flat_ordered_map::begin` (const_iterator · 0 param) | `src/internal/canon_flat_map.hpp:127` | 1 | `/**` Devolve um iterador constante para o primeiro elemento. |
| `symmath::flat_ordered_map::cbegin` (const_iterator · 0 param) | `src/internal/canon_flat_map.hpp:137` | 1 | `/**` Devolve um iterador constante para o primeiro elemento. |
| `symmath::flat_ordered_map::cend` (const_iterator · 0 param) | `src/internal/canon_flat_map.hpp:142` | 1 | `/**` Devolve um iterador constante um passo além do último elemento. |
| `symmath::flat_ordered_map::clear` (void · 0 param) | `src/internal/canon_flat_map.hpp:106` | 1 | `/**` Remove todos os elementos do mapa ordenado. |
| `symmath::flat_ordered_map::contains` (bool · 1 param) | `src/internal/canon_flat_map.hpp:191` | 1 | `/**` Conta as ocorrências da chave. |
| `symmath::flat_ordered_map::emplace` (std::pair<iterator, bool> · 1 param) | `src/internal/canon_flat_map.hpp:253` | 4 | `/**` Constrói um elemento no mapa a partir de argumentos repassados. |
| `symmath::flat_ordered_map::empty` (bool · 0 param) | `src/internal/canon_flat_map.hpp:92` | 1 | `/**` Testa se o mapa ordenado está vazio. |
| `symmath::flat_ordered_map::end` (iterator · 0 param) | `src/internal/canon_flat_map.hpp:122` | 1 | `/**` Devolve um iterador mutável um passo além do último elemento. |
| `symmath::flat_ordered_map::end` (const_iterator · 0 param) | `src/internal/canon_flat_map.hpp:132` | 1 | `/**` Devolve um iterador constante um passo além do último elemento. |
| `symmath::flat_ordered_map::erase` (size_type · 1 param) | `src/internal/canon_flat_map.hpp:314` | 7 | `/**` Remove o elemento associado à chave, quando presente. |
| `symmath::flat_ordered_map::erase` (iterator · 1 param) | `src/internal/canon_flat_map.hpp:326` | 7 | `/**` Remove o elemento na posição indicada. |
| `symmath::flat_ordered_map::find` (iterator · 1 param) | `src/internal/canon_flat_map.hpp:173` | 3 | `/**` Busca um elemento pela chave, em iteração mutável. |
| `symmath::flat_ordered_map::find` (const_iterator · 1 param) | `src/internal/canon_flat_map.hpp:181` | 5 | `/**` Busca um elemento pela chave, em iteração constante. |
| `symmath::flat_ordered_map::flat_ordered_map` (— · 0 param) | `src/internal/canon_flat_map.hpp:61` | 1 | `/**` Constrói um mapa ordenado vazio. |
| `symmath::flat_ordered_map::flat_ordered_map` (— · 1 param) | `src/internal/canon_flat_map.hpp:66` | 1 | `/**` Constrói um mapa ordenado a partir de uma lista de pares, inserindo cada um na ordem indicada. |
| `symmath::flat_ordered_map::flat_ordered_map` (— · 1 param) | `src/internal/canon_flat_map.hpp:70` | 1 | `/**` Constrói uma cópia de outro mapa ordenado. |
| `symmath::flat_ordered_map::flat_ordered_map` (— · 1 param) | `src/internal/canon_flat_map.hpp:74` | 1 | `/**` Constrói um mapa ordenado transferindo o conteúdo de outro. |
| `symmath::flat_ordered_map::insert` (std::pair<iterator, bool> · 1 param) | `src/internal/canon_flat_map.hpp:241` | 1 | `/**` Insere um par somente quando a chave está ausente. |
| `symmath::flat_ordered_map::insert` (std::pair<iterator, bool> · 1 param) | `src/internal/canon_flat_map.hpp:247` | 1 | `/**` Insere um par por transferência somente quando a chave está ausente. |
| `symmath::flat_ordered_map::insert_impl` (std::pair<iterator, bool> · 1 param) | `src/internal/canon_flat_map.hpp:385` | 8 | `/**` Insere um elemento na posição ordenada correspondente, somente quando a chave está ausente. |
| `symmath::flat_ordered_map::insert_many` (void · 2 param) | `src/internal/canon_flat_map.hpp:263` | 4 | `/**` Insere todos os elementos no intervalo indicado. |
| `symmath::flat_ordered_map::is_at_` (bool · 2 param) | `src/internal/canon_flat_map.hpp:399` | 3 | `/**` Testa se a posição indicada contém um elemento com a chave indicada. |
| `symmath::flat_ordered_map::key_less_` (bool · 2 param) | `src/internal/canon_flat_map.hpp:407` | 1 | `/**` Aplica o comparador do mapa a duas chaves. |
| `symmath::flat_ordered_map::lower_bound` (iterator · 1 param) | `src/internal/canon_flat_map.hpp:216` | 1 | `/**` Devolve o primeiro elemento cuja chave não é menor que a indicada. |
| `symmath::flat_ordered_map::lower_bound` (const_iterator · 1 param) | `src/internal/canon_flat_map.hpp:222` | 3 | `/**` Devolve o primeiro elemento cuja chave não é menor que a indicada, em iteração constante. |
| `symmath::flat_ordered_map::lower_bound_position` (size_type · 1 param) | `src/internal/canon_flat_map.hpp:198` | 12 | `/**` Determina a posição em que uma chave residiria na ordem ordenada. |
| `symmath::flat_ordered_map::operator!=` (bool · 2 param) | `src/internal/canon_flat_map.hpp:351` | 3 | `/**` Testa a desigualdade de dois mapas ordenados. |
| `symmath::flat_ordered_map::operator<` (bool · 2 param) | `src/internal/canon_flat_map.hpp:358` | 9 | `/**` Compara dois mapas ordenados lexicograficamente pela sequência de chaves. |
| `symmath::flat_ordered_map::operator=` (flat_ordered_map& · 1 param) | `src/internal/canon_flat_map.hpp:78` | 1 | `/**` Atribui o conteúdo de outro mapa ordenado a este. |
| `symmath::flat_ordered_map::operator=` (flat_ordered_map& · 1 param) | `src/internal/canon_flat_map.hpp:82` | 1 | `/**` Atribui o conteúdo de outro mapa ordenado a este por transferência. |
| `symmath::flat_ordered_map::operator==` (bool · 2 param) | `src/internal/canon_flat_map.hpp:344` | 3 | `/**` Testa a igualdade de dois mapas ordenados por seus conteúdos. |
| `symmath::flat_ordered_map::operator[]` (Value& · 1 param) | `src/internal/canon_flat_map.hpp:273` | 6 | `/**` Acessa o valor associado à chave, criando-o padrão quando ausente. |
| `symmath::flat_ordered_map::operator[]` (Value& · 1 param) | `src/internal/canon_flat_map.hpp:284` | 1 | `/**` Acessa o valor associado à chave, criando-o padrão quando ausente. |
| `symmath::flat_ordered_map::raw` (std::vector<value_type>& · 0 param) | `src/internal/canon_flat_map.hpp:372` | 1 | `/**` Devolve o armazenamento interno dos pares do mapa. |
| `symmath::flat_ordered_map::raw` (const std::vector<value_type>& · 0 param) | `src/internal/canon_flat_map.hpp:377` | 1 | `/**` Devolve o armazenamento interno dos pares do mapa, em leitura. |
| `symmath::flat_ordered_map::rbegin` (std::reverse_iterator<iterator> · 0 param) | `src/internal/canon_flat_map.hpp:147` | 1 | `/**` Devolve um iterador reverso mutável para o elemento final. |
| `symmath::flat_ordered_map::rbegin` (std::reverse_iterator<const_iterator> · 0 param) | `src/internal/canon_flat_map.hpp:157` | 3 | `/**` Devolve um iterador reverso constante para o elemento final. |
| `symmath::flat_ordered_map::rend` (std::reverse_iterator<iterator> · 0 param) | `src/internal/canon_flat_map.hpp:152` | 1 | `/**` Devolve um iterador reverso mutável um passo além do primeiro elemento. |
| `symmath::flat_ordered_map::rend` (std::reverse_iterator<const_iterator> · 0 param) | `src/internal/canon_flat_map.hpp:164` | 3 | `/**` Devolve um iterador reverso constante um passo além do primeiro elemento. |
| `symmath::flat_ordered_map::reserve` (void · 1 param) | `src/internal/canon_flat_map.hpp:111` | 1 | `/**` Reserva capacidade para pelo menos o número indicado de elementos. |
| `symmath::flat_ordered_map::size` (size_type · 0 param) | `src/internal/canon_flat_map.hpp:102` | 1 | `/**` Conta os elementos do mapa ordenado. |
| `symmath::flat_ordered_map::size_is_zero` (bool · 0 param) | `src/internal/canon_flat_map.hpp:97` | 1 | `/**` Testa se o mapa ordenado está vazio. |
| `symmath::flat_ordered_map::swap` (void · 1 param) | `src/internal/canon_flat_map.hpp:338` | 1 | `/**` Troca os conteúdos de dois mapas ordenados. |
| `symmath::flat_ordered_map::upper_bound` (iterator · 1 param) | `src/internal/canon_flat_map.hpp:230` | 5 | `/**` Devolve o primeiro elemento cuja chave é maior que a indicada. |
| `symmath::flat_ordered_map::~flat_ordered_map` (— · 0 param) | `src/internal/canon_flat_map.hpp:86` | 1 | `/**` Destroi o mapa ordenado. |
| `symmath::flatten_add` (std::vector<Expression> · 1 param) | `src/internal/poly_canon.cpp:1743` | 5 | `/**` Achata somente nós Add de uma expressão. |
| `symmath::flatten_add` (std::vector<Expression> · 1 param) | `src/internal/poly_canon.hpp:265` | 1 | `/**` Achata somente nós Add de uma expressão. |
| `symmath::flatten_mul` (std::vector<Expression> · 1 param) | `src/internal/poly_canon.cpp:1753` | 5 | `/**` Achata somente nós Mul de uma expressão. |
| `symmath::flatten_mul` (std::vector<Expression> · 1 param) | `src/internal/poly_canon.hpp:270` | 1 | `/**` Achata somente nós Mul de uma expressão. |
| `symmath::flatten_range_collect` (bool · 4 param) | `src/internal/poly_canon.cpp:1141` | 11 | `/**` Coleta os elementos achatados de uma expressão com parada precoce quando o número de folhas excederia `max`. |
| `symmath::fn_atom_key` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:94` | 11 | `/**` Constrói a chave-átomo injetiva de um nó Fn, com kind, identidade e chaves dos argumentos. |
| `symmath::fold_imaginary_exponent` (int · 1 param) | `src/internal/poly_canon.cpp:372` | 16 | `/**` Dobra a potência I^e de um monômio fundido em (−1)^(e/2)·I^(e mod 2), removendo I quando o expoente reduz a zero. |
| `symmath::fold_operands` (std::optional<RatZ> · 3 param) | `src/internal/rat_z.cpp:307` | 13 | `/**` Dobra os operandos de um Add ou Mul normalizando cada um como fração canônica. |
| `symmath::fold_power_of_power` (std::optional<Expression> · 3 param) | `src/internal/poly_canon.cpp:492` | 13 | `/**` Dobra (b^m)^q em b^(m·q) somente com positividade declarada de b e expoente combinado inteiro não negativo. |
| `symmath::fold_same_base_powers` (std::vector<Expression> · 2 param) | `src/internal/poly_canon.cpp:1386` | 28 | `/**` Funde grupos de potências da mesma base com expoentes racionais sob positividade declarada da base. |
| `symmath::form_seen` (bool · 2 param) | `src/internal/walk.cpp:186` | 4 | `/**` Testa se uma forma já aparece numa lista de formas por igualdade estrutural. |
| `symmath::form_seen` (bool · 2 param) | `src/internal/walk.hpp:58` | 1 | `/**` Testa se uma forma já aparece numa lista de formas por igualdade estrutural. |
| `symmath::gamma_rational_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:92` | 51 | `/**` Avalia a função gama em um racional, para inteiros e meios inteiros dentro de um teto. |
| `symmath::gamma_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:508` | 9 | `/**` Avalia Gamma em argumento racional. |
| `symmath::gauss_add` (Gauss · 2 param) | `src/internal/gauss_detail.cpp:35` | 3 | `/**` Soma dois pares gaussianos componente a componente. |
| `symmath::gauss_add` (Gauss · 2 param) | `src/internal/gauss_detail.hpp:50` | 1 | `/**` Soma dois pares gaussianos componente a componente. |
| `symmath::gauss_add` (GaussRat · 2 param) | `src/internal/gauss_rat.hpp:27` | 3 | `/**` Soma dois racionais gaussianos componente a componente. |
| `symmath::gauss_div` (std::optional<Gauss> · 2 param) | `src/internal/gauss_detail.cpp:72` | 5 | `/**` Divide dois pares gaussianos em Q(i). |
| `symmath::gauss_div` (std::optional<Gauss> · 2 param) | `src/internal/gauss_detail.hpp:72` | 1 | `/**` Divide dois pares gaussianos em Q(i). |
| `symmath::gauss_inv` (std::optional<Gauss> · 1 param) | `src/internal/gauss_detail.cpp:59` | 8 | `/**` Calcula o inverso exato de um par gaussiano por racionalização. |
| `symmath::gauss_inv` (std::optional<Gauss> · 1 param) | `src/internal/gauss_detail.hpp:66` | 1 | `/**` Calcula o inverso exato de um par gaussiano por racionalização. |
| `symmath::gauss_is_zero` (bool · 1 param) | `src/internal/gauss_detail.cpp:14` | 1 | `/**` Testa se um par gaussiano é o zero de Q(i). |
| `symmath::gauss_is_zero` (bool · 1 param) | `src/internal/gauss_detail.hpp:34` | 1 | `/**` Testa se um par gaussiano é o zero de Q(i). |
| `symmath::gauss_mul` (Gauss · 2 param) | `src/internal/gauss_detail.cpp:49` | 5 | `/**` Multiplica dois pares gaussianos em Q(i). |
| `symmath::gauss_mul` (Gauss · 2 param) | `src/internal/gauss_detail.hpp:60` | 1 | `/**` Multiplica dois pares gaussianos em Q(i). |
| `symmath::gauss_mul` (GaussRat · 2 param) | `src/internal/gauss_rat.hpp:19` | 4 | `/**` Multiplica dois racionais gaussianos em Q(i). |
| `symmath::gauss_neg` (Gauss · 1 param) | `src/internal/gauss_detail.cpp:28` | 3 | `/**` Nega um par gaussiano componente a componente. |
| `symmath::gauss_neg` (Gauss · 1 param) | `src/internal/gauss_detail.hpp:45` | 1 | `/**` Nega um par gaussiano componente a componente. |
| `symmath::gauss_of` (std::optional<GaussRat> · 1 param) | `src/internal/gauss_rat.hpp:83` | 3 | `/**` Lê uma expressão como racional gaussiano exato. |
| `symmath::gauss_pow` (std::optional<Gauss> · 2 param) | `src/internal/gauss_detail.cpp:82` | 10 | `/**` Eleva um par gaussiano a um expoente inteiro não negativo por expoente binário. |
| `symmath::gauss_pow` (std::optional<Gauss> · 2 param) | `src/internal/gauss_detail.hpp:78` | 1 | `/**` Eleva um par gaussiano a um expoente inteiro não negativo por expoente binário. |
| `symmath::gauss_real_if_collapse` (std::optional<Rational> · 1 param) | `src/internal/gauss_detail.cpp:20` | 4 | `/**` Colapsa um par gaussiano real para um racional, quando a parte imaginária é zero. |
| `symmath::gauss_real_if_collapse` (std::optional<Rational> · 1 param) | `src/internal/gauss_detail.hpp:40` | 1 | `/**` Colapsa um par gaussiano real para um racional, quando a parte imaginária é zero. |
| `symmath::gauss_scale` (GaussRat · 2 param) | `src/internal/gauss_rat.hpp:35` | 3 | `/**` Escala um racional gaussiano por um racional. |
| `symmath::gauss_sub` (Gauss · 2 param) | `src/internal/gauss_detail.cpp:42` | 3 | `/**` Subtrai dois pares gaussianos componente a componente. |
| `symmath::gauss_sub` (Gauss · 2 param) | `src/internal/gauss_detail.hpp:55` | 1 | `/**` Subtrai dois pares gaussianos componente a componente. |
| `symmath::gauss_to_expression` (Expression · 1 param) | `src/internal/gauss_rat.hpp:91` | 5 | `/**` Converte um racional gaussiano de volta para a forma expressional. |
| `symmath::grow` (void flat_hash_map<Value>:: · 0 param) | `src/internal/flat_hash_map.cpp:91` | 12 | `/**` Dobra a capacidade da tabela e reinsere todas as entradas ocupadas. |
| `symmath::harmonic_number_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:520` | 29 | `/**` Avalia H(n) inteiro (<=20) e H(k+1/2) exatos. |
| `symmath::has_fn_node` (bool · 1 param) | `src/internal/ast_args.cpp:550` | 6 | `/**` Testa se uma expressão contém algum nó de função, em qualquer profundidade. |
| `symmath::has_fn_node` (bool · 1 param) | `src/internal/ast_args.hpp:125` | 1 | `/**` Testa se uma expressão contém algum nó de função, em qualquer profundidade. |
| `symmath::has_free_symbol` (bool · 1 param) | `src/internal/ast_args.cpp:544` | 1 | `/**` Testa se uma expressão contém algum símbolo livre. |
| `symmath::has_free_symbol` (bool · 1 param) | `src/internal/ast_args.hpp:119` | 1 | `/**` Testa se uma expressão contém algum símbolo livre. |
| `symmath::has_free_symbol_bound` (bool · 2 param) | `src/internal/ast_args.cpp:502` | 32 | ⚠️ **sem doc** |
| `symmath::has_identity_surface` (bool · 1 param) | `src/internal/trig_identities.cpp:120` | 7 | `/**` Testa se alguma folha da expressão é uma função transcendental coberta pelo motor de identidades. |
| `symmath::has_identity_surface` (bool · 1 param) | `src/internal/trig_identities.hpp:31` | 1 | `/**` Testa se alguma folha da expressão é uma função transcendental coberta pelo motor de identidades. |
| `symmath::hash` (std::uint64_t flat_hash_map<Value>:: · 1 param) | `src/internal/flat_hash_map.cpp:66` | 9 | `/**` Calcula o hash FNV-1a de 64 bits da chave. |
| `symmath::hold_child_evaluated` (bool · 2 param) | `src/internal/hold_scope.hpp:15` | 10 | `//` Verdadeiro quando o filho `child_index` (índice em ast_arg_at) de um nó Hold |
| `symmath::hyperbolic_exp_rule` (std::optional<Expression> · 1 param) | `src/internal/trig_identities.cpp:43` | 12 | `/**` Reescreve sinh, cosh e tanh por suas definições exponenciais (e^t ± e^−t)/2. |
| `symmath::identifier_in` (bool · 2 param) | `src/internal/ast_args.cpp:335` | 5 | ⚠️ **sem doc** |
| `symmath::imaginary_unit_atom_id` (AtomId · 0 param) | `src/internal/poly_canon.cpp:360` | 7 | `/**` Devolve o AtomId da constante imaginária I, internado uma vez por processo. |
| `symmath::insert` (bool flat_hash_map<Value>:: · 2 param) | `src/internal/flat_hash_map.cpp:28` | 11 | `/**` Insere o par somente quando a chave está ausente. |
| `symmath::int_literal` (std::optional<long long> · 1 param) | `src/internal/input_guards.cpp:14` | 7 | `/**` Lê um literal racional inteiro que caiba em long long. |
| `symmath::int_literal` (std::optional<long long> · 1 param) | `src/internal/input_guards.hpp:27` | 1 | `/**` Lê um literal racional inteiro que caiba em long long. |
| `symmath::int_literal_in_range` (std::optional<long long> · 3 param) | `src/internal/input_guards.cpp:28` | 8 | `/**` Lê um literal inteiro dentro de um intervalo. |
| `symmath::int_literal_in_range` (std::optional<long long> · 3 param) | `src/internal/input_guards.hpp:35` | 2 | `/**` Lê um literal inteiro dentro de um intervalo. |
| `symmath::int_pow` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.cpp:534` | 20 | `/**` Eleva um polinômio canônico a um expoente inteiro não negativo por expoente binário. |
| `symmath::integer_power` (std::optional<RatZ> · 3 param) | `src/internal/rat_z.cpp:236` | 17 | `/**` Eleva uma base à potência de um expoente inteiro, invertendo numerador e denominador para expoentes negativos. |
| `symmath::internal::SixthMark::sixth_mark_hit` (std::optional<Expression> · 3 param) | `src/internal/notable_angles.cpp:73` | 7 | `/**` Busca linear do resíduo nas marcas de sexto, devolvendo o valor racional tabelado. |
| `symmath::internal::TwelfthMark::Rational` (const RawRow kRawRows[] = { {FnKind::ArcCos, · 1 param) | `src/internal/notable_angles.cpp:155` | 2 | `//` Linhas cruas: casam o ARGUMENTO ORIGINAL (antes de qualquer flip). Só ArcCos tem destas — |
| `symmath::internal::TwelfthMark::kTwelfthCos` (const TwelfthMark* · 0 param) | `src/internal/notable_angles.cpp:88` | 5 | ⚠️ **sem doc** |
| `symmath::internal::TwelfthMark::kTwelfthSin` (const TwelfthMark* · 0 param) | `src/internal/notable_angles.cpp:83` | 5 | ⚠️ **sem doc** |
| `symmath::internal::TwelfthMark::mag_key` (Expression · 2 param) | `src/internal/notable_angles.cpp:125` | 6 | `/**` Constrói a chave canônica coeff·√radicand de uma linha de inversa. |
| `symmath::internal::TwelfthMark::twelfth_hit` (std::optional<Expression> · 3 param) | `src/internal/notable_angles.cpp:98` | 5 | ⚠️ **sem doc** |
| `symmath::internal::TwelfthMark::twelfth_tan` (std::optional<Expression> · 1 param) | `src/internal/notable_angles.cpp:103` | 7 | ⚠️ **sem doc** |
| `symmath::internal::TwelfthMark::twelfth_value` (Expression · 1 param) | `src/internal/notable_angles.cpp:93` | 5 | ⚠️ **sem doc** |
| `symmath::internal::collect_free_into` (void · 3 param) | `src/internal/free_symbols.hpp:35` | 121 | `/**` Coleta os símbolos livres de uma expressão, respeitando parâmetros de Lambda. |
| `symmath::internal::covered_kind` (bool · 1 param) | `src/internal/fn_catalog.cpp:86` | 1 | `/**` Testa se um tipo de função pertence à superfície de identidades. |
| `symmath::internal::covered_kind` (bool · 1 param) | `src/internal/fn_catalog.hpp:115` | 1 | `/**` Testa se um tipo de função pertence à superfície de identidades. |
| `symmath::internal::decompose` (std::optional<std::vector<Monomial>> · 3 param) | `src/internal/linear_form.cpp:33` | 51 | `/**` Decompõe um termo em monômios lineares, distribuindo produtos estruturalmente. |
| `symmath::internal::fn_in_family` (bool · 2 param) | `src/internal/fn_catalog.cpp:76` | 4 | `/**` Testa a pertinência de um tipo de função a uma máscara de famílias. |
| `symmath::internal::fn_in_family` (bool · 2 param) | `src/internal/fn_catalog.hpp:108` | 1 | `/**` Testa a pertinência de um tipo de função a uma máscara de famílias. |
| `symmath::internal::fn_spec` (std::optional<FnSpec> · 1 param) | `src/internal/fn_catalog.cpp:64` | 5 | `/**` Busca a especificação canônica de um tipo de função no catálogo. |
| `symmath::internal::fn_spec` (std::optional<FnSpec> · 1 param) | `src/internal/fn_catalog.hpp:100` | 1 | `/**` Busca a especificação canônica de um tipo de função no catálogo. |
| `symmath::internal::free_symbols_of` (std::vector<Identifier> · 1 param) | `src/internal/free_symbols.hpp:162` | 5 | `/**` Coleta os símbolos livres de uma expressão. |
| `symmath::internal::id_in` (bool · 2 param) | `src/internal/free_symbols.hpp:22` | 5 | `/**` Indica se id aparece em ids. |
| `symmath::internal::inverse_mag_row` (std::optional<std::pair<long long, long long>> · 2 param) | `src/internal/notable_angles.hpp:52` | 2 | `/**` Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento. |
| `symmath::internal::inverse_raw_row` (std::optional<std::pair<long long, long long>> · 2 param) | `src/internal/notable_angles.hpp:44` | 2 | `/**` Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo. |
| `symmath::internal::iterate_until_stable` (IterateOutcome · 8 param) | `src/internal/iterate.hpp:63` | 25 | `/**` Itera um passo até ponto fixo, ciclo ou qualquer teto atingido. |
| `symmath::internal::linear_form` (std::optional<LinearForm> · 2 param) | `src/internal/linear_form.cpp:92` | 24 | `/**` Lê uma expressão como forma linear a·v + b na variável indicada. |
| `symmath::internal::linear_form` (std::optional<LinearForm> · 2 param) | `src/internal/linear_form.hpp:38` | 1 | `/**` Lê uma expressão como forma linear a·v + b na variável indicada. |
| `symmath::internal::mark_hit` (std::optional<Expression> · 4 param) | `src/internal/notable_angles.cpp:40` | 6 | `/**` Busca linear do resíduo nas marcas, devolvendo o valor inteiro tabelado. |
| `symmath::internal::pi_special_at` (std::optional<Expression> · 2 param) | `src/internal/notable_angles.hpp:37` | 1 | `/**` Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada. |
| `symmath::internal::poly_divrem_dense` (— · 7 param) | `src/internal/poly_divrem.hpp:41` | 32 | ⚠️ **sem doc** |
| `symmath::internal::small_sort` (void · 3 param) | `src/internal/small_sort.hpp:21` | 2 | `/**` Ordena um intervalo de iteradores de acesso aleatório por inserção estável. |
| `symmath::internal::stack_budget_frame_bytes` (int · 0 param) | `src/internal/stack_budget.cpp:13` | 1 | `/**` Devolve o tamanho de frame por nível usado na derivação do teto de profundidade. |
| `symmath::internal::stack_budget_frame_bytes` (int · 0 param) | `src/internal/stack_budget.hpp:58` | 1 | `/**` Devolve o tamanho de frame por nível usado na derivação do teto de profundidade. |
| `symmath::internal::stack_budget_frame_bytes_value` (int · 0 param) | `src/internal/stack_budget.hpp:28` | 1 | ⚠️ **sem doc** |
| `symmath::internal::stack_budget_frame_bytes_value` (int · 0 param) | `src/internal/stack_budget.hpp:30` | 1 | ⚠️ **sem doc** |
| `symmath::internal::stack_budget_hwm_bytes` (long long · 0 param) | `src/internal/stack_budget.hpp:39` | 1 | ⚠️ **sem doc** |
| `symmath::internal::stack_budget_hwm_bytes` (long long · 0 param) | `src/internal/stack_budget.hpp:41` | 1 | ⚠️ **sem doc** |
| `symmath::internal::stack_budget_max_depth` (int · 0 param) | `src/internal/stack_budget.hpp:50` | 3 | `/**` Devolve o teto defensivo de aninhamento/recursão sobre nós owned, em níveis. |
| `symmath::internal::stack_budget_reserved_bytes` (long long · 0 param) | `src/internal/stack_budget.cpp:19` | 3 | `/**` Estima o orçamento reservado de pilha do teto de profundidade. |
| `symmath::internal::stack_budget_reserved_bytes` (long long · 0 param) | `src/internal/stack_budget.hpp:64` | 1 | `/**` Estima o orçamento reservado de pilha do teto de profundidade. |
| `symmath::internal::trace_expression` (Expression · 1 param) | `src/internal/trace.cpp:65` | 3 | `/**` Converte um Rational para a forma Expression canônica de um campo de TraceStep. |
| `symmath::internal::trace_expression` (Expression · 1 param) | `src/internal/trace.cpp:73` | 1 | `/**` Devolve a própria expressão para um campo de TraceStep. |
| `symmath::internal::trace_expression` (Expression · 1 param) | `src/internal/trace.hpp:57` | 1 | `/**` Converte um Rational para a forma Expression canônica de um campo de TraceStep. |
| `symmath::internal::trace_expression` (Expression · 1 param) | `src/internal/trace.hpp:63` | 1 | `/**` Devolve a própria expressão para um campo de TraceStep. |
| `symmath::internal::trace_record` (void · 4 param) | `src/internal/trace.cpp:51` | 4 | `/**` Registra um passo de tracing com estágio, entrada, saída e nota. |
| `symmath::internal::trace_record` (void · 4 param) | `src/internal/trace.hpp:70` | 2 | `/**` Registra um passo de tracing com estágio, entrada, saída e nota. |
| `symmath::internal::unreachable_named` ([[noreturn]] inline void · 1 param) | `src/internal/unreachable.hpp:23` | 11 | `/**` Sinaliza um caminho inalcançável de forma portátil, sem retornar. |
| `symmath::inverse_composition_rule` (std::optional<Expression> · 2 param) | `src/internal/conditional_rules.cpp:123` | 18 | `/**` Avalia composições função∘inversa no ramo principal, sob hipóteses de faixa. |
| `symmath::inverse_composition_rule` (std::optional<Expression> · 2 param) | `src/internal/conditional_rules.hpp:30` | 2 | `/**` Avalia composições função∘inversa no ramo principal, sob hipóteses de faixa. |
| `symmath::inverse_mag_row` (std::optional<std::pair<long long, long long>> · 2 param) | `src/internal/notable_angles.cpp:203` | 7 | `/**` Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento. |
| `symmath::inverse_raw_row` (std::optional<std::pair<long long, long long>> · 2 param) | `src/internal/notable_angles.cpp:190` | 7 | `/**` Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo. |
| `symmath::inverse_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:823` | 7 | `/**` Avalia tan(arctan x) como x, válido em todo R. |
| `symmath::inverse_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.hpp:54` | 1 | `/**` Avalia tan(arctan x) como x, válido em todo R. |
| `symmath::inverse_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:733` | 20 | `/**` Avalia funções inversas trigonométricas em pontos notáveis do ramo principal. |
| `symmath::inverse_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.hpp:32` | 1 | `/**` Avalia funções inversas trigonométricas em pontos notáveis do ramo principal. |
| `symmath::is_finite_real_term` (bool · 1 param) | `src/internal/ast_args.cpp:33` | 114 | `/**` Testa se uma expressão é um termo real finito fechado. |
| `symmath::is_finite_real_term` (bool · 1 param) | `src/internal/ast_args.hpp:80` | 1 | `/**` Testa se uma expressão é um termo real finito fechado. |
| `symmath::is_number` (bool · 2 param) | `src/internal/ast_args.cpp:19` | 3 | `/**` Testa se uma expressão é o literal numérico inteiro indicado. |
| `symmath::is_number` (bool · 2 param) | `src/internal/ast_args.hpp:68` | 1 | `/**` Testa se uma expressão é o literal numérico inteiro indicado. |
| `symmath::is_unit` (bool · 1 param) | `src/internal/square_collapse.cpp:64` | 3 | `/**` Testa se um racional é unitário (1 ou -1). |
| `symmath::is_zero_term` (bool · 1 param) | `src/internal/poly_canon.cpp:1728` | 10 | `/**` Testa se um termo é estruturalmente nulo, incluindo produtos com fator literal zero em qualquer profundidade. |
| `symmath::is_zero_term` (bool · 1 param) | `src/internal/poly_canon.hpp:259` | 1 | `/**` Testa se um termo é estruturalmente nulo, incluindo produtos com fator literal zero em qualquer profundidade. |
| `symmath::leaf_atom_key` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:110` | 93 | `/**` Constrói a chave-átomo injetiva de uma folha (racional, símbolo, constante) ou delega a Fn. |
| `symmath::linear_index` (std::vector<const Node*> · 1 param) | `src/internal/walk.cpp:168` | 10 | `/**` Lista os ponteiros de nós da árvore em ordem pré-ordem. |
| `symmath::linear_index` (std::vector<const Node*> · 1 param) | `src/internal/walk.hpp:52` | 1 | `/**` Lista os ponteiros de nós da árvore em ordem pré-ordem. |
| `symmath::literal_exponent` (std::optional<Rational> · 1 param) | `src/internal/poly_canon.cpp:559` | 14 | `/**` Avalia um expoente literal sem símbolo livre, incluindo torres de um nível Pow(literal, inteiro). |
| `symmath::log_decomposition` (std::optional<Expression> · 3 param) | `src/internal/conditional_rules.cpp:76` | 18 | `/**` Decompõe um logaritmo em fatores, usando apenas bases declaradas positivas. |
| `symmath::log_decomposition` (std::optional<Expression> · 3 param) | `src/internal/conditional_rules.hpp:21` | 3 | `/**` Decompõe um logaritmo em fatores, usando apenas bases declaradas positivas. |
| `symmath::log_pow_factor` (std::optional<std::pair<Rational, Expression>> · 2 param) | `src/internal/conditional_rules.cpp:52` | 16 | `/**` Extrai o fator de um logaritmo quando sua base é declarada positiva. |
| `symmath::log_principal_constant_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:594` | 18 | `//` [C-F14] Log principal em constantes unitárias: log(−1) = Iπ, log(±I) = ±Iπ/2. |
| `symmath::match_squared` (bool · 3 param) | `src/internal/square_collapse.cpp:27` | 32 | `/**` Casa um termo na forma coeficiente · kind(ângulo)². |
| `symmath::match_squared_pair` (std::optional<SquaredPair> · 2 param) | `src/internal/square_collapse.cpp:124` | 21 | `/**` Casa dois termos como um par canônico de quadrados (Sen²/Cosh² primeiro, Cos²/Sinh² segundo). |
| `symmath::mentions` (bool · 2 param) | `src/internal/ast_args.cpp:322` | 6 | `/**` Testa se uma expressão contém o alvo em qualquer profundidade. |
| `symmath::mentions` (bool · 2 param) | `src/internal/ast_args.hpp:108` | 1 | `/**` Testa se uma expressão contém o alvo em qualquer profundidade. |
| `symmath::mentions_symbol` (bool · 2 param) | `src/internal/ast_args.cpp:536` | 3 | ↪ doc na declaração (header) |
| `symmath::mentions_symbol` (bool · 2 param) | `src/internal/ast_args.hpp:114` | 1 | `/**` Testa se uma expressão contém o símbolo indicado em qualquer profundidade. |
| `symmath::mentions_symbol_bound` (bool · 3 param) | `src/internal/ast_args.cpp:455` | 47 | ⚠️ **sem doc** |
| `symmath::merged_power_factor` (Expression · 2 param) | `src/internal/poly_canon.cpp:1376` | 5 | `/**` Constrói o fator fundido de um grupo de potências da mesma base pelo expoente somado. |
| `symmath::mono_common_factor` (MonoKey · 2 param) | `src/internal/poly_canon.cpp:942` | 11 | `/**` Calcula o maior monômio comum a dois monômios. |
| `symmath::mono_common_factor` (MonoKey · 2 param) | `src/internal/poly_canon.hpp:171` | 1 | `/**` Calcula o maior monômio comum a dois monômios. |
| `symmath::mono_divides` (bool · 2 param) | `src/internal/poly_canon.cpp:861` | 19 | `/**` Testa se um divisor monominal divide um dividendo monominal expoente a expoente. |
| `symmath::mono_mul_into` (bool · 3 param) | `src/internal/poly_canon.cpp:393` | 28 | `/**` Funde dois monômios ordenados em um único monômio ordenado, somando expoentes de átomos comuns. |
| `symmath::mono_quotient` (MonoKey · 2 param) | `src/internal/poly_canon.cpp:885` | 17 | `/**` Divide um monômio pelo quociente monominal, subtraindo expoentes dos átomos comuns. |
| `symmath::mono_single` (MonoKey · 1 param) | `src/internal/poly_canon.cpp:325` | 1 | `/**` Constrói um monômio de um único átomo com expoente 1. |
| `symmath::negated` (Expression · 1 param) | `src/internal/ast_args.cpp:27` | 1 | `/**` Devolve a negação estrutural da expressão. |
| `symmath::negated` (Expression · 1 param) | `src/internal/ast_args.hpp:74` | 1 | `/**` Devolve a negação estrutural da expressão. |
| `symmath::new_node` (MutableNode · 1 param) | `src/internal/node_build.cpp:78` | 11 | ↪ doc na declaração (header) |
| `symmath::new_node` (MutableNode · 1 param) | `src/internal/node_build.hpp:38` | 1 | `/**` Cria um nó mutável vazio do tipo indicado. |
| `symmath::note_child_depth` (void · 2 param) | `src/internal/node_build.cpp:73` | 4 | `/**` Cria um nó mutável vazio do tipo indicado. |
| `symmath::note_child_depth` (void · 2 param) | `src/internal/node_build.hpp:28` | 1 | `/**` Atualiza Node::depth apos insercao direta de um filho (sites que nao usam push_operand). |
| `symmath::opaque_atom` (std::optional<CanonPoly> · 3 param) | `src/internal/poly_canon.cpp:1255` | 8 | `/**` Normaliza um nó não decomponível como átomo opaco de um único monômio. |
| `symmath::operand_at_depth_ceiling` (bool · 1 param) | `src/internal/node_build.cpp:41` | 6 | `/**` Testa se um operando já esbarra no teto defensivo de profundidade da AST. |
| `symmath::operator!=` (bool · 2 param) | `src/internal/poly_canon.cpp:1716` | 1 | `/**` Testa a desigualdade lexicográfica de dois monômios. |
| `symmath::operator!=` (bool · 2 param) | `src/internal/poly_canon.hpp:101` | 1 | `/**` Testa a desigualdade lexicográfica de dois monômios. |
| `symmath::operator<` (bool · 2 param) | `src/internal/poly_canon.cpp:1690` | 10 | `/**` Compara dois monômios lexicograficamente pelo conteúdo de suas chaves-átomo e expoentes. |
| `symmath::operator<` (bool · 2 param) | `src/internal/poly_canon.hpp:91` | 1 | `/**` Compara dois monômios lexicograficamente pelo conteúdo de suas chaves-átomo e expoentes. |
| `symmath::operator==` (bool · 2 param) | `src/internal/poly_canon.cpp:1705` | 6 | `/**` Testa a igualdade lexicográfica de dois monômios. |
| `symmath::operator==` (bool · 2 param) | `src/internal/poly_canon.hpp:96` | 1 | `/**` Testa a igualdade lexicográfica de dois monômios. |
| `symmath::operator>` (bool · 2 param) | `src/internal/poly_canon.cpp:1722` | 1 | `/**` Compara dois monômios lexicograficamente, invertendo a ordem de operator<. |
| `symmath::operator>` (bool · 2 param) | `src/internal/poly_canon.hpp:106` | 1 | `/**` Compara dois monômios lexicograficamente, invertendo a ordem de operator<. |
| `symmath::periodic_residue` (std::optional<Rational> · 2 param) | `src/internal/special_values.cpp:700` | 12 | `/**` Calcula o resíduo exato de um racional módulo um período inteiro, em [0, período). |
| `symmath::periodic_residue` (std::optional<Rational> · 2 param) | `src/internal/special_values.hpp:61` | 1 | `/**` Calcula o resíduo exato de um racional módulo um período inteiro, em [0, período). |
| `symmath::pi_coefficient` (std::optional<Rational> · 1 param) | `src/internal/special_values.cpp:660` | 35 | `/**` Coleta o coeficiente racional u de um ângulo escrito como u·π. |
| `symmath::pi_half` (Expression · 0 param) | `src/internal/conditional_rules.cpp:99` | 1 | `/**` Constrói o valor π/2 na forma canônica da casa. |
| `symmath::pi_scaled` (Expression · 2 param) | `src/internal/special_values.cpp:839` | 6 | `/**` Constrói o múltiplo (num/den)·π na forma canônica da casa. |
| `symmath::pi_scaled` (Expression · 2 param) | `src/internal/special_values.hpp:16` | 1 | `/**` Constrói o múltiplo (num/den)·π na forma canônica da casa. |
| `symmath::pi_special_at` (std::optional<Expression> · 2 param) | `src/internal/notable_angles.cpp:167` | 17 | `/**` Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada. |
| `symmath::pi_special_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:717` | 9 | `/**` Avalia sen, cos ou tan em múltiplos racionais de π com valor exato. |
| `symmath::pi_special_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.hpp:27` | 1 | `/**` Avalia sen, cos ou tan em múltiplos racionais de π com valor exato. |
| `symmath::poly_constant_content` (Rational · 1 param) | `src/internal/poly_canon.cpp:979` | 10 | `/**` Calcula o maior racional que divide todos os coeficientes de um polinômio. |
| `symmath::poly_constant_content` (Rational · 1 param) | `src/internal/poly_canon.hpp:181` | 1 | `/**` Calcula o maior racional que divide todos os coeficientes de um polinômio. |
| `symmath::poly_div_by_constant` (CanonPoly · 2 param) | `src/internal/poly_canon.cpp:994` | 7 | `/**` Divide todos os coeficientes de um polinômio por um racional não nulo. |
| `symmath::poly_div_by_constant` (CanonPoly · 2 param) | `src/internal/poly_canon.hpp:191` | 1 | `/**` Divide todos os coeficientes de um polinômio por um racional não nulo. |
| `symmath::poly_div_by_monomial` (CanonPoly · 2 param) | `src/internal/poly_canon.cpp:958` | 5 | `/**` Divide cada monômio de um polinômio por um divisor monominal, mantendo coeficientes e ordem. |
| `symmath::poly_div_by_monomial` (CanonPoly · 2 param) | `src/internal/poly_canon.hpp:176` | 1 | `/**` Divide cada monômio de um polinômio por um divisor monominal, mantendo coeficientes e ordem. |
| `symmath::poly_monomial_content` (MonoKey · 1 param) | `src/internal/poly_canon.cpp:919` | 18 | `/**` Calcula o maior monômio que divide todo termo de um polinômio. |
| `symmath::poly_monomial_content` (MonoKey · 1 param) | `src/internal/poly_canon.hpp:166` | 1 | `/**` Calcula o maior monômio que divide todo termo de um polinômio. |
| `symmath::poly_one` (PolyZ · 0 param) | `src/internal/rat_z.hpp:23` | 1 | `/**` Constrói a fração canônica 1/1 sobre CanonPoly. |
| `symmath::poly_pow` (std::optional<CanonPoly> · 5 param) | `src/internal/poly_canon.cpp:597` | 31 | `/**` Normaliza um nó Pow como polinômio: constantes literais direto, demais por expoente normalizado e int_pow. |
| `symmath::poly_scale` (PolyZ · 2 param) | `src/internal/rat_z.cpp:21` | 8 | `/**` Escala um polinômio denso de CanonPoly por um racional, descartando coeficientes que zeram. |
| `symmath::polygamma_rational_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.cpp:223` | 49 | `/**` Avalia poligama psi_m(z) (m>=1) em z positivo inteiro ou meia-inteiro. |
| `symmath::polygamma_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:277` | 1 | `/**` Avalia valores especiais exatos e incondicionais de um nó de função com argumento numérico. |
| `symmath::polygamma_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:448` | 15 | `/**` Avalia PolyGamma(0, z) (digamma) em z racional. |
| `symmath::pow_atom_key` (std::optional<std::string> · 2 param) | `src/internal/rat_z.cpp:208` | 8 | `/**` Constrói a chave-átomo injetiva de um nó Pow a partir das chaves da base e do expoente. |
| `symmath::pow_rational_normalized` (std::optional<std::pair<Expression, long long>> · 2 param) | `src/internal/poly_canon.cpp:510` | 18 | `/**` Normaliza um nó Pow para o par (base, expoente inteiro não negativo), dobrando torres de potência quando necessário. |
| `symmath::pow_rule` (std::optional<RatZ> · 2 param) | `src/internal/rat_z.cpp:274` | 27 | `/**` Normaliza um nó Pow como fração canônica, fundindo torres de potências com expoente inteiro externo. |
| `symmath::power_atom_key` (std::optional<RatZ> · 3 param) | `src/internal/rat_z.cpp:258` | 11 | `/**` Constrói um átomo opaco para a potência Pot(u, p/q) como fração canônica de um único monômio. |
| `symmath::power_candidate` (std::optional<Expression> · 1 param) | `src/internal/power_rules.cpp:39` | 145 | `/**` Devolve uma candidata para potências de 1, de i ou produtos com fatores i. |
| `symmath::power_candidate` (std::optional<Expression> · 1 param) | `src/internal/power_rules.hpp:16` | 1 | `/**` Devolve uma candidata para potências de 1, de i ou produtos com fatores i. |
| `symmath::power_of_i` (Expression · 1 param) | `src/internal/power_rules.cpp:19` | 12 | `/**` Calcula i elevado a um expoente inteiro pelo ciclo de ordem 4. |
| `symmath::probe` (std::size_t flat_hash_map<Value>:: · 1 param) | `src/internal/flat_hash_map.cpp:81` | 6 | `/**` Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem. |
| `symmath::product_poly` (std::optional<CanonPoly> · 5 param) | `src/internal/poly_canon.cpp:470` | 17 | `/**` Normaliza um produto de fatores como polinômio, validando todos os fatores antes de absorver zero. |
| `symmath::provably_positive_core` (bool · 1 param) | `src/internal/positivity.hpp:32` | 93 | `/**` Testa se uma expressão é provadamente positiva por leitura estrutural. |
| `symmath::prune_zero` (CanonPoly · 1 param) | `src/internal/poly_canon.cpp:426` | 5 | `/**` Remove todos os termos de coeficiente zero de um polinômio canônico. |
| `symmath::push_operand` (void · 3 param) | `src/internal/node_build.cpp:55` | 12 | `/**` Acrescenta um operando a um nó em construção, rejeitando operandos nulos e profundidade acima do teto. |
| `symmath::push_operand` (void · 3 param) | `src/internal/node_build.hpp:30` | 2 | ⚠️ **sem doc** |
| `symmath::pythagorean_rule` (std::optional<Expression> · 1 param) | `src/internal/trig_identities.cpp:87` | 15 | `/**` Reescreve cos²t → 1 − sin²t, cosh²t → 1 + sinh²t e tanh²t → 1 − cosh^{−2}t. |
| `symmath::qualifies` (bool · 2 param) | `src/internal/walk.cpp:16` | 5 | `/**` Testa se uma profundidade qualifica sob o LevelSpec (cumulativo 1..depth; raiz só com include_self). |
| `symmath::rat_add` (Rational · 2 param) | `src/internal/poly_canon.cpp:55` | 4 | `/**` Soma dois racionais pela aritmética privada, deixando a normalização ao construtor de Rational. |
| `symmath::rat_add_forms` (std::optional<CanonRatForm> · 3 param) | `src/internal/poly_canon.cpp:1268` | 11 | `/**` Soma duas formas racionais canônicas por produto cruzado, (na/da) + (nb/db) = (na·db + nb·da)/(da·db). |
| `symmath::rat_div` (Rational · 2 param) | `src/internal/poly_canon.cpp:1010` | 3 | `/**` Divide dois racionais pela aritmética privada. |
| `symmath::rat_is_integer` (std::optional<long long> · 1 param) | `src/internal/poly_canon.cpp:82` | 6 | `/**` Lê um racional como inteiro de sinal livre que caiba em long long. |
| `symmath::rat_is_integer_exp` (std::optional<long long> · 1 param) | `src/internal/poly_canon.cpp:1242` | 8 | `/**` Lê um racional como expoente inteiro de sinal livre cabível em monômio. |
| `symmath::rat_is_nonneg_integer` (std::optional<long long> · 1 param) | `src/internal/poly_canon.cpp:71` | 6 | `/**` Lê um racional como inteiro não negativo que caiba em long long. |
| `symmath::rat_mul` (Rational · 2 param) | `src/internal/poly_canon.cpp:63` | 3 | `/**` Multiplica dois racionais pela aritmética privada. |
| `symmath::rat_neg` (Rational · 1 param) | `src/internal/poly_canon.cpp:50` | 1 | `/**` Nega um racional pela aritmética privada. |
| `symmath::rat_of` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1291` | 2 | ⚠️ **sem doc** |
| `symmath::rat_of` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1470` | 122 | `/**` Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos. |
| `symmath::rat_of` (std::optional<RatZ> · 2 param) | `src/internal/rat_z.cpp:37` | 1 | `//` Fração canônica: denominador NUNCA vazio (invariante: sempre um PolyZ válido). |
| `symmath::rat_of` (std::optional<RatZ> · 2 param) | `src/internal/rat_z.cpp:325` | 97 | `/**` Normaliza uma expressão pós-rewrite como fração canônica RatZ sobre CanonPoly. |
| `symmath::rat_of` (std::optional<RatZ> · 2 param) | `src/internal/rat_z.hpp:34` | 1 | `/**` Normaliza uma expressão como fração canônica RatZ sobre CanonPoly. |
| `symmath::rat_of_pow` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1419` | 46 | `/**` Normaliza um nó Pow como forma racional canônica: expoentes inteiros elevam/invertem num/den, fracionários viram átomos opacos. |
| `symmath::rat_of_product` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1316` | 17 | `/**` Normaliza um produto de fatores como forma racional canônica, validando todos os fatores antes de multiplicar. |
| `symmath::rat_of_sum` (std::optional<CanonRatForm> · 4 param) | `src/internal/poly_canon.cpp:1298` | 13 | `/**` Normaliza uma soma de termos como forma racional canônica, somando as normalizações de cada termo. |
| `symmath::rat_one` (Rational · 0 param) | `src/internal/poly_canon.cpp:45` | 1 | `/**` Devolve o racional 1. |
| `symmath::rat_pow_integer` (std::optional<Rational> · 2 param) | `src/internal/poly_canon.cpp:93` | 12 | `/**` Eleva uma base racional a um expoente inteiro de forma exata. |
| `symmath::rat_unit` (CanonRatForm · 1 param) | `src/internal/poly_canon.cpp:1284` | 6 | `/**` Constrói uma forma racional canônica constante a partir de um racional. |
| `symmath::rational_difference_zero` (bool · 3 param) | `src/internal/rat_z.cpp:429` | 6 | `/**` Testa se duas frações canônicas representam o mesmo valor, por produto cruzado. |
| `symmath::rational_difference_zero` (bool · 3 param) | `src/internal/rat_z.hpp:39` | 1 | `/**` Testa se duas frações canônicas representam o mesmo valor, por produto cruzado. |
| `symmath::rational_gcd` (Rational · 2 param) | `src/internal/poly_canon.cpp:968` | 6 | `/**` Calcula o máximo divisor comum de dois racionais. |
| `symmath::rational_gcd` (Rational · 2 param) | `src/internal/poly_canon.hpp:186` | 1 | `/**` Calcula o máximo divisor comum de dois racionais. |
| `symmath::rational_integer_power` (std::optional<Rational> · 2 param) | `src/internal/special_values.cpp:646` | 9 | `/**` Eleva uma base racional a um expoente inteiro pequeno. |
| `symmath::rational_pow_parts` (std::optional<std::pair<Expression, Rational>> · 1 param) | `src/internal/poly_canon.cpp:1353` | 9 | `/**` Extrai (base, expoente racional) de um fator participável: Pow com expoente racional, ou Symbol/Constant como expoente implícito 1. |
| `symmath::ratz_add` (std::optional<RatZ> · 3 param) | `src/internal/rat_z.cpp:58` | 12 | `/**` Soma duas frações canônicas por produto cruzado. |
| `symmath::ratz_mul` (std::optional<RatZ> · 3 param) | `src/internal/rat_z.cpp:43` | 10 | `/**` Multiplica duas frações canônicas, multiplicando numeradores e denominadores. |
| `symmath::rebuild_levels` (Expression · 4 param) | `src/internal/walk.cpp:27` | 55 | `/**` Reconstrói a árvore em pré-ordem, visitando o nó antes dos filhos e parando a ramificação quando uma substituição ocorre. |
| `symmath::rebuild_node` (NodePtr · 3 param) | `src/internal/node_build.cpp:97` | 14 | `/**` Reconstrói um nó-fonte com novos operandos, preservando todo o seu payload escalar. |
| `symmath::rebuild_node` (NodePtr · 3 param) | `src/internal/node_build.hpp:47` | 2 | `/**` Reconstrói um nó-fonte com novos operandos, preservando todo o seu payload escalar. |
| `symmath::rebuild_post` (Expression · 4 param) | `src/internal/walk.cpp:101` | 51 | `/**` Reconstrói a árvore em pós-ordem, reescrevendo os filhos antes de visitar o nó atual. |
| `symmath::render_monomial` (std::optional<Expression> · 3 param) | `src/internal/poly_canon.cpp:1184` | 17 | `/**` Renderiza um monômio como produto concreto, precedido do coeficiente quando diferente de 1. |
| `symmath::require_non_null` (void · 2 param) | `src/internal/input_guards.cpp:41` | 3 | `/**` Rejeita uma expressão nula pela mensagem do chamador. |
| `symmath::require_non_null` (void · 2 param) | `src/internal/input_guards.hpp:42` | 1 | `/**` Rejeita uma expressão nula pela mensagem do chamador. |
| `symmath::require_symbol` (void · 2 param) | `src/internal/input_guards.cpp:49` | 3 | `/**` Rejeita uma expressão que não seja um símbolo pela mensagem do chamador. |
| `symmath::require_symbol` (void · 2 param) | `src/internal/input_guards.hpp:48` | 1 | `/**` Rejeita uma expressão que não seja um símbolo pela mensagem do chamador. |
| `symmath::rewrite_levels` (Expression · 3 param) | `src/internal/walk.cpp:91` | 4 | `/**` Reescreve os nós que qualificam sob o LevelSpec em pré-ordem, reconstruindo a árvore. |
| `symmath::rewrite_levels` (Expression · 3 param) | `src/internal/walk.hpp:31` | 2 | `/**` Reescreve os nós que qualificam sob o LevelSpec em pré-ordem, reconstruindo a árvore. |
| `symmath::rewrite_postorder` (Expression · 3 param) | `src/internal/walk.cpp:159` | 4 | `/**` Reescreve os nós que qualificam sob o LevelSpec em pós-ordem, filhos antes do nó atual. |
| `symmath::rewrite_postorder` (Expression · 3 param) | `src/internal/walk.hpp:45` | 2 | `/**` Reescreve os nós que qualificam sob o LevelSpec em pós-ordem, filhos antes do nó atual. |
| `symmath::single_monomial` (CanonPoly · 2 param) | `src/internal/poly_canon.cpp:907` | 5 | `/**` Constrói um polinômio de um único monômio com o coeficiente indicado. |
| `symmath::size` (std::size_t flat_hash_map<Value>:: · 0 param) | `src/internal/flat_hash_map.cpp:44` | 2 | `/**` Conta os pares inseridos na tabela. |
| `symmath::special_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:613` | 28 | ↪ doc na declaração (header) |
| `symmath::special_value_rule` (std::optional<Expression> · 1 param) | `src/internal/special_values.hpp:22` | 1 | `/**` Avalia valores especiais exatos e incondicionais de um nó de função com argumento numérico. |
| `symmath::sum_poly` (std::optional<CanonPoly> · 5 param) | `src/internal/poly_canon.cpp:454` | 11 | `/**` Normaliza uma soma de termos como polinômio, somando as normalizações de cada termo. |
| `symmath::tangent_quotient_rule` (std::optional<Expression> · 1 param) | `src/internal/trig_identities.cpp:107` | 6 | `/**` Reescreve tan(x) como sin(x)/cos(x). |
| `symmath::text::Buffer::character` (void · 1 param) | `src/internal/text.hpp:45` | 1 | `/**` Acrescenta um caractere ao buffer. |
| `symmath::text::Buffer::fixed` (void · 2 param) | `src/internal/text.hpp:64` | 1 | `/**` Acrescenta um decimal fixo com o número indicado de casas ao buffer, ou "?" quando fora do alcance exato. |
| `symmath::text::Buffer::integer` (void · 1 param) | `src/internal/text.hpp:50` | 1 | `/**` Acrescenta um inteiro de long long ao buffer em decimal. |
| `symmath::text::Buffer::integer` (void · 1 param) | `src/internal/text.hpp:54` | 1 | `/**` Acrescenta um Integer arbitrário ao buffer em decimal. |
| `symmath::text::Buffer::rational` (void · 1 param) | `src/internal/text.hpp:59` | 1 | `/**` Acrescenta um racional ao buffer na convenção pública: inteiro como numeral, fração como "n/d". |
| `symmath::text::Buffer::size` (std::size_t · 0 param) | `src/internal/text.hpp:80` | 1 | `/**` Conta os caracteres acumulados no buffer. |
| `symmath::text::Buffer::str` (const std::string& · 0 param) | `src/internal/text.hpp:70` | 1 | `/**` Devolve o texto acumulado no buffer. |
| `symmath::text::Buffer::take` (std::string · 0 param) | `src/internal/text.hpp:75` | 1 | `/**` Transfere o texto acumulado, esvaziando o buffer. |
| `symmath::text::Buffer::view` (void · 1 param) | `src/internal/text.hpp:41` | 1 | `/**` Acrescenta a vista de texto ao buffer. |
| `symmath::text::decimal_length` (std::size_t · 1 param) | `src/internal/text.cpp:144` | 8 | `/**` Conta quantos caracteres um inteiro sem sinal ocupa em decimal. |
| `symmath::text::decimal_length` (std::size_t · 1 param) | `src/internal/text.hpp:103` | 1 | `/**` Conta quantos caracteres um inteiro sem sinal ocupa em decimal. |
| `symmath::text::format_fixed` (bool · 3 param) | `src/internal/text.cpp:79` | 48 | `/**` Formata um decimal fixo em string, sem facility de ponto flutuante do libc. |
| `symmath::text::format_fixed` (bool · 3 param) | `src/internal/text.hpp:91` | 1 | `/**` Formata um decimal fixo em string, sem facility de ponto flutuante do libc. |
| `symmath::text::within_exact_range` (bool · 1 param) | `src/internal/text.cpp:70` | 1 | `/**` Testa se um valor está dentro da faixa nominal de formatação decimal exata. |
| `symmath::text::write_unsigned` (std::size_t · 3 param) | `src/internal/text.cpp:157` | 11 | `/**` Escreve um inteiro sem sinal em decimal diretamente no buffer do chamador. |
| `symmath::text::write_unsigned` (std::size_t · 3 param) | `src/internal/text.hpp:97` | 1 | `/**` Escreve um inteiro sem sinal em decimal diretamente no buffer do chamador. |
| `symmath::total_degree_of` (long long · 1 param) | `src/internal/poly_canon.cpp:1174` | 5 | `/**` Calcula o grau total de um monômio, a soma de todos os seus expoentes. |
| `symmath::trace_clear` (void · 0 param) | `src/internal/trace.cpp:32` | 1 | `/**` Descarta todos os passos acumulados pelo coletor de tracing. |
| `symmath::trace_clear` (void · 0 param) | `src/internal/trace.hpp:44` | 1 | `/**` Descarta todos os passos acumulados pelo coletor de tracing. |
| `symmath::trace_drain` (std::vector<TraceStep> · 0 param) | `src/internal/trace.cpp:38` | 5 | `/**` Devolve a sequência acumulada de passos e limpa o coletor. |
| `symmath::trace_drain` (std::vector<TraceStep> · 0 param) | `src/internal/trace.hpp:49` | 1 | `/**` Devolve a sequência acumulada de passos e limpa o coletor. |
| `symmath::trace_enabled` (bool · 0 param) | `src/internal/trace.cpp:27` | 1 | `/**` Indica se o coletor de tracing está ativo neste build de diagnóstico. |
| `symmath::trace_enabled` (bool · 0 param) | `src/internal/trace.hpp:40` | 1 | `/**` Indica se o coletor de tracing está ativo neste build de diagnóstico. |
| `symmath::trace_store` (std::vector<TraceStep>& · 0 param) | `src/internal/trace.cpp:16` | 4 | `/**` Devolve o armazenamento estático do coletor de tracing deste build de diagnóstico. |
| `symmath::trig_id_candidate` (std::optional<Expression> · 2 param) | `src/internal/simplify_candidate.cpp:157` | 3 | `/**` Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica. |
| `symmath::trig_id_candidate` (std::optional<Expression> · 2 param) | `src/internal/simplify_candidate.hpp:19` | 1 | `/**` Devolve a candidata menor para simplificação de uma expressão, ou std::nullopt quando nenhuma regra redutora se aplica. |
| `symmath::trig_id_candidate` (std::optional<Expression> · 2 param) | `src/internal/trig_identities.hpp:66` | 1 | `/**` Devolve a candidata menor para o simplify, colapsando combinações piragráficas e valores especiais. |
| `symmath::trig_id_equal` (bool · 4 param) | `src/internal/trig_identities.cpp:203` | 14 | `/**` Prova a equivalência de duas expressões por normalização racional exata sobre átomos reescritos. |
| `symmath::trig_id_equal` (bool · 4 param) | `src/internal/trig_identities.hpp:57` | 2 | `/**` Prova a equivalência de duas expressões por normalização racional exata sobre átomos reescritos. |
| `symmath::trig_id_node_rule` (std::optional<Expression> · 3 param) | `src/internal/trig_identities.cpp:134` | 28 | `/**` Aplica a tabela de identidades a um único nó, sem recursão nos filhos. |
| `symmath::trig_id_node_rule` (std::optional<Expression> · 3 param) | `src/internal/trig_identities.hpp:48` | 2 | `/**` Aplica a tabela de identidades a um único nó, sem recursão nos filhos. |
| `symmath::trig_id_rewrite` (Expression · 3 param) | `src/internal/trig_identities.cpp:169` | 27 | `/**` Reescreve um nó e seus descendentes pelas identidades incondicionais e, sob hipóteses, pelas condicionais. |
| `symmath::trig_id_rewrite` (Expression · 3 param) | `src/internal/trig_identities.hpp:39` | 2 | `/**` Reescreve um nó e seus descendentes pelas identidades incondicionais e, sob hipóteses, pelas condicionais. |
| `symmath::zeta_deriv_a_deriv` (Expression · 2 param) | `src/internal/special_values.cpp:290` | 29 | `/**` Derivada i-ésima de A(s) = (2π)^s/π · sin(πs/2) em s = -2n. |
| `symmath::zeta_deriv_gamma_deriv` (Expression · 2 param) | `src/internal/special_values.cpp:324` | 33 | `/**` Derivada j-ésima de Gamma(1-s) em s = -2n (t = 2n+1) via Bell de poligamas. |
| `symmath::zeta_deriv_sum` (Expression · 1 param) | `src/internal/special_values.cpp:280` | 5 | `/**` * @details Soma de Expressoes: 0 termos -> 0, 1 termo -> o termo, demais -> make_add. |
| `symmath::zeta_deriv_trivial_zero_value` (std::optional<Expression> · 2 param) | `src/internal/special_values.cpp:362` | 40 | `/**` ζ^{(k)}(-2n) pela equação funcional (orientada: só s<0 -> 1-s>1). |
| `symmath::zeta_deriv_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:406` | 39 | `/**` Avalia zeta_deriv em inteiros: k=1 em (0, -2n); k=3..6 nos zeros triviais -2n. |
| `symmath::zeta_integer_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:51` | 25 | `/**` Avalia zeta(s) em inteiro s diferente de 1. |
| `symmath::zeta_value` (std::optional<Expression> · 1 param) | `src/internal/special_values.cpp:552` | 10 | `/**` Avalia Zeta em argumento racional. |
