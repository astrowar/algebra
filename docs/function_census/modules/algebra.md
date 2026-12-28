# Modulo: algebra — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 715 funcoes · 545 definicoes · 689 com `///` · 17 sem doc.

## Public (139)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::GroebnerExpressionResult::ok` (bool · 0 param) | `include/symmath/algebra/groebner.hpp:301` | 1 | `/**` Indica se o resultado de uma operação elementar de Groebner é válido. |
| `symmath::GroebnerReductionResult::ok` (bool · 0 param) | `include/symmath/algebra/groebner.hpp:143` | 1 | `/**` Indica se o resultado de redução de Groebner corresponde a um resto válido. |
| `symmath::GroebnerResult::ok` (bool · 0 param) | `include/symmath/algebra/groebner.hpp:113` | 1 | `/**` Indica se o resultado de GroebnerResult corresponde a uma base válida. |
| `symmath::GroebnerSolveResult::ok` (bool · 0 param) | `include/symmath/algebra/groebner.hpp:233` | 1 | `/**` Indica se o resultado de resolução de sistema de Groebner não sofreu recusa. |
| `symmath::GroebnerVerificationResult::valid` (bool · 0 param) | `include/symmath/algebra/groebner.hpp:362` | 1 | `/**` Indica se o veredito de verificação de base de Groebner é de validade. |
| `symmath::SquareFreeResult::resolved` (bool · 0 param) | `include/symmath/algebra/polynomial.hpp:216` | 1 | `/**` Indica se a decomposição square-free foi resolvida com partes não vazias. |
| `symmath::apart` (Expression · 1 param) | `include/symmath/algebra/rational.hpp:27` | 1 | `/**` Decompõe uma expressão racional em frações parciais. |
| `symmath::apart` (Expression · 2 param) | `include/symmath/algebra/rational.hpp:34` | 1 | `/**` Decompõe uma expressão racional em frações parciais na variável indicada. |
| `symmath::apart_report` (FrontierReport · 1 param) | `include/symmath/algebra/rational.hpp:76` | 1 | `/**` Relata a decomposição em frações parciais com canal estruturado de recusa. |
| `symmath::apart_report` (FrontierReport · 2 param) | `include/symmath/algebra/rational.hpp:82` | 1 | `/**` Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa. |
| `symmath::apply_rewrite` (Expression · 2 param) | `include/symmath/algebra/simplify.hpp:65` | 1 | `/**` Aplica um functor de reescrita a uma expressão. |
| `symmath::best_candidate` (Expression · 3 param) | `include/symmath/algebra/simplify.hpp:163` | 2 | `/**` Escolhe a melhor candidata segundo o critério das opções. |
| `symmath::cancel` (Expression · 1 param) | `include/symmath/algebra/rational.hpp:41` | 1 | `/**` Cancela fatores comuns entre numerador e denominador. |
| `symmath::cancel_report` (FrontierReport · 1 param) | `include/symmath/algebra/rational.hpp:87` | 1 | `/**` Relata o cancelamento de fatores comuns com canal estruturado de recusa. |
| `symmath::cancel_with_domain` (GuardedExpression · 1 param) | `include/symmath/algebra/rational.hpp:64` | 1 | `/**` Cancela fatores comuns preservando as condições de domínio junto à expressão. |
| `symmath::candidate_forms` (std::vector<Expression> · 3 param) | `include/symmath/algebra/simplify.hpp:152` | 3 | `/**` Lista todas as formas candidatas geradas para uma expressão. |
| `symmath::coefficient` (std::optional<Expression> · 2 param) | `include/symmath/algebra/polynomial.hpp:60` | 1 | `/**` Obtém o coeficiente da ordem zero em uma variável. |
| `symmath::coefficient` (std::optional<Expression> · 3 param) | `include/symmath/algebra/polynomial.hpp:68` | 1 | `/**` Obtém o coeficiente da ordem exata n em uma variável. |
| `symmath::coefficient_list` (std::vector<Expression> · 2 param) | `include/symmath/algebra/polynomial.hpp:76` | 2 | `/**` Lista os coeficientes de uma expressão em ordem crescente de expoente. |
| `symmath::coefficient_rules` (std::vector<CoefficientRule> · 1 param) | `include/symmath/algebra/polynomial.hpp:89` | 1 | `/**` Lista as regras de expoentes e coeficientes de uma expressão. |
| `symmath::collect` (Expression · 2 param) | `include/symmath/algebra/polynomial.hpp:29` | 1 | `/**` Agrupa os termos de uma expressão pela variável indicada. |
| `symmath::collect` (Expression · 2 param) | `include/symmath/algebra/polynomial.hpp:36` | 2 | `/**` Agrupa os termos de uma expressão pelas variáveis indicadas. |
| `symmath::collect_report` (FrontierReport · 2 param) | `include/symmath/algebra/polynomial.hpp:45` | 1 | `/**` Relata a coleta de termos por uma variável com canal estruturado de recusa. |
| `symmath::collect_report` (FrontierReport · 2 param) | `include/symmath/algebra/polynomial.hpp:51` | 2 | `/**` Relata a coleta de termos pelas variáveis indicadas com canal estruturado de recusa. |
| `symmath::complex_abs` (std::optional<Expression> · 1 param) | `include/symmath/algebra/complex.hpp:45` | 1 | `/**` Calcula o módulo de um complexo literal em Q(i). |
| `symmath::complex_abs_report` (FrontierReport · 1 param) | `include/symmath/algebra/complex.hpp:50` | 1 | `/**` Relata o módulo de um complexo literal em Q(i) com canal estruturado de recusa. |
| `symmath::complex_conjugate` (std::optional<Expression> · 1 param) | `include/symmath/algebra/complex.hpp:32` | 1 | `/**` Conjuga um complexo literal em Q(i) invertendo o sinal da parte imaginária. |
| `symmath::complex_conjugate_report` (FrontierReport · 1 param) | `include/symmath/algebra/complex.hpp:38` | 1 | `/**` Relata o conjugado de um valor com canal estruturado de recusa. |
| `symmath::complex_expand` (Expression · 1 param) | `include/symmath/algebra/complex.hpp:18` | 1 | `/**` Expande a expressão tratando os componentes como complexos exatos em Q(i). |
| `symmath::complex_expand` (Expression · 2 param) | `include/symmath/algebra/complex.hpp:25` | 1 | `/**` Expande a expressão como complexo exato em Q(i) sob hipóteses. |
| `symmath::default_rewrite_functors` (std::vector<RewriteFunctor> · 1 param) | `include/symmath/algebra/simplify.hpp:72` | 1 | `/**` Lista as transformações predefinidas por escopo na representação leve. |
| `symmath::default_transformations` (std::vector<ExprFunction> · 1 param) | `include/symmath/algebra/simplify.hpp:79` | 1 | `/**` Lista as transformações predefinidas por escopo na representação legada. |
| `symmath::degree` (DegreeResult · 2 param) | `include/symmath/algebra/polynomial.hpp:125` | 1 | `/**` Obtém o grau de uma expressão em uma variável como resultado triestado. |
| `symmath::denest_radical` (Expression · 2 param) | `include/symmath/algebra/trigonometric.hpp:116` | 1 | `//` Desaninha raízes aninhadas `√(a ± b√d)` e `∛(a ± b√d)` somente |
| `symmath::denominator` (Expression · 1 param) | `include/symmath/algebra/structural.hpp:30` | 1 | `/**` Extrai o denominador de uma fração reconhecível. |
| `symmath::domain_restrictions` (std::vector<DomainRestriction> · 1 param) | `include/symmath/algebra/rational.hpp:118` | 1 | `/**` Lista as restrições de domínio explícitas de uma expressão. |
| `symmath::eliminate` (GroebnerResult · 5 param) | `include/symmath/algebra/groebner.hpp:203` | 5 | `/**` Elimina variáveis de um conjunto de geradores calculando a base de eliminação LEX. |
| `symmath::evaluate_at_replacements` (std::vector<Expression> · 3 param) | `include/symmath/algebra/structural.hpp:96` | 3 | `/**` Avalia uma expressão por uma lista de substituições individuais, na ordem recebida. |
| `symmath::exp_to_trig` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:59` | 1 | `/**` Converte exponenciais de volta para formas trigonométricas. |
| `symmath::expand` (Expression · 1 param) | `include/symmath/algebra/expand.hpp:31` | 1 | `/**` Expande apenas o nível superior de uma expressão. |
| `symmath::expand` (Expression · 2 param) | `include/symmath/algebra/expand.hpp:38` | 1 | `/**` Expande apenas o nível superior de uma expressão sob hipóteses. |
| `symmath::expand` (Expression · 2 param) | `include/symmath/algebra/expand.hpp:61` | 1 | `/**` Expande sobre Q e reduz os coeficientes módulo o primo `p` (resíduo |
| `symmath::expand_all` (Expression · 1 param) | `include/symmath/algebra/expand.hpp:82` | 1 | `/**` Expande recursivamente as subestruturas aritméticas (Add/Mul/Pow) de uma expressão. |
| `symmath::expand_all` (Expression · 2 param) | `include/symmath/algebra/expand.hpp:89` | 1 | `/**` Expande recursivamente todas as subestruturas sob hipóteses. |
| `symmath::expand_all_report` (FrontierReport · 1 param) | `include/symmath/algebra/expand.hpp:107` | 1 | `/**` Relata a expansão recursiva completa com canal estruturado de recusa. |
| `symmath::expand_all_report` (FrontierReport · 2 param) | `include/symmath/algebra/expand.hpp:112` | 2 | `/**` Relata a expansão recursiva completa sob hipóteses com canal estruturado de recusa. |
| `symmath::expand_log` (Expression · 2 param) | `include/symmath/algebra/expand.hpp:131` | 1 | `/**` Decompõe logaritmos sob hipóteses de positividade: log(u·v) = log u + log v |
| `symmath::expand_report` (FrontierReport · 2 param) | `include/symmath/algebra/expand.hpp:73` | 1 | `/**` Relata a expansão módulo primo com canal estruturado de recusa. |
| `symmath::expand_report` (FrontierReport · 1 param) | `include/symmath/algebra/expand.hpp:96` | 1 | `/**` Relata a expansão de nível superior com canal estruturado de recusa. |
| `symmath::expand_report` (FrontierReport · 2 param) | `include/symmath/algebra/expand.hpp:101` | 1 | `/**` Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa. |
| `symmath::exponent` (std::optional<Expression> · 2 param) | `include/symmath/algebra/polynomial.hpp:118` | 1 | `/**` Obtém o expoente máximo de uma variável na expressão. |
| `symmath::factor` (Expression · 1 param) | `include/symmath/algebra/factor.hpp:23` | 1 | `/**` Fatora um polinômio sobre Q. |
| `symmath::factor` (Expression · 2 param) | `include/symmath/algebra/factor.hpp:30` | 1 | `/**` Fatora um polinômio sobre Q sob hipóteses. |
| `symmath::factor_complete` (Expression · 1 param) | `include/symmath/algebra/factor.hpp:80` | 1 | `/**` Fatora completamente um polinômio sobre Q. |
| `symmath::factor_complete` (Expression · 2 param) | `include/symmath/algebra/factor.hpp:87` | 1 | `/**` Fatora completamente um polinômio sobre Q sob hipóteses. |
| `symmath::factor_content_and_primitive` (FactorTermsResult · 1 param) | `include/symmath/algebra/factor.hpp:101` | 1 | `/**` Separa o conteúdo racional de Gauss de um polinômio e sua parte primitiva. |
| `symmath::factor_list` (std::vector<FactorEntry> · 1 param) | `include/symmath/algebra/factor.hpp:53` | 1 | `/**` Lista os fatores de um polinômio sobre Q com multiplicidade. |
| `symmath::factor_list_report` (FactorListReport · 1 param) | `include/symmath/algebra/factor.hpp:72` | 1 | `/**` Lista os fatores de um polinômio sobre Q com multiplicidade, nomeando a recusa. |
| `symmath::factor_report` (FrontierReport · 1 param) | `include/symmath/algebra/factor.hpp:108` | 1 | `/**` Relata a fatoração sobre Q nomeando interrupções da varredura de raízes. |
| `symmath::factor_report` (FrontierReport · 2 param) | `include/symmath/algebra/factor.hpp:113` | 2 | `/**` Relata a fatoração sobre Q sob hipóteses nomeando interrupções da varredura de raízes. |
| `symmath::factor_terms` (Expression · 2 param) | `include/symmath/algebra/factor.hpp:38` | 1 | `/**` Extrai os fatores que não dependem da variável indicada. |
| `symmath::first` (Result<Expression> · 1 param) | `include/symmath/algebra/structural.hpp:44` | 1 | `/**` Extrai a primeira parte de uma expressão. |
| `symmath::full_simplify` (Expression · 1 param) | `include/symmath/algebra/simplify.hpp:127` | 1 | `/**` Simplifica uma expressão em escopo estendido. |
| `symmath::full_simplify` (Expression · 2 param) | `include/symmath/algebra/simplify.hpp:134` | 1 | `/**` Simplifica uma expressão em escopo estendido sob hipóteses. |
| `symmath::full_simplify` (Expression · 3 param) | `include/symmath/algebra/simplify.hpp:142` | 2 | `/**` Simplifica uma expressão em escopo estendido com opções explícitas. |
| `symmath::full_simplify_report` (FrontierReport · 2 param) | `include/symmath/algebra/simplify.hpp:252` | 2 | `/**` Relata a simplificação em escopo estendido com canal estruturado de recusa. |
| `symmath::full_simplify_with_domain` (GuardedExpression · 2 param) | `include/symmath/algebra/simplify.hpp:218` | 2 | `/**` Simplifica em escopo estendido com as condições `Nonzero` dos denominadores geradas. |
| `symmath::full_simplify_with_domain` (GuardedExpression · 3 param) | `include/symmath/algebra/simplify.hpp:227` | 2 | `/**` Simplifica em escopo estendido com condições de domínio geradas e opções explícitas. |
| `symmath::function_expand` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:66` | 1 | `/**` Expande a superfície trigonométrica e distribui sobre a forma resultante. |
| `symmath::groebner` (GroebnerResult · 5 param) | `include/symmath/algebra/groebner.hpp:125` | 5 | `/**` Computa a base reduzida de Groebner de um conjunto de geradores. |
| `symmath::groebner_compare_exponents` (int · 3 param) | `include/symmath/algebra/groebner.hpp:255` | 2 | `/**` Compara dois vetores de expoentes segundo uma ordem monomial. |
| `symmath::groebner_gf` (GroebnerDomain · 1 param) | `include/symmath/algebra/groebner.hpp:62` | 1 | `/**` Constrói o domínio de coeficientes sobre o corpo finito de característica indicada. |
| `symmath::groebner_is_prime` (bool · 1 param) | `include/symmath/algebra/groebner.hpp:68` | 1 | `/**` Testa se o valor inteiro é número primo. |
| `symmath::groebner_monic` (GroebnerExpressionResult · 3 param) | `include/symmath/algebra/groebner.hpp:311` | 3 | `/**` Normaliza um polinômio dividindo pelo seu coeficiente líder. |
| `symmath::groebner_order_name` (const char* · 1 param) | `include/symmath/algebra/groebner.hpp:40` | 1 | `/**` Devolve o nome estável da ordem monomial indicada. |
| `symmath::groebner_qq` (GroebnerDomain · 0 param) | `include/symmath/algebra/groebner.hpp:55` | 1 | `/**` Constrói o domínio de coeficientes sobre os racionais. |
| `symmath::groebner_s_polynomial` (GroebnerExpressionResult · 5 param) | `include/symmath/algebra/groebner.hpp:323` | 5 | `/**` Calcula o S-polinômio de dois polinômios conforme a seção 5 do documento. |
| `symmath::groebner_solve_system` (GroebnerSolveResult · 3 param) | `include/symmath/algebra/groebner.hpp:243` | 3 | `/**` Resolve um sistema polinomial não-linear pela base LEX sobre QQ com substituição retroativa. |
| `symmath::groebner_status_name` (const char* · 1 param) | `include/symmath/algebra/groebner.hpp:91` | 1 | `/**` Devolve o nome estável do status de um cálculo de Groebner. |
| `symmath::groebner_verification_name` (const char* · 1 param) | `include/symmath/algebra/groebner.hpp:353` | 1 | `/**` Devolve o nome estável do veredito de verificação de base de Groebner. |
| `symmath::groebner_verify` (GroebnerVerificationResult · 6 param) | `include/symmath/algebra/groebner.hpp:375` | 6 | `/**` Verifica independentemente se um candidato é a base reduzida de Groebner dos geradores dados. |
| `symmath::ideal_contains` (bool · 6 param) | `include/symmath/algebra/groebner.hpp:188` | 5 | `/**` Testa se um polinômio pertence ao ideal gerado por uma base pelo resto normal. |
| `symmath::is_groebner` (bool · 5 param) | `include/symmath/algebra/groebner.hpp:172` | 5 | `/**` Testa se um conjunto é base de Groebner pelo critério de Buchberger. |
| `symmath::last` (Result<Expression> · 1 param) | `include/symmath/algebra/structural.hpp:50` | 1 | `/**` Extrai a última parte de uma expressão. |
| `symmath::length` (long long · 1 param) | `include/symmath/algebra/structural.hpp:64` | 1 | `/**` Conta as partes diretas da raiz de uma expressão. |
| `symmath::monomial_divides` (bool · 2 param) | `include/symmath/algebra/groebner.hpp:264` | 1 | `/**` Testa se o monômio de expoentes a divide o monômio de expoentes b. |
| `symmath::monomial_lcm` (std::vector<long long> · 2 param) | `include/symmath/algebra/groebner.hpp:281` | 2 | `/**` Calcula o mínimo múltiplo comum de dois monômios dados por vetores de expoentes. |
| `symmath::monomial_list` (std::vector<Expression> · 1 param) | `include/symmath/algebra/polynomial.hpp:96` | 1 | `/**` Lista os monômios distintos de uma expressão. |
| `symmath::monomial_quotient` (std::optional<std::vector<long long>> · 2 param) | `include/symmath/algebra/groebner.hpp:272` | 2 | `/**` Calcula o quociente de dois monômios dados por vetores de expoentes. |
| `symmath::monomials_coprime` (bool · 2 param) | `include/symmath/algebra/groebner.hpp:290` | 1 | `/**` Testa se dois monômios dados por vetores de expoentes são coprimos. |
| `symmath::n_evaluate` (Expression · 1 param) | `include/symmath/algebra/structural.hpp:153` | 1 | `/**` Avalia numericamente os nós exatamente avaliáveis de uma expressão. |
| `symmath::n_evaluate` (Expression · 2 param) | `include/symmath/algebra/structural.hpp:160` | 1 | `/**` Avalia numericamente os nós exatamente avaliáveis sob hipóteses. |
| `symmath::numerator` (Expression · 1 param) | `include/symmath/algebra/structural.hpp:24` | 1 | `/**` Extrai o numerador de uma fração reconhecível. |
| `symmath::parity` (ParityReport · 2 param) | `include/symmath/algebra/parity.hpp:53` | 1 | `/**` Classifica a paridade de uma função em uma variável provando a identidade por canonicalização. |
| `symmath::parity_assumption` (std::optional<Assumption> · 2 param) | `include/symmath/algebra/parity.hpp:61` | 2 | `/**` Converte uma paridade provada em hipótese de paridade para um sujeito abstrato. |
| `symmath::parity_name` (const char* · 1 param) | `include/symmath/algebra/parity.hpp:38` | 1 | `/**` Devolve o nome estável de um tipo de paridade. |
| `symmath::part` (Result<Expression> · 2 param) | `include/symmath/algebra/structural.hpp:38` | 1 | `/**` Extrai uma parte de uma expressão segundo um índice. |
| `symmath::part_path` (Result<Expression> · 2 param) | `include/symmath/algebra/structural.hpp:58` | 1 | `/**` Extrai uma parte aninhada por um caminho de índices. |
| `symmath::piecewise_expand` (Expression · 1 param) | `include/symmath/algebra/expand.hpp:120` | 1 | `/**` Expande Add, Mul e potências de expoente inteiro não negativo literal sobre os casos de um Piecewise. |
| `symmath::polynomial_discriminant` (std::optional<Expression> · 2 param) | `include/symmath/algebra/polynomial.hpp:186` | 1 | `/**` Calcula o discriminante clássico de um polinômio sobre Q[v]. |
| `symmath::polynomial_discriminant_report` (FrontierReport · 2 param) | `include/symmath/algebra/polynomial.hpp:191` | 2 | `/**` Relata o discriminante de um polinômio com canal estruturado de recusa. |
| `symmath::polynomial_gcd` (Expression · 2 param) | `include/symmath/algebra/polynomial.hpp:151` | 1 | `/**` Calcula o MDC polinomial de dois polinômios sobre Q[v]. |
| `symmath::polynomial_gcd_report` (FrontierReport · 2 param) | `include/symmath/algebra/polynomial.hpp:159` | 1 | `/**` Relata o MDC polinomial nomeando cada frente de ausência da face pura. |
| `symmath::polynomial_quotient` (Expression · 3 param) | `include/symmath/algebra/polynomial.hpp:134` | 2 | `/**` Calcula o quociente da divisão polinomial sobre Q[v]. |
| `symmath::polynomial_reduce` (GroebnerReductionResult · 6 param) | `include/symmath/algebra/groebner.hpp:156` | 6 | `/**` Calcula o resto normal de um polinômio pela lista de divisores indicada. |
| `symmath::polynomial_remainder` (Expression · 3 param) | `include/symmath/algebra/polynomial.hpp:143` | 2 | `/**` Calcula o resto da divisão polinomial sobre Q[v]. |
| `symmath::polynomial_resultant` (std::optional<Expression> · 3 param) | `include/symmath/algebra/polynomial.hpp:168` | 2 | `/**` Calcula a resultante de dois polinômios sobre Q[v] com coeficientes racionais exatos. |
| `symmath::polynomial_resultant_report` (FrontierReport · 3 param) | `include/symmath/algebra/polynomial.hpp:177` | 2 | `/**` Relata a resultante de dois polinômios com canal estruturado de recusa. |
| `symmath::powdenest` (Expression · 2 param) | `include/symmath/algebra/trigonometric.hpp:97` | 1 | `/**` Deninha potências sob hipóteses: distribui Pow de produto (e colapsa |
| `symmath::power_expand` (Expression · 2 param) | `include/symmath/algebra/trigonometric.hpp:74` | 1 | `/**` Expande potências de produtos em potências dos fatores sob hipóteses. |
| `symmath::power_expand` (Expression · 2 param) | `include/symmath/algebra/trigonometric.hpp:86` | 1 | `/**` Alias fino da variante com hipóteses: não há expansão condicional. |
| `symmath::rational_reduce` (Expression · 1 param) | `include/symmath/algebra/rational.hpp:126` | 1 | `/**` Reduz uma expressão à forma racional canônica num/den. |
| `symmath::rational_reduce_report` (FrontierReport · 1 param) | `include/symmath/algebra/rational.hpp:132` | 1 | `/**` Relata a redução racional canônica com canal estruturado de recusa. |
| `symmath::refine` (Expression · 2 param) | `include/symmath/algebra/simplify.hpp:173` | 1 | `/**` Aplica avaliação condicional sob hipóteses declaradas. |
| `symmath::refine_with_domain` (GuardedExpression · 2 param) | `include/symmath/algebra/simplify.hpp:235` | 2 | `/**` Refina com as condições `Nonzero` dos denominadores geradas em vez de exigidas declaradas. |
| `symmath::simplify` (Expression · 1 param) | `include/symmath/algebra/simplify.hpp:97` | 1 | `/**` Simplifica uma expressão com conjunto controlado de transformações. |
| `symmath::simplify` (Expression · 2 param) | `include/symmath/algebra/simplify.hpp:108` | 1 | `/**` Simplifica uma expressão sob hipóteses. |
| `symmath::simplify` (Expression · 3 param) | `include/symmath/algebra/simplify.hpp:116` | 2 | `/**` Simplifica uma expressão com critério, transformações e limites explícitos. |
| `symmath::simplify` (GuardedExpression · 2 param) | `include/symmath/algebra/simplify.hpp:181` | 2 | `/**` Simplifica uma expressão guardada consumindo suas condições como premissas. |
| `symmath::simplify_report` (FrontierReport · 3 param) | `include/symmath/algebra/simplify.hpp:245` | 3 | `/**` Relata a simplificação com canal estruturado de recusa. |
| `symmath::simplify_with_domain` (GuardedExpression · 2 param) | `include/symmath/algebra/simplify.hpp:201` | 2 | `/**` Simplifica com as condições `Nonzero` dos denominadores geradas em vez de exigidas. |
| `symmath::simplify_with_domain` (GuardedExpression · 3 param) | `include/symmath/algebra/simplify.hpp:210` | 2 | `/**` Simplifica com condições de domínio geradas sob critério, transformações e limites explícitos. |
| `symmath::square_free_decomposition` (SquareFreeResult · 2 param) | `include/symmath/algebra/polynomial.hpp:225` | 2 | `/**` Decompõe um polinômio em classes de multiplicidade sobre Q na variável indicada. |
| `symmath::substitute` (Expression · 2 param) | `include/symmath/algebra/structural.hpp:79` | 2 | `/**` Substitui profundamente e simultaneamente pares origem e substituto em uma expressão. |
| `symmath::substitute` (Expression · 2 param) | `include/symmath/algebra/structural.hpp:87` | 2 | `/**` Substitui profundamente pares origem e substituto vindos de um vetor. |
| `symmath::substitute` (Expression · 3 param) | `include/symmath/algebra/structural.hpp:107` | 2 | `/**` Substitui uma única ocorrência origem por substituto em uma expressão. |
| `symmath::substitute` (Expression · 3 param) | `include/symmath/algebra/structural.hpp:120` | 1 | `/**` Substitui a cabeça de todos os nós FnKind::from por FnKind::to, |
| `symmath::substitute` (GuardedExpression · 2 param) | `include/symmath/algebra/structural.hpp:128` | 2 | `/**` Substitui em uma expressão guardada propagando as condições de domínio. |
| `symmath::substitute` (GuardedExpression · 2 param) | `include/symmath/algebra/structural.hpp:136` | 2 | `/**` Substitui em uma expressão guardada propagando as condições de domínio pela substituição. |
| `symmath::substitute` (GuardedExpression · 3 param) | `include/symmath/algebra/structural.hpp:145` | 2 | `/**` Substitui uma ocorrência em uma expressão guardada propagando as condições de domínio. |
| `symmath::terms_list` (std::vector<Expression> · 1 param) | `include/symmath/algebra/polynomial.hpp:102` | 1 | `/**` Lista os termos somados de uma expressão. |
| `symmath::together` (Expression · 1 param) | `include/symmath/algebra/rational.hpp:20` | 1 | `/**` Coloca uma soma de frações sobre denominador comum único. |
| `symmath::together_report` (FrontierReport · 1 param) | `include/symmath/algebra/rational.hpp:71` | 1 | `/**` Relata a colocação sobre denominador comum com canal estruturado de recusa. |
| `symmath::transformation_scope_name` (const char* · 1 param) | `include/symmath/algebra/simplify.hpp:48` | 1 | `/**` Devolve o nome estável do escopo de transformações de simplificação. |
| `symmath::trig_expand` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:28` | 1 | `/**` Reescreve produtos e potências trigonométricas como somas lineares dos mesmos ângulos. |
| `symmath::trig_factor` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:34` | 1 | `/**` Fatora combinações trigonométricas como polinômio sobre átomos trigonométricos. |
| `symmath::trig_factor_report` (FrontierReport · 1 param) | `include/symmath/algebra/trigonometric.hpp:40` | 1 | `/**` Relata a fatoração trigonométrica nomeando as frentes de recusa do pipeline. |
| `symmath::trig_reduce` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:46` | 1 | `/**` Reduz potências e argumentos duplos trigonométricos na direção inversa de trig_expand. |
| `symmath::trig_to_exp` (Expression · 1 param) | `include/symmath/algebra/trigonometric.hpp:53` | 1 | `/**` Converte formas trigonométricas em exponenciais complexas. |

## Internal (576)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::Coeff::bits` (int · 0 param) | `src/algebra/groebner.cpp:67` | 8 | `/**` Obtém o número de bits significativos do coeficiente. |
| `symmath::Coeff::gf_value` (Coeff · 2 param) | `src/algebra/groebner.cpp:45` | 8 | `/**` Constrói um coeficiente sobre GF(p) reduzindo o valor módulo o primo. |
| `symmath::Coeff::is_one` (bool · 0 param) | `src/algebra/groebner.cpp:62` | 1 | `/**` Testa se o coeficiente é um no corpo de coeficientes dele. |
| `symmath::Coeff::is_zero` (bool · 0 param) | `src/algebra/groebner.cpp:57` | 1 | `/**` Testa se o coeficiente é zero no corpo de coeficientes dele. |
| `symmath::Coeff::qq` (Coeff · 1 param) | `src/algebra/groebner.cpp:34` | 5 | `/**` Constrói um coeficiente sobre os racionais a partir de um Rational. |
| `symmath::Ctx::check_poly` (bool · 1 param) | `src/algebra/groebner.cpp:228` | 18 | `/**` Atualiza a telemetria de um polinômio e aplica os tetos de grau, termos e bits. |
| `symmath::Ctx::check_timeout` (bool · 0 param) | `src/algebra/groebner.cpp:215` | 8 | `/**` Verifica o limite de tempo do contexto de Groebner. |
| `symmath::Ctx::fail` (bool · 2 param) | `src/algebra/groebner.cpp:204` | 7 | `/**` Registra o primeiro erro de um contexto de Groebner preservando o erro anterior. |
| `symmath::DoubleView::as_approximate_double` (DoubleView · 1 param) | `src/algebra/structural.cpp:645` | 5 | `/**` Lê um valor numérico ou racional como visão double defensiva. |
| `symmath::DoubleView::eval_add_or_mul` (Expression · 1 param) | `src/algebra/structural.cpp:906` | 7 | `/**` Avalia um nó Add ou Mul dobrando somas e produtos numéricos lineares quando possível. |
| `symmath::DoubleView::eval_children` (std::optional<std::pair<std::vector<Expression>, bool>> · 1 param) | `src/algebra/structural.cpp:887` | 13 | `/**` Avalia recursivamente os filhos de um nó bottom-up registrando se houve mudança. |
| `symmath::DoubleView::eval_complex_node` (Expression · 1 param) | `src/algebra/structural.cpp:955` | 7 | `/**` Avalia apenas as partes internas de um nó Complex sem aritmética entre complexos. |
| `symmath::DoubleView::eval_fn_node` (Expression · 1 param) | `src/algebra/structural.cpp:934` | 15 | `/**` Avalia um nó de função builtin de um argumento dobrando valores exatos ou transcendentais. |
| `symmath::DoubleView::eval_numeric_node` (Expression · 1 param) | `src/algebra/structural.cpp:880` | 1 | `/**` Declaração antecipada do despachante de avaliação numérica recursiva. |
| `symmath::DoubleView::eval_numeric_node` (Expression · 1 param) | `src/algebra/structural.cpp:968` | 106 | `/**` Avalia um nó numérico recursivamente despachando por tipo. |
| `symmath::DoubleView::eval_pow_node` (Expression · 1 param) | `src/algebra/structural.cpp:919` | 9 | `/**` Avalia um nó Pow dobrando a potência numérica de dois argumentos quando possível. |
| `symmath::DoubleView::fold_fn_exact` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:771` | 85 | `/**` Avalia Sign, Abs ou Floor exatos sobre um racional. |
| `symmath::DoubleView::fold_fn_trans` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:863` | 11 | `/**` Avalia funções transcendentes sobre literal totalmente avaliado via double. |
| `symmath::DoubleView::fold_linear` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:691` | 12 | `/**` Dobra uma soma ou produto de filhos já avaliados. |
| `symmath::DoubleView::fold_pow` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:730` | 34 | `/**` Avalia uma potência pós-avaliação exata ou via double. |
| `symmath::DoubleView::fold_rat_int_pow` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:710` | 13 | `/**` Eleva uma base racional a expoente inteiro exato. |
| `symmath::DoubleView::linear_approximate_step` (bool · 5 param) | `src/algebra/structural.cpp:660` | 24 | `/**` Acumula um filho numérico em uma soma ou produto exato ou aproximado. |
| `symmath::DoubleView::rational_to_double` (DoubleView · 1 param) | `src/algebra/structural.cpp:635` | 4 | `/**` Converte um racional em visão double defensiva. |
| `symmath::absolute_fn_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:322` | 6 | `/**` Remove Abs de um argumento declarado positivo. |
| `symmath::accumulate_coefficient` (std::optional<CanonPoly> · 3 param) | `src/algebra/polynomial.cpp:122` | 13 | `/**` Acumula os coeficientes dos monômios com o expoente indicado de uma variável. |
| `symmath::add_c` (LitC · 2 param) | `src/algebra/complex.cpp:73` | 1 | `/**` Soma dois pares literais em Q(i) na representação compartilhada. |
| `symmath::add_candidate` (void · 3 param) | `src/algebra/simplify.cpp:563` | 9 | `/**` Acrescenta uma candidata à busca respeitando orçamento e unicidade. |
| `symmath::add_lit` (std::optional<LitC> · 2 param) | `src/algebra/complex.cpp:112` | 10 | `/**` Avalia uma soma de termos como par literal em Q(i) dentro do limite de profundidade. |
| `symmath::add_poly` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:313` | 22 | `/**` Soma dois polinômios internos cancelando termos de mesmo expoente e mantendo a ordem. |
| `symmath::addition_fn_rule` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:174` | 11 | `/**` Expande uma função da família trigonométrica ou hiperbólica de soma de dois termos. |
| `symmath::addition_formula` (std::optional<Expression> · 3 param) | `src/algebra/trigonometric.cpp:86` | 82 | `/**` Aplica a fórmula de adição de uma função trigonométrica ou hiperbólica. |
| `symmath::algebra_detail::add_terms` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:85` | 4 | `/**` Converte e soma termos como razão de polinômios canônicos. |
| `symmath::algebra_detail::as_linear` (std::optional<LinearForm> · 3 param) | `src/algebra/simplify_detail.cpp:605` | 18 | `/**` Extrai a forma linear de um polinômio canônico em um átomo. |
| `symmath::algebra_detail::as_linear` (std::optional<LinearForm> · 3 param) | `src/algebra/simplify_detail.hpp:192` | 2 | `/**` Extrai a forma linear de um polinômio canônico univariado em um átomo. |
| `symmath::algebra_detail::atom_keys_of` (std::vector<AtomId> · 1 param) | `src/algebra/simplify_detail.cpp:266` | 9 | `/**` Lista os átomos distintos de um polinômio canônico. |
| `symmath::algebra_detail::collect_atoms` (std::optional<AtomMap> · 2 param) | `src/algebra/simplify_detail.cpp:174` | 7 | `/**` Coleta os átomos expressionalmente presentes na árvore. |
| `symmath::algebra_detail::collect_atoms` (std::optional<AtomMap> · 2 param) | `src/algebra/simplify_detail.hpp:32` | 1 | `/**` Coleta os átomos expressionalmente presentes na árvore. |
| `symmath::algebra_detail::collect_denominators` (void · 2 param) | `src/algebra/simplify_detail.cpp:594` | 3 | `/**` Coleta os denominadores estruturais de uma expressão em pré-ordem com deduplicação. |
| `symmath::algebra_detail::collect_denominators` (void · 2 param) | `src/algebra/simplify_detail.hpp:177` | 1 | `/**` Coleta os denominadores estruturais de uma expressão em pré-ordem com deduplicação. |
| `symmath::algebra_detail::degree_in` (long long · 2 param) | `src/algebra/simplify_detail.cpp:162` | 5 | `/**` Obtém o expoente de um átomo em um monômio. |
| `symmath::algebra_detail::degree_in` (long long · 2 param) | `src/algebra/simplify_detail.hpp:56` | 1 | `/**` Obtém o expoente de um átomo em um monômio. |
| `symmath::algebra_detail::fold_rat_fn` (std::optional<RatFn> · 4 param) | `src/algebra/simplify_detail.cpp:63` | 13 | `/**` Dobra uma lista de partes convertidas a `RatFn` com `combine` (rf_add/rf_mul): |
| `symmath::algebra_detail::is_negative_integer_power` (bool · 1 param) | `src/algebra/simplify_detail.cpp:126` | 3 | `/**` Testa se uma expressão é uma potência com expoente inteiro negativo. |
| `symmath::algebra_detail::linear_root` (Rational · 1 param) | `src/algebra/simplify_detail.cpp:629` | 4 | `/**` Obtém a raiz de uma forma linear. |
| `symmath::algebra_detail::linear_root` (Rational · 1 param) | `src/algebra/simplify_detail.hpp:200` | 1 | `/**` Calcula a raiz de uma forma linear. |
| `symmath::algebra_detail::monic_scale` (CanonPoly · 1 param) | `src/algebra/simplify_detail.cpp:251` | 9 | `/**` Normaliza um polinômio escalando-o para forma mônica. |
| `symmath::algebra_detail::mono_mentions` (bool · 2 param) | `src/algebra/simplify_detail.cpp:149` | 6 | `/**` Testa se um monômio menciona um átomo. |
| `symmath::algebra_detail::mono_mentions` (bool · 2 param) | `src/algebra/simplify_detail.hpp:49` | 1 | `/**` Testa se um monômio menciona um átomo. |
| `symmath::algebra_detail::mul_factors` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:98` | 4 | `/**` Converte e multiplica fatores como razão de polinômios canônicos. |
| `symmath::algebra_detail::negative_integer_rational_exponent` (std::optional<long long> · 1 param) | `src/algebra/simplify_detail.cpp:110` | 10 | `/**` Obtém a magnitude de um expoente inteiro negativo de um nó Pow de dois argumentos. |
| `symmath::algebra_detail::poly_degree_in` (long long · 2 param) | `src/algebra/simplify_detail.cpp:214` | 6 | `/**` Obtém o grau máximo de um átomo em um polinômio. |
| `symmath::algebra_detail::poly_degree_in` (long long · 2 param) | `src/algebra/simplify_detail.hpp:78` | 1 | `/**` Obtém o grau máximo de um átomo em um polinômio canônico. |
| `symmath::algebra_detail::poly_eval_at` (std::optional<Rational> · 4 param) | `src/algebra/simplify_detail.cpp:229` | 11 | `/**` Avalia um polinômio univariado exatamente em um racional. |
| `symmath::algebra_detail::poly_eval_at` (std::optional<Rational> · 4 param) | `src/algebra/simplify_detail.hpp:88` | 2 | `/**` Avalia um polinômio univariado exatamente em um racional. |
| `symmath::algebra_detail::poly_gcd` (std::optional<CanonPoly> · 3 param) | `src/algebra/simplify_detail.cpp:497` | 15 | `/**` Calcula o gcd mônico de dois polinômios univariados do mesmo átomo por Euclides. |
| `symmath::algebra_detail::poly_gcd` (std::optional<CanonPoly> · 3 param) | `src/algebra/simplify_detail.hpp:167` | 1 | `/**` Calcula o gcd mônico de dois polinômios univariados do mesmo átomo por Euclides. |
| `symmath::algebra_detail::poly_mentions` (bool · 2 param) | `src/algebra/simplify_detail.cpp:202` | 5 | `/**` Testa se um polinômio menciona um átomo. |
| `symmath::algebra_detail::poly_mentions` (bool · 2 param) | `src/algebra/simplify_detail.hpp:71` | 1 | `/**` Testa se um polinômio canônico menciona um átomo. |
| `symmath::algebra_detail::poly_one` (CanonPoly · 0 param) | `src/algebra/simplify_detail.cpp:19` | 5 | `/**` Constrói o polinômio canônico constante 1. |
| `symmath::algebra_detail::poly_univariate_in` (bool · 2 param) | `src/algebra/simplify_detail.cpp:189` | 6 | `/**` Testa se um polinômio é univariado em um átomo. |
| `symmath::algebra_detail::poly_univariate_in` (bool · 2 param) | `src/algebra/simplify_detail.hpp:64` | 1 | `/**` Testa se um polinômio é univariado em um átomo. |
| `symmath::algebra_detail::pow_rational` (std::optional<Rational> · 3 param) | `src/algebra/simplify_detail.cpp:49` | 9 | `/**` Eleva um racional a um expoente inteiro não negativo multiplicando dentro do orçamento. |
| `symmath::algebra_detail::render_poly` (std::optional<Expression> · 2 param) | `src/algebra/simplify_detail.cpp:138` | 4 | `/**` Converte um polinômio canônico em expressão usando o registro de átomos. |
| `symmath::algebra_detail::render_poly` (std::optional<Expression> · 2 param) | `src/algebra/simplify_detail.hpp:41` | 1 | `/**` Converte um polinômio canônico em expressão usando o registro de átomos. |
| `symmath::algebra_detail::rf_add` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:421` | 7 | `/**` Soma duas razões de polinômios canônicos. |
| `symmath::algebra_detail::rf_add` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.hpp:114` | 1 | `/**` Soma duas razões de polinômios canônicos. |
| `symmath::algebra_detail::rf_den_is_one` (bool · 1 param) | `src/algebra/simplify_detail.cpp:486` | 3 | `/**` Testa se o denominador de uma razão é o polinômio unitário. |
| `symmath::algebra_detail::rf_den_is_one` (bool · 1 param) | `src/algebra/simplify_detail.hpp:144` | 1 | `/**` Testa se o denominador de uma razão de polinômios é o polinômio unitário. |
| `symmath::algebra_detail::rf_from_expr` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:298` | 115 | `/**` Converte uma expressão em razão de polinômios canônicos. |
| `symmath::algebra_detail::rf_from_expr` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.hpp:105` | 2 | `/**` Converte uma expressão em razão de polinômios canônicos. |
| `symmath::algebra_detail::rf_mul` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:436` | 6 | `/**` Multiplica duas razões de polinômios canônicos. |
| `symmath::algebra_detail::rf_mul` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.hpp:122` | 1 | `/**` Multiplica duas razões de polinômios canônicos. |
| `symmath::algebra_detail::rf_pow` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.cpp:461` | 19 | `/**` Eleva uma razão de polinômios a expoente inteiro. |
| `symmath::algebra_detail::rf_pow` (std::optional<RatFn> · 3 param) | `src/algebra/simplify_detail.hpp:138` | 1 | `/**` Eleva uma razão de polinômios canônicos a um expoente inteiro. |
| `symmath::algebra_detail::rf_reciprocal` (std::optional<RatFn> · 2 param) | `src/algebra/simplify_detail.cpp:449` | 4 | `/**` Inverte uma razão de polinômios trocando numerador e denominador. |
| `symmath::algebra_detail::rf_reciprocal` (std::optional<RatFn> · 2 param) | `src/algebra/simplify_detail.hpp:130` | 1 | `/**` Calcula o recíproco de uma razão de polinômios canônicos. |
| `symmath::algebra_detail::rf_reduce` (std::optional<RatFn> · 2 param) | `src/algebra/simplify_detail.cpp:519` | 30 | `/**` Cancela fatores comuns entre numerador e denominador de uma razão. |
| `symmath::algebra_detail::rf_reduce` (std::optional<RatFn> · 2 param) | `src/algebra/simplify_detail.hpp:151` | 1 | `/**` Cancela fatores comuns entre numerador e denominador de uma razão. |
| `symmath::algebra_detail::rf_to_expr` (std::optional<Expression> · 2 param) | `src/algebra/simplify_detail.cpp:556` | 10 | `/**` Converte uma razão de polinômios em expressão. |
| `symmath::algebra_detail::rf_to_expr` (std::optional<Expression> · 2 param) | `src/algebra/simplify_detail.hpp:158` | 1 | `/**` Converte uma razão de polinômios em expressão. |
| `symmath::algebra_detail::shared_atoms` (std::vector<AtomId> · 1 param) | `src/algebra/simplify_detail.cpp:281` | 7 | `/**` Lista os átomos presentes tanto no numerador quanto no denominador de uma razão. |
| `symmath::algebra_detail::walk_atoms` (void · 3 param) | `src/algebra/simplify_detail.cpp:32` | 9 | `/**` Registra recursivamente os átomos de uma expressão no mapa de átomos dentro do orçamento. |
| `symmath::algebra_detail::walk_denominators` (void · 2 param) | `src/algebra/simplify_detail.cpp:577` | 8 | `/**` Coleta recursivamente as bases de potências com expoente inteiro negativo sem duplicar. |
| `symmath::already_condioned` (bool · 2 param) | `src/algebra/rational.cpp:89` | 5 | `/**` Testa se uma condição Nonzero sobre o sujeito já está entre as condições dadas. |
| `symmath::already_listed` (bool · 2 param) | `src/algebra/simplify.cpp:541` | 5 | `/**` Testa se uma candidata já está na lista de formas geradas. |
| `symmath::apart` (Expression · 1 param) | `src/algebra/rational.cpp:497` | 3 | `/**` Decompõe uma expressão racional em frações parciais. |
| `symmath::apart` (Expression · 2 param) | `src/algebra/rational.cpp:507` | 5 | `/**` Decompõe uma expressão racional em frações parciais na variável indicada. |
| `symmath::apart_report` (FrontierReport · 1 param) | `src/algebra/rational.cpp:591` | 3 | `/**` Relata a decomposição em frações parciais com canal estruturado de recusa. |
| `symmath::apart_report` (FrontierReport · 2 param) | `src/algebra/rational.cpp:601` | 5 | `/**` Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa. |
| `symmath::apart_tagged` (Tagged · 2 param) | `src/algebra/rational.cpp:417` | 26 | `/**` Decompõe em frações parciais rotulando o motivo de ausência. |
| `symmath::append_basis` (bool · 3 param) | `src/algebra/groebner.cpp:788` | 11 | `/**` Acrescenta um polinômio mônico à base descartando duplicatas exatas. |
| `symmath::apply_choice` (Expression · 3 param) | `src/algebra/simplify.cpp:748` | 16 | `/**` Escolhe entre entrada e candidatas ordenadas por custo com exceção de avaliação fechada. |
| `symmath::apply_others` (Expression · 3 param) | `src/algebra/expand.cpp:873` | 44 | `/**` Aplica outros operandos aos valores de casos de um Piecewise por soma ou produto. |
| `symmath::apply_rewrite` (Expression · 2 param) | `src/algebra/simplify.cpp:820` | 4 | `/**` Aplica um functor de reescrita a uma expressão. |
| `symmath::assemble` (Expression · 1 param) | `src/algebra/factor.cpp:25` | 5 | `/**` Monta o produto final de fatores fatorados. |
| `symmath::assemble_decomposition` (std::optional<Expression> · 4 param) | `src/algebra/rational.cpp:393` | 17 | `/**` Monta a decomposição completa de frações parciais com quociente. |
| `symmath::assemble_pieces` (Expression · 2 param) | `src/algebra/factor.cpp:46` | 11 | `/**` Monta o produto final de um resultado de fatoração com conteúdo e peças. |
| `symmath::assemble_trig` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:786` | 13 | `/**` Reconstrói uma função trigonométrica a partir de uma forma de Euler reconhecida. |
| `symmath::atom_of` (std::optional<AtomId> · 1 param) | `src/algebra/polynomial.cpp:81` | 7 | `/**` Obtém o AtomId canônico de uma variável. |
| `symmath::best_candidate` (Expression · 3 param) | `src/algebra/simplify.cpp:864` | 4 | `/**` Escolhe a melhor candidata segundo o critério das opções. |
| `symmath::build_candidates` (CandidateSearch · 3 param) | `src/algebra/simplify.cpp:679` | 48 | `/**` Gera, filtra e ordena as candidatas de simplificação para uma expressão. |
| `symmath::calc_detail::angle_residue` (std::optional<Rational> · 2 param) | `src/algebra/arith_fold.cpp:388` | 8 | `/**` Reduz um ângulo racional a resíduo no intervalo de um período. |
| `symmath::calc_detail::as_powered_factor` (BasePower · 1 param) | `src/algebra/arith_fold.cpp:698` | 5 | `/**` Representa um fator como par base-expoente, tratando fator nu como expoente 1. |
| `symmath::calc_detail::assemble_fold` (std::vector<Expression> · 2 param) | `src/algebra/arith_fold.cpp:220` | 21 | `/**` Monta a soma final a partir de peças dobradas na posição de primeira aparição. |
| `symmath::calc_detail::eval_at` (Expression · 3 param) | `src/algebra/arith_fold.cpp:984` | 3 | `/**` Avalia exatamente uma expressão em um ponto substituindo e dobrando. |
| `symmath::calc_detail::eval_at` (Expression · 3 param) | `src/algebra/arith_fold.hpp:118` | 1 | `/**` Avalia exatamente uma expressão em um ponto por substituição e dobra. |
| `symmath::calc_detail::exact_power` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:337` | 9 | `/**` Calcula potência exata de base racional com expoente inteiro ou racional. |
| `symmath::calc_detail::exp_identity_of` (std::string_view · 1 param) | `src/algebra/arith_fold.cpp:266` | 6 | `/**` Obtém a view da identidade canônica de um nó exponencial. |
| `symmath::calc_detail::exponential_node_of` (std::optional<Expression> · 1 param) | `src/algebra/arith_fold.cpp:247` | 13 | `/**` Normaliza um fator como nó exponencial de identidade e^t. |
| `symmath::calc_detail::fn_exp_anchor_alive` (bool · 1 param) | `src/algebra/arith_fold.cpp:292` | 3 | `/**` Testa se um nó é Exp com argumento indexável. |
| `symmath::calc_detail::fold_exact` (Expression · 1 param) | `src/algebra/arith_fold.cpp:882` | 94 | `/**` Dobra exatamente uma árvore já avaliada sem aproximar. |
| `symmath::calc_detail::fold_exact` (Expression · 1 param) | `src/algebra/arith_fold.hpp:49` | 1 | `/**` Dobra exatamente uma árvore já avaliada sem aproximar. |
| `symmath::calc_detail::fold_fn` (Expression · 1 param) | `src/algebra/arith_fold.cpp:468` | 19 | `/**` Dobra exatamente um nó de função após dobrar seus filhos. |
| `symmath::calc_detail::fold_pow` (Expression · 1 param) | `src/algebra/arith_fold.cpp:641` | 36 | `/**` Dobra exatamente um nó de potência quando seu valor é exato. |
| `symmath::calc_detail::fold_pow` (Expression · 1 param) | `src/algebra/arith_fold.hpp:84` | 1 | `/**` Dobra exatamente uma potência quando seu valor é exato. |
| `symmath::calc_detail::fold_product` (Expression · 1 param) | `src/algebra/arith_fold.cpp:574` | 31 | `/**` Dobra exatamente o produto de uma lista de fatores. |
| `symmath::calc_detail::fold_product` (Expression · 1 param) | `src/algebra/arith_fold.hpp:78` | 1 | `/**` Dobra exatamente o produto de uma lista de fatores. |
| `symmath::calc_detail::fold_rational_powers` (Expression · 1 param) | `src/algebra/arith_fold.cpp:611` | 24 | `/**` Dobra recursivamente potências de base racional com expoente racional exato. |
| `symmath::calc_detail::fold_rational_powers` (Expression · 1 param) | `src/algebra/arith_fold.hpp:65` | 1 | `/**` Dobra potências de base racional com expoente racional exato provado. |
| `symmath::calc_detail::fold_sum` (Expression · 1 param) | `src/algebra/arith_fold.cpp:546` | 22 | `/**` Dobra exatamente a soma de uma lista de termos. |
| `symmath::calc_detail::fold_sum` (Expression · 1 param) | `src/algebra/arith_fold.hpp:72` | 1 | `/**` Dobra exatamente a soma de uma lista de termos. |
| `symmath::calc_detail::free_of` (bool · 2 param) | `src/algebra/arith_fold.cpp:736` | 5 | `/**` Testa se um símbolo não aparece livre em uma expressão. |
| `symmath::calc_detail::free_of` (bool · 2 param) | `src/algebra/arith_fold.hpp:32` | 1 | `/**` Testa se um símbolo não aparece livre em uma expressão. |
| `symmath::calc_detail::inverse_trig_rational_value` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:419` | 16 | `/**` Obtém o valor exato de uma função trigonométrica inversa em ramo principal. |
| `symmath::calc_detail::lambert_self_identity` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:496` | 44 | `/**` Aplica a identidade W(u·e^u) = u quando a faixa do ramo é decidível. |
| `symmath::calc_detail::lambert_self_identity` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.hpp:57` | 2 | `/**` Aplica a identidade W(u·e^u) = u com guarda de faixa exata. |
| `symmath::calc_detail::local_identity_fold` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:442` | 20 | `/**` Aplica identidades locais fora de zero para log, exp, arctan e valores notáveis. |
| `symmath::calc_detail::merge_exp_factors` (std::vector<Expression> · 1 param) | `src/algebra/arith_fold.cpp:301` | 29 | `/**` Funde fatores exponenciais da mesma identidade somando seus expoentes. |
| `symmath::calc_detail::merge_exponent` (Expression · 2 param) | `src/algebra/arith_fold.cpp:279` | 7 | `/**` Soma dois expoentes de exponenciais cancelando soma canonicamente nula. |
| `symmath::calc_detail::merge_power_factors` (std::optional<std::vector<Expression>> · 5 param) | `src/algebra/arith_fold.hpp:143` | 86 | `//` Funde potências da mesma base numa lista de fatores segundo a regra de soma indicada. |
| `symmath::calc_detail::merge_same_base_powers` (std::vector<Expression> · 1 param) | `src/algebra/arith_fold.cpp:718` | 10 | `/**` Funde potências da mesma base sem as guardas de expand. |
| `symmath::calc_detail::merge_same_base_powers` (std::vector<Expression> · 1 param) | `src/algebra/arith_fold.hpp:235` | 1 | `/**` Funde potências da mesma base sem as guardas de expand. |
| `symmath::calc_detail::normalize_container` (Expression · 2 param) | `src/algebra/arith_fold.cpp:760` | 105 | `/**` Normaliza recursivamente os filhos de Add, Mul e Pow aplicando uma regra ao próprio nó. |
| `symmath::calc_detail::normalize_container` (Expression · 2 param) | `src/algebra/arith_fold.hpp:109` | 1 | `/**` Normaliza recursivamente os filhos de Add, Mul e Pow aplicando uma regra ao próprio nó reconstruído. |
| `symmath::calc_detail::notable_fn_value` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:353` | 7 | `/**` Obtém o valor racional exato de uma função em ponto notável. |
| `symmath::calc_detail::pi_mul_angle` (std::optional<Rational> · 1 param) | `src/algebra/arith_fold.cpp:366` | 15 | `/**` Lê o coeficiente de um ângulo na forma c·π. |
| `symmath::calc_detail::push_legacy_mul_term` (void · 3 param) | `src/algebra/arith_fold.cpp:153` | 28 | `/**` Acrescenta um termo legado à lista de peças de dobra. |
| `symmath::calc_detail::rational_exponent_of` (std::optional<Rational> · 1 param) | `src/algebra/arith_fold.cpp:871` | 5 | `/**` Obtém o expoente racional de um nó Pow. |
| `symmath::calc_detail::rational_exponent_of` (std::optional<Rational> · 1 param) | `src/algebra/arith_fold.hpp:91` | 1 | `/**` Obtém o expoente racional de um nó Pow. |
| `symmath::calc_detail::render_like_group` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:208` | 5 | `/**` Renderiza um grupo canônico acumulado como expressão concreta. |
| `symmath::calc_detail::route_fold_term` (void · 3 param) | `src/algebra/arith_fold.cpp:189` | 12 | `/**` Roteia um termo dobrado para grupo canônico ou caminho legado. |
| `symmath::calc_detail::scale_by` (Expression · 2 param) | `src/algebra/arith_fold.cpp:994` | 6 | `/**` Multiplica um corpo por um coeficiente exato dobrando números em um único nó Mul. |
| `symmath::calc_detail::scale_by` (Expression · 2 param) | `src/algebra/arith_fold.hpp:126` | 1 | `/**` Multiplica um corpo por um multiplicador exato. |
| `symmath::calc_detail::subst_node` (Expression · 3 param) | `src/algebra/arith_fold.cpp:41` | 78 | `/**` Substitui recursivamente um símbolo por uma forma em toda a árvore. |
| `symmath::calc_detail::subst_var` (Expression · 3 param) | `src/algebra/arith_fold.cpp:750` | 3 | `/**` Substitui puramente estruturalmente um símbolo por uma forma em uma expressão. |
| `symmath::calc_detail::subst_var` (Expression · 3 param) | `src/algebra/arith_fold.hpp:41` | 1 | `/**` Substitui puramente estruturalmente um símbolo por uma forma. |
| `symmath::calc_detail::trig_pi_value` (std::optional<Expression> · 2 param) | `src/algebra/arith_fold.cpp:403` | 7 | `/**` Obtém o valor exato de uma função trigonométrica em um múltiplo de pi. |
| `symmath::cancel` (Expression · 1 param) | `src/algebra/rational.cpp:518` | 3 | `/**` Cancela fatores comuns entre numerador e denominador. |
| `symmath::cancel_report` (FrontierReport · 1 param) | `src/algebra/rational.cpp:612` | 3 | `/**` Relata o cancelamento com canal estruturado de recusa. |
| `symmath::cancel_tagged` (Tagged · 1 param) | `src/algebra/rational.cpp:461` | 9 | `/**` Cancela fatores comuns de uma expressão racional rotulando o motivo de ausência. |
| `symmath::cancel_with_domain` (GuardedExpression · 1 param) | `src/algebra/rational.cpp:527` | 12 | `/**` Cancela fatores comuns registrando Nonzero dos denominadores. |
| `symmath::candidate_forms` (std::vector<Expression> · 3 param) | `src/algebra/simplify.cpp:849` | 7 | `/**` Lista todas as formas candidatas geradas para uma expressão. |
| `symmath::canon_keys` (std::vector<AtomId> · 1 param) | `src/algebra/rational.cpp:116` | 9 | `/**` Lista os átomos distintos de um polinômio canônico em ordem léxica de chave. |
| `symmath::canonical_c` (Expression · 1 param) | `src/algebra/complex.cpp:161` | 6 | `/**` Renderiza um par literal em Q(i) na forma canônica de saída. |
| `symmath::canonicalize` (std::optional<PolyContext> · 1 param) | `src/algebra/polynomial.cpp:48` | 15 | `/**` Canonicaliza uma expressão em polinômio com o registro de átomos de origem. |
| `symmath::choose_best` (Expression · 3 param) | `src/algebra/simplify.cpp:772` | 6 | `/**` Escolhe a melhor candidata ordenada registrando a decisão de tracing. |
| `symmath::choose_searched` (Expression · 2 param) | `src/algebra/simplify.cpp:785` | 4 | `/**` Escolhe a melhor forma de uma busca de candidatas respeitando truncamento. |
| `symmath::coeff_add` (Coeff · 2 param) | `src/algebra/groebner.cpp:83` | 11 | `/**` Soma dois coeficientes no corpo vigente de cada um. |
| `symmath::coeff_div` (Coeff · 2 param) | `src/algebra/groebner.cpp:167` | 1 | `/**` Divide dois coeficientes multiplicando pelo inverso do divisor. |
| `symmath::coeff_equal` (bool · 2 param) | `src/algebra/groebner.cpp:174` | 3 | `/**` Testa se dois coeficientes são iguais no corpo vigente. |
| `symmath::coeff_from_rational` (std::optional<Coeff> · 2 param) | `src/algebra/groebner.cpp:493` | 11 | `/**` Converte um Rational em coeficiente do domínio do contexto. |
| `symmath::coeff_inv` (Coeff · 1 param) | `src/algebra/groebner.cpp:143` | 17 | `/**` Calcula o inverso de um coeficiente no corpo vigente. |
| `symmath::coeff_mul` (Coeff · 2 param) | `src/algebra/groebner.cpp:115` | 22 | `/**` Multiplica dois coeficientes no corpo vigente. |
| `symmath::coeff_neg` (Coeff · 1 param) | `src/algebra/groebner.cpp:100` | 8 | `/**` Nega um coeficiente no corpo vigente. |
| `symmath::coeff_to_expression` (Expression · 1 param) | `src/algebra/groebner.cpp:738` | 5 | `/**` Renderiza um coeficiente interno como expressão. |
| `symmath::coefficient` (std::optional<Expression> · 2 param) | `src/algebra/polynomial.cpp:628` | 3 | `/**` Obtém o coeficiente da ordem 1 em uma variável delegando à sobrecarga com ordem explícita. |
| `symmath::coefficient` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:639` | 9 | `/**` Obtém o coeficiente da ordem exata n em uma variável. |
| `symmath::coefficient_list` (std::vector<Expression> · 2 param) | `src/algebra/polynomial.cpp:655` | 19 | `/**` Lista os coeficientes de um polinômio univariado em ordem crescente de expoente. |
| `symmath::coefficient_rules` (std::vector<CoefficientRule> · 1 param) | `src/algebra/polynomial.cpp:680` | 14 | `/**` Lista as regras de expoentes e coeficientes de um polinômio. |
| `symmath::collapse_zero_im` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:243` | 7 | `/**` Colapsa um Complex com parte imaginária literal zero para sua parte real. |
| `symmath::collect` (Expression · 2 param) | `src/algebra/polynomial.cpp:473` | 3 | `/**` Coleta termos de uma expressão pela variável indicada. |
| `symmath::collect` (Expression · 2 param) | `src/algebra/polynomial.cpp:596` | 4 | `/**` Coleta termos de uma expressão pelas variáveis indicadas. |
| `symmath::collect_canonical_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:45` | 10 | `/**` Aplica a canonicalização polinomial como transformação de simplificação. |
| `symmath::collect_internal` (CollectResult · 2 param) | `src/algebra/polynomial.cpp:544` | 26 | `/**` Aplica a coleta sucessivamente pelas variáveis indicadas registrando o motivo de ausência. |
| `symmath::collect_powers` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:507` | 17 | `/**` Agrupa os termos de um polinômio por potência de uma variável. |
| `symmath::collect_product_factors` (void · 2 param) | `src/algebra/rational_reduce.cpp:33` | 100 | `/**` Percorre os fatores de um produto separando denominadores e fragmentos. |
| `symmath::collect_report` (FrontierReport · 2 param) | `src/algebra/polynomial.cpp:607` | 3 | `/**` Relata a coleta por uma variável com canal estruturado de recusa. |
| `symmath::collect_report` (FrontierReport · 2 param) | `src/algebra/polynomial.cpp:617` | 4 | `/**` Relata a coleta pelas variáveis indicadas com canal estruturado de recusa. |
| `symmath::collect_trig_factors` (void · 4 param) | `src/algebra/trigonometric.cpp:975` | 8 | `/**` Monta as peças fatoradas em ordem determinística. |
| `symmath::collected_term` (std::optional<Expression> · 5 param) | `src/algebra/polynomial.cpp:486` | 13 | `/**` Monta o termo de uma potência de variável com seu coeficiente K. |
| `symmath::combine_piecewise` (std::vector<PwCase> · 2 param) | `src/algebra/expand.cpp:952` | 16 | `/**` Combina dois Piecewise por produto cartesiano de casos. |
| `symmath::combine_powers` (Expression · 2 param) | `src/algebra/expand.cpp:392` | 154 | `/**` Funde potências da mesma base somando ou multiplicando expoentes gerais. |
| `symmath::complex_abs` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:537` | 18 | `/**` Calcula o módulo de um valor em Q(i) ou racional. |
| `symmath::complex_abs_report` (FrontierReport · 1 param) | `src/algebra/complex.cpp:561` | 7 | `/**` Relata o módulo com canal estruturado de recusa. |
| `symmath::complex_conjugate` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:492` | 26 | `/**` Conjuga um valor literal ou distribuível em Q(i). |
| `symmath::complex_conjugate_report` (FrontierReport · 1 param) | `src/algebra/complex.cpp:524` | 7 | `/**` Relata o conjugado com canal estruturado de recusa. |
| `symmath::complex_expand` (Expression · 1 param) | `src/algebra/complex.cpp:469` | 5 | `/**` Expande uma expressão tratando os componentes como complexos exatos em Q(i). |
| `symmath::complex_expand` (Expression · 2 param) | `src/algebra/complex.cpp:481` | 5 | `/**` Expande uma expressão como complexo exato em Q(i) sob hipóteses. |
| `symmath::compute_basis` (BasisOutcome · 2 param) | `src/algebra/groebner.cpp:813` | 130 | `/**` Computa a base de Groebner reduzida mônica dos polinômios internos dados pelo algoritmo de Buchberger. |
| `symmath::condition_collapsed` (bool · 1 param) | `src/algebra/structural.cpp:308` | 7 | `/**` Testa se uma condição Nonzero colapsa a zero sob canonicalização. |
| `symmath::contains_imaginary` (bool · 1 param) | `src/algebra/trigonometric.cpp:680` | 5 | `/**` Testa se um expoente contém o token imaginário i. |
| `symmath::contains_undetermined_zero_power` (bool · 2 param) | `src/algebra/simplify.cpp:97` | 17 | `/**` Detecta potência zero indeterminada com símbolo livre na base. |
| `symmath::content_expression` (Expression · 1 param) | `src/algebra/factor.cpp:36` | 3 | `/**` Constrói a expressão racional de um conteúdo de Gauss. |
| `symmath::cost_sortable` (bool · 2 param) | `src/algebra/simplify.cpp:579` | 3 | `/**` Testa se o custo de uma forma é válido para ordenação. |
| `symmath::cover_result_denominators` (Assumptions · 2 param) | `src/algebra/structural.cpp:342` | 9 | `/**` Registra Nonzero dos denominadores novos introduzidos pela substituição. |
| `symmath::cover_up_residue` (std::optional<Rational> · 5 param) | `src/algebra/rational.cpp:285` | 14 | `/**` Calcula o resíduo de um polo por cobertura. |
| `symmath::decompose_fraction` (std::optional<std::pair<Expression, Expression>> · 1 param) | `src/algebra/parity.cpp:27` | 40 | `/**` Decompõe uma forma já normalizada em numerador e denominador. |
| `symmath::default_rewrite_functors` (std::vector<RewriteFunctor> · 1 param) | `src/algebra/simplify.cpp:810` | 3 | `/**` Lista as transformações predefinidas por escopo na representação leve. |
| `symmath::default_rewrite_functors_cached` (const std::vector<RewriteFunctor>& · 1 param) | `src/algebra/simplify.cpp:608` | 16 | `/**` Obtém o preset de transformações por escopo em cache estático. |
| `symmath::default_transformations` (std::vector<ExprFunction> · 1 param) | `src/algebra/simplify.cpp:830` | 11 | `/**` Lista as transformações predefinidas por escopo na representação legada. |
| `symmath::degree` (DegreeResult · 2 param) | `src/algebra/polynomial.cpp:743` | 13 | `/**` Obtém o grau de uma expressão em uma variável como resultado triestado. |
| `symmath::denest_cbrt_node` (std::optional<Expression> · 2 param) | `src/algebra/trigonometric.cpp:1455` | 76 | ⚠️ **sem doc** |
| `symmath::denest_radical` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1634` | 3 | `/**` Desaninha `√(a ± b√d)` e `∛(a ± b√d)` só com prova exata de |
| `symmath::denest_radical_tree` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1532` | 49 | ⚠️ **sem doc** |
| `symmath::denest_sqrt_node` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:1407` | 27 | ⚠️ **sem doc** |
| `symmath::denominator` (Expression · 1 param) | `src/algebra/structural.cpp:412` | 4 | `/**` Obtém o denominador da fração canônica de uma expressão. |
| `symmath::denominator_shape` (std::optional<DenominatorShape> · 4 param) | `src/algebra/rational.cpp:243` | 9 | `/**` Analisa a forma de denominador preferindo a forma estrutural e tentando fatoração sobre Q. |
| `symmath::distribute_add` (Expression · 2 param) | `src/algebra/expand.cpp:924` | 7 | `/**` Distribui uma soma sobre os casos de um Piecewise. |
| `symmath::distribute_conjugate` (std::optional<Expression> · 2 param) | `src/algebra/complex.cpp:451` | 10 | `/**` Distribui o conjugado sobre um contêiner n-ário exigindo todos os operandos redutíveis. |
| `symmath::distribute_mul` (Expression · 2 param) | `src/algebra/expand.cpp:938` | 7 | `/**` Distribui um produto sobre os casos de um Piecewise. |
| `symmath::distribute_sums` (std::vector<Expression> · 2 param) | `src/algebra/rational_reduce.cpp:140` | 103 | `/**` Distribui produtos sobre somas até folhas puras de produto. |
| `symmath::divide_full` (std::pair<std::optional<Expression>, std::optional<Expression>> · 3 param) | `src/algebra/polynomial.cpp:442` | 22 | `/**` Executa a divisão euclidiana completa de dois polinômios na variável indicada. |
| `symmath::domain_restrictions` (std::vector<DomainRestriction> · 1 param) | `src/algebra/rational.cpp:545` | 13 | `/**` Lista as restrições de domínio explícitas de uma expressão. |
| `symmath::ef::DivisorCursor::next` (std::optional<long long> · 0 param) | `src/algebra/expand_factor_detail.cpp:305` | 18 | `/**` Emite o próximo divisor gerado pelo fluxo de divisores. |
| `symmath::ef::DivisorCursor::rewind` (void · 0 param) | `src/algebra/expand_factor_detail.cpp:299` | 1 | `/**` Rebobina o fluxo de divisores ao prefixo já gerado sem regenerar. |
| `symmath::ef::DivisorCursor::start` (void · 1 param) | `src/algebra/expand_factor_detail.cpp:286` | 8 | `/**` Reinicia o fluxo preguiçoso de divisores para um novo valor. |
| `symmath::ef::candidate_cap_crossed` (bool · 2 param) | `src/algebra/expand_factor_detail.cpp:343` | 4 | `/**` Testa se o produto dos prefixos de divisores cruza o teto de candidatos. |
| `symmath::ef::canon_from_dense` (CanonPoly · 2 param) | `src/algebra/expand_factor_detail.cpp:245` | 9 | `/**` Converte um vetor denso de coeficientes em polinômio canônico univariado. |
| `symmath::ef::content_of` (Rational · 1 param) | `src/algebra/expand_factor_detail.cpp:677` | 11 | `/**` Calcula o conteúdo de Gauss de um polinômio canônico. |
| `symmath::ef::content_of` (Rational · 1 param) | `src/algebra/expand_factor_detail.hpp:56` | 1 | `/**` Calcula o conteúdo de Gauss de um polinômio canônico. |
| `symmath::ef::diff_minus` (CanonPoly · 1 param) | `src/algebra/expand_factor_detail.cpp:550` | 6 | `/**` Monta a diferença dos quadrados correspondentes a um par de diferença de quadrados. |
| `symmath::ef::diff_plus` (CanonPoly · 1 param) | `src/algebra/expand_factor_detail.cpp:538` | 6 | `/**` Monta a soma dos quadrados correspondentes a um par de diferença de quadrados. |
| `symmath::ef::distinct_atoms` (std::vector<std::pair<AtomId, long long>> · 1 param) | `src/algebra/expand_factor_detail.cpp:197` | 12 | `/**` Lista os átomos distintos de um polinômio canônico com seus graus. |
| `symmath::ef::divide_linear` (bool · 4 param) | `src/algebra/expand_factor_detail.cpp:458` | 20 | `/**` Divide sinteticamente um polinômio pelo fator linear q*x - p. |
| `symmath::ef::factorize` (std::optional<FactorResult> · 3 param) | `src/algebra/expand_factor_detail.cpp:755` | 25 | `/**` Fatora um polinômio canônico sobre Q por conteúdo, raízes racionais e diferença de quadrados. |
| `symmath::ef::factorize` (std::optional<FactorResult> · 3 param) | `src/algebra/expand_factor_detail.hpp:99` | 2 | `/**` Fatora um polinômio canônico sobre Q. |
| `symmath::ef::fail_scan` (void · 3 param) | `src/algebra/expand_factor_detail.cpp:332` | 4 | `/**` Finaliza uma interrupção de varredura pelos canais de truncamento e motivo nomeado. |
| `symmath::ef::find_rational_root` (bool · 6 param) | `src/algebra/expand_factor_detail.cpp:420` | 29 | `/**` Procura uma raiz racional de um polinômio univariado pelo teorema da raiz racional. |
| `symmath::ef::leader_is_replaced_by` (bool · 2 param) | `src/algebra/expand_factor_detail.cpp:145` | 10 | `/**` Testa se um termo candidato substitui o líder atual na ordem local. |
| `symmath::ef::linear_piece` (CanonPoly · 3 param) | `src/algebra/expand_factor_detail.cpp:566` | 6 | `/**` Constrói a peça linear inteira primitiva q·x − p. |
| `symmath::ef::mark_abort` (void · 2 param) | `src/algebra/expand_factor_detail.cpp:100` | 3 | `/**` Registra o primeiro motivo nomeado de interrupção de varredura. |
| `symmath::ef::merge_multiplicities` (std::vector<FactorPiece> · 1 param) | `src/algebra/expand_factor_detail.cpp:659` | 10 | `/**` Mescla peças fatoradas idênticas somando suas multiplicidades. |
| `symmath::ef::mono_degree` (long long · 1 param) | `src/algebra/expand_factor_detail.cpp:133` | 5 | `/**` Calcula o grau total de um monômio somando seus expoentes. |
| `symmath::ef::negate_poly` (CanonPoly · 1 param) | `src/algebra/expand_factor_detail.cpp:122` | 5 | `/**` Nega todos os coeficientes de um polinômio canônico. |
| `symmath::ef::normalize` (std::optional<NormalizedPolynomial> · 2 param) | `src/algebra/expand_factor_detail.cpp:725` | 8 | `/**` Canonicaliza uma expressão em polinômio com registro de átomos. |
| `symmath::ef::normalize` (std::optional<NormalizedPolynomial> · 2 param) | `src/algebra/expand_factor_detail.hpp:41` | 1 | `/**` Canonicaliza uma expressão em polinômio canônico com registro de átomos. |
| `symmath::ef::rebuild` (Expression · 2 param) | `src/algebra/expand_factor_detail.cpp:740` | 6 | `/**` Reconstrói a expressão concreta de um polinômio canônico por grau decrescente. |
| `symmath::ef::rebuild` (Expression · 2 param) | `src/algebra/expand_factor_detail.hpp:49` | 1 | `/**` Reconstrói a expressão concreta de um polinômio canônico. |
| `symmath::ef::reciprocal` (Rational · 1 param) | `src/algebra/expand_factor_detail.cpp:707` | 1 | `/**` Calcula o inverso multiplicativo de um racional. |
| `symmath::ef::reciprocal` (Rational · 1 param) | `src/algebra/expand_factor_detail.hpp:70` | 1 | `/**` Calcula o inverso multiplicativo de um racional. |
| `symmath::ef::reciprocal_of` (Rational · 1 param) | `src/algebra/expand_factor_detail.cpp:110` | 1 | `/**` Calcula o inverso multiplicativo de um racional. |
| `symmath::ef::recurse_factor` (void · 7 param) | `src/algebra/expand_factor_detail.cpp:635` | 18 | `/**` Fatora recursivamente um polinômio por univariada ou diferença de quadrados. |
| `symmath::ef::rr` (Rational · 1 param) | `src/algebra/expand_factor_detail.cpp:92` | 1 | `/**` Constrói um Rational a partir de um inteiro. |
| `symmath::ef::run_sign_pass` (RootScanVerdict · 9 param) | `src/algebra/expand_factor_detail.cpp:363` | 45 | `//` Executa uma passada de sinal sobre os fluxos de divisores preservando a ordem legada. |
| `symmath::ef::scale_coefficient` (Rational · 2 param) | `src/algebra/expand_factor_detail.cpp:715` | 3 | `/**` Escala um coeficiente racional por um fator racional. |
| `symmath::ef::scale_coefficient` (Rational · 2 param) | `src/algebra/expand_factor_detail.hpp:77` | 1 | `/**` Escala um coeficiente racional por um fator racional. |
| `symmath::ef::scale_poly` (CanonPoly · 2 param) | `src/algebra/expand_factor_detail.cpp:695` | 5 | `/**` Escala todos os coeficientes de um polinômio canônico. |
| `symmath::ef::scale_poly` (CanonPoly · 2 param) | `src/algebra/expand_factor_detail.hpp:63` | 1 | `/**` Escala todos os coeficientes de um polinômio canônico por um fator racional. |
| `symmath::ef::scan_work_spend` (bool · 2 param) | `src/algebra/expand_factor_detail.cpp:79` | 5 | `/**` Desconta unidades de trabalho de uma varredura de fatoração respeitando o limite da conta. |
| `symmath::ef::select_leader` (std::optional<CanonPoly::value_type> · 1 param) | `src/algebra/expand_factor_detail.cpp:161` | 7 | `/**` Seleciona o monômio líder de um polinômio canônico pela ordem local de grau descendente. |
| `symmath::ef::split_content_and_primitive` (std::pair<Rational, CanonPoly> · 1 param) | `src/algebra/expand_factor_detail.cpp:174` | 11 | `/**` Separa um polinômio canônico em conteúdo de Gauss e parte primitiva com líder positivo. |
| `symmath::ef::square_monomial` (std::optional<std::pair<MonoKey, Rational>> · 2 param) | `src/algebra/expand_factor_detail.cpp:494` | 11 | `/**` Extrai a raiz quadrada exata de um monômio quando expoentes e coeficiente são quadrados perfeitos. |
| `symmath::ef::strip_trailing_zeros` (void · 1 param) | `src/algebra/expand_factor_detail.cpp:260` | 3 | `/**` Remove coeficientes nulos do fim de um vetor denso de coeficientes. |
| `symmath::ef::to_dense` (std::optional<std::vector<Rational>> · 2 param) | `src/algebra/expand_factor_detail.cpp:217` | 21 | `/**` Projeta um polinômio canônico univariado em vetor denso de coeficientes. |
| `symmath::ef::try_diff_squares` (std::optional<SquarePair> · 1 param) | `src/algebra/expand_factor_detail.cpp:511` | 21 | `/**` Reconhece um polinômio de dois termos como diferença de quadrados perfeitos. |
| `symmath::ef::univariate_factor` (void · 7 param) | `src/algebra/expand_factor_detail.cpp:584` | 39 | `/**` Fatora um polinômio univariado por raízes racionais acumulando as peças encontradas. |
| `symmath::eliminate` (GroebnerResult · 5 param) | `src/algebra/groebner.cpp:1232` | 83 | `/**` Elimina variáveis calculando a base LEX sem as variáveis eliminadas. |
| `symmath::euclidean_residue` (Integer · 2 param) | `src/algebra/expand.cpp:686` | 5 | `/**` Residuo euclidiano de um Integer em [0, p) (p > 0). |
| `symmath::euler_form` (std::optional<Expression> · 2 param) | `src/algebra/trigonometric.cpp:478` | 6 | `/**` Escreve seno ou cosseno por meio de exponenciais complexas de Euler. |
| `symmath::evaluate_at_replacements` (std::vector<Expression> · 3 param) | `src/algebra/structural.cpp:537` | 20 | `/**` Avalia um alvo aplicando uma substituição por vez preservando posições. |
| `symmath::even_exponent_at_least_pow_two` (std::optional<long long> · 1 param) | `src/algebra/trigonometric.cpp:264` | 9 | `/**` Obtém um expoente inteiro par maior ou igual a dois de um nó Pow. |
| `symmath::exact_nth_root_rational` (std::optional<Rational> · 2 param) | `src/algebra/trigonometric.cpp:1327` | 8 | ⚠️ **sem doc** |
| `symmath::exp_add_checked` (bool · 3 param) | `src/algebra/groebner.cpp:255` | 8 | `/**` Soma dois vetores de expoentes verificando overflow. |
| `symmath::exp_divides` (bool · 2 param) | `src/algebra/groebner.cpp:270` | 5 | `/**` Testa se um vetor de expoentes divide outro componente a componente. |
| `symmath::exp_equal` (bool · 2 param) | `src/algebra/groebner.cpp:304` | 1 | `/**` Testa se dois vetores de expoentes são iguais. |
| `symmath::exp_lcm` (ExpVec · 2 param) | `src/algebra/groebner.cpp:294` | 5 | `/**` Calcula o mínimo múltiplo comum componente a componente de dois vetores de expoentes. |
| `symmath::exp_pair` (Expression · 2 param) | `src/algebra/trigonometric.cpp:459` | 6 | `/**` Monta o par de exponenciais de um ângulo com soma ou diferença conforme o sinal alternante. |
| `symmath::exp_quotient` (ExpVec · 2 param) | `src/algebra/groebner.cpp:282` | 5 | `/**` Calcula o quociente componente a componente de dois vetores de expoentes. |
| `symmath::exp_to_trig` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1076` | 1 | `/**` Converte exponenciais em funções trigonométricas. |
| `symmath::expand` (Expression · 2 param) | `src/algebra/expand.cpp:558` | 24 | ↪ doc na declaração (header) |
| `symmath::expand` (Expression · 1 param) | `src/algebra/expand.cpp:588` | 1 | `/**` Expande o nível superior de uma expressão com hipóteses vazias. |
| `symmath::expand` (Expression · 2 param) | `src/algebra/expand.cpp:808` | 3 | `/**` Expande sobre Q e reduz os coeficientes modulo o primo `p`. |
| `symmath::expand_all` (Expression · 2 param) | `src/algebra/expand.cpp:596` | 3 | `/**` Expande recursivamente todas as subestruturas sob hipóteses. |
| `symmath::expand_all` (Expression · 1 param) | `src/algebra/expand.cpp:605` | 3 | `/**` Expande recursivamente todas as subestruturas com hipóteses vazias. |
| `symmath::expand_all_report` (FrontierReport · 2 param) | `src/algebra/expand.cpp:636` | 5 | `/**` Relata a expansão recursiva sob hipóteses com canal estruturado de recusa. |
| `symmath::expand_all_report` (FrontierReport · 1 param) | `src/algebra/expand.cpp:647` | 3 | `/**` Relata a expansão recursiva com canal estruturado de recusa. |
| `symmath::expand_binomial_add_pow` (std::optional<Expression> · 3 param) | `src/algebra/expand.cpp:32` | 25 | `/**` Expande (a + resto)^n por binômio de Newton quando o canon recusa a base. |
| `symmath::expand_children` (Expression · 2 param) | `src/algebra/expand.cpp:131` | 129 | `/**` Expande os filhos de um nó preservando apenas cabeças Add, Mul e Pow. |
| `symmath::expand_half_integer_add_power` (std::optional<Expression> · 3 param) | `src/algebra/expand.cpp:83` | 13 | `//` [C-F08] Potência de meia-inteiro sobre Add: (u)^(n+1/2) = (u)^n · (u)^(1/2) |
| `symmath::expand_log` (Expression · 2 param) | `src/algebra/expand.cpp:1168` | 20 | `//` [C-F09] expand_log: percorre a árvore decompondo Log sob hipóteses de |
| `symmath::expand_node` (Expression · 2 param) | `src/algebra/expand.cpp:267` | 116 | `/**` Expande uma expressão bottom-up aplicando a expansão canônica no nó remontado. |
| `symmath::expand_power_base` (std::optional<Expression> · 3 param) | `src/algebra/expand.cpp:97` | 27 | ⚠️ **sem doc** |
| `symmath::expand_power_base_add_reciprocal` (std::optional<Expression> · 3 param) | `src/algebra/expand.cpp:69` | 10 | `/**` [C-F07] `expand_power_base`: distribui potência sobre a BASE. |
| `symmath::expand_report` (FrontierReport · 2 param) | `src/algebra/expand.cpp:615` | 5 | `/**` Relata a expansão de nível superior sob hipóteses com canal estruturado de recusa. |
| `symmath::expand_report` (FrontierReport · 1 param) | `src/algebra/expand.cpp:626` | 3 | `/**` Relata a expansão de nível superior com canal estruturado de recusa. |
| `symmath::expand_report` (FrontierReport · 2 param) | `src/algebra/expand.cpp:781` | 20 | `/**` Relata a expansão módulo primo com canal estruturado de recusa. |
| `symmath::expand_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:69` | 3 | `/**` Aplica a expansão como transformação de simplificação. |
| `symmath::expand_tree` (Expression · 1 param) | `src/algebra/trigonometric.cpp:191` | 65 | `/**` Expande recursivamente uma árvore aplicando a regra de adição aos nós reconstruídos. |
| `symmath::exponent` (std::optional<Expression> · 2 param) | `src/algebra/polynomial.cpp:729` | 7 | `/**` Obtém o expoente máximo de uma variável na expressão. |
| `symmath::exponent_of_variable` (long long · 2 param) | `src/algebra/polynomial.cpp:157` | 5 | `/**` Obtém o expoente de uma variável em um monômio. |
| `symmath::exponential_fn_conversion` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:502` | 71 | `/**` Converte um nó de função trigonométrica ou hiperbólica em sua forma exponencial. |
| `symmath::extract_level` (bool · 6 param) | `src/algebra/groebner.cpp:1694` | 68 | `/**` Extrai soluções descendo de idx = n-1 para 0 por gcd univariado. |
| `symmath::factor` (Expression · 2 param) | `src/algebra/factor.cpp:217` | 4 | `/**` Fatora um polinômio sobre Q sob hipóteses. |
| `symmath::factor` (Expression · 1 param) | `src/algebra/factor.cpp:227` | 1 | `/**` Fatora um polinômio sobre Q com hipóteses vazias. |
| `symmath::factor_complete` (Expression · 2 param) | `src/algebra/factor.cpp:254` | 6 | `/**` Fatora completamente um polinômio sobre Q sob hipóteses. |
| `symmath::factor_complete` (Expression · 1 param) | `src/algebra/factor.cpp:266` | 3 | `/**` Fatora completamente um polinômio sobre Q com hipóteses vazias. |
| `symmath::factor_content_and_primitive` (FactorTermsResult · 1 param) | `src/algebra/factor.cpp:341` | 12 | `/**` Separa o conteúdo de Gauss de um polinômio e sua parte primitiva. |
| `symmath::factor_list` (std::vector<FactorEntry> · 1 param) | `src/algebra/factor.cpp:332` | 3 | `/**` Lista os fatores de um polinômio sobre Q com multiplicidade. |
| `symmath::factor_list_report` (FactorListReport · 1 param) | `src/algebra/factor.cpp:287` | 38 | `/**` Lista os fatores de um polinômio sobre Q com multiplicidade, nomeando a recusa. |
| `symmath::factor_polynomial` (std::optional<Expression> · 4 param) | `src/algebra/factor.cpp:70` | 18 | `/**` Fatora um polinômio sobre Q nomeando ausência por domínio ou por interrupção. |
| `symmath::factor_report` (FrontierReport · 2 param) | `src/algebra/factor.cpp:235` | 3 | `/**` Relata a fatoração sobre Q sob hipóteses. |
| `symmath::factor_report` (FrontierReport · 1 param) | `src/algebra/factor.cpp:244` | 3 | `/**` Relata a fatoração sobre Q com hipóteses vazias. |
| `symmath::factor_report_impl` (FrontierReport · 2 param) | `src/algebra/factor.cpp:95` | 17 | `/**` Relata a fatoração delegando a factor_polynomial e traduzindo a ausência nomeada. |
| `symmath::factor_terms` (Expression · 2 param) | `src/algebra/factor.cpp:276` | 3 | `/**` Extrai os fatores que não dependem da variável indicada. |
| `symmath::factor_terms_impl` (Expression · 3 param) | `src/algebra/factor.cpp:184` | 24 | `/**` Extrai conteúdo e potência mínima de uma variável da forma fatorada de um polinômio. |
| `symmath::factor_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:77` | 3 | `/**` Aplica a fatoração sobre Q como transformação de simplificação. |
| `symmath::filter_binder` (std::vector<Replacement> · 2 param) | `src/algebra/structural.cpp:93` | 7 | `/**` Substituições cuja origem não é o ligante (ocorrências livres no corpo). |
| `symmath::first` (Result<Expression> · 1 param) | `src/algebra/structural.cpp:432` | 1 | `/**` Seleciona a primeira parte de uma expressão. |
| `symmath::flat_real` (std::optional<Rational> · 1 param) | `src/algebra/complex.cpp:60` | 7 | `/**` Obtém a parte real achatada de um literal racional ou Complex com parte imaginária zero. |
| `symmath::flatten_mul_factors` (std::vector<Expression> · 1 param) | `src/algebra/trigonometric.cpp:673` | 1 | `/**` Declaração antecipada que achata um produto nos fatores diretos. |
| `symmath::flatten_mul_factors` (std::vector<Expression> · 1 param) | `src/algebra/trigonometric.cpp:712` | 5 | `/**` Achata um produto em sua lista de fatores. |
| `symmath::fold_add` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:187` | 11 | `/**` Fecha um nó Add cujos termos são todos literais em Q(i). |
| `symmath::fold_mul` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:204` | 11 | `/**` Fecha um nó Mul cujos fatores são todos literais em Q(i). |
| `symmath::fold_pow` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:221` | 16 | `/**` Fecha um nó Pow de base literal em Q(i) com expoente inteiro limitado. |
| `symmath::fold_rational_power_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:61` | 3 | `/**` Dobra potências de base e expoente racionais exatos como transformação. |
| `symmath::frontier_collect` (FrontierReport · 2 param) | `src/algebra/polynomial.cpp:577` | 10 | `/**` Converte o resultado interno de coleta em relatório estruturado de recusa. |
| `symmath::frontier_of` (FrontierReport · 1 param) | `src/algebra/rational.cpp:476` | 4 | `/**` Adapta um resultado rotulado ao canal público FrontierReport. |
| `symmath::full_simplify` (Expression · 3 param) | `src/algebra/simplify.cpp:1128` | 7 | `/**` Simplifica uma expressão em escopo estendido com opções explícitas. |
| `symmath::full_simplify` (Expression · 2 param) | `src/algebra/simplify.cpp:1142` | 3 | `/**` Simplifica uma expressão em escopo estendido sob hipóteses. |
| `symmath::full_simplify` (Expression · 1 param) | `src/algebra/simplify.cpp:1151` | 3 | `/**` Simplifica uma expressão em escopo estendido com hipóteses e opções padrão. |
| `symmath::full_simplify_report` (FrontierReport · 2 param) | `src/algebra/simplify.cpp:1241` | 7 | `/**` Relata a simplificação em escopo estendido com canal estruturado de recusa. |
| `symmath::full_simplify_with_domain` (GuardedExpression · 3 param) | `src/algebra/simplify.cpp:1102` | 7 | `/**` Simplifica em escopo estendido com condições de domínio geradas e opções explícitas. |
| `symmath::full_simplify_with_domain` (GuardedExpression · 2 param) | `src/algebra/simplify.cpp:1116` | 4 | `/**` Simplifica em escopo estendido com condições de domínio geradas e opções padrão. |
| `symmath::function_expand` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1589` | 5 | `/**` Expande fórmulas de adição trigonométricas e distribui sobre a forma nova. |
| `symmath::fuse_root_mul_factors` (std::optional<Expression> · 2 param) | `src/algebra/trigonometric.cpp:1218` | 43 | `/**` Funde raízes quadradas positivas de um Mul em uma raiz do produto. |
| `symmath::gcd_internal` (GcdResult · 2 param) | `src/algebra/polynomial.cpp:917` | 17 | `/**` Calcula o MDC polinomial escolhendo o domínio paramétrico ou univariado conforme os operandos. |
| `symmath::generate_denominator_conditions` (Assumptions · 2 param) | `src/algebra/simplify.cpp:1025` | 10 | `//` [C-F02] Gera Nonzero(d) para cada denominador de `expression` ainda não coberto |
| `symmath::groebner` (GroebnerResult · 5 param) | `src/algebra/groebner.cpp:1089` | 30 | `/**` Computa a base reduzida de Groebner de um conjunto de geradores. |
| `symmath::groebner_compare_exponents` (int · 3 param) | `src/algebra/groebner.cpp:1324` | 18 | `/**` Compara dois vetores de expoentes segundo uma ordem monomial. |
| `symmath::groebner_gf` (GroebnerDomain · 1 param) | `src/algebra/groebner.cpp:1042` | 6 | `/**` Constrói o domínio de coeficientes sobre o corpo finito de característica indicada. |
| `symmath::groebner_is_prime` (bool · 1 param) | `src/algebra/groebner.cpp:1054` | 7 | `/**` Testa se um valor inteiro é primo. |
| `symmath::groebner_monic` (GroebnerExpressionResult · 3 param) | `src/algebra/groebner.cpp:1397` | 30 | `/**` Normaliza um polinômio dividindo pelo coeficiente líder. |
| `symmath::groebner_order_name` (const char* · 1 param) | `src/algebra/groebner.cpp:1021` | 8 | `/**` Devolve o nome estável da ordem monomial indicada. |
| `symmath::groebner_qq` (GroebnerDomain · 0 param) | `src/algebra/groebner.cpp:1034` | 1 | `/**` Constrói o domínio de coeficientes sobre os racionais. |
| `symmath::groebner_s_polynomial` (GroebnerExpressionResult · 5 param) | `src/algebra/groebner.cpp:1437` | 42 | `/**` Calcula o S-polinômio de dois polinômios. |
| `symmath::groebner_solve_system` (GroebnerSolveResult · 3 param) | `src/algebra/groebner.cpp:1772` | 90 | `/**` Resolve um sistema polinomial não-linear pela base LEX sobre QQ com substituição retroativa. |
| `symmath::groebner_status_name` (const char* · 1 param) | `src/algebra/groebner.cpp:1067` | 12 | `/**` Devolve o nome estável do status de um cálculo de Groebner. |
| `symmath::groebner_verification_name` (const char* · 1 param) | `src/algebra/groebner.cpp:1485` | 16 | `/**` Devolve o nome estável do veredito de verificação de base de Groebner. |
| `symmath::groebner_verify` (GroebnerVerificationResult · 6 param) | `src/algebra/groebner.cpp:1512` | 118 | `/**` Verifica independentemente se um candidato é a base reduzida de Groebner dos geradores. |
| `symmath::grow_children` (Expression · 2 param) | `src/algebra/complex.cpp:396` | 8 | `/**` Reconstrói um nó após expandir recursivamente todos os seus filhos. |
| `symmath::guard_result` (GuardedExpression · 2 param) | `src/algebra/simplify.cpp:1045` | 9 | `//` [C-F02] Fecha a guarda sobre a forma produzida: denominadores remanescentes |
| `symmath::guards_covered` (bool · 2 param) | `src/algebra/simplify.cpp:209` | 8 | `/**` Testa se todos os denominadores estruturais estão cobertos por hipóteses de não nulo ou positividade. |
| `symmath::half_angle_fn_power` (std::optional<Expression> · 2 param) | `src/algebra/trigonometric.cpp:280` | 85 | `/**` Reescreve potências pares de Sin, Cos, Sinh ou Cosh pela forma de meia potência. |
| `symmath::has_elementary_fn` (bool · 1 param) | `src/algebra/polynomial.cpp:69` | 6 | `/**` Testa se uma árvore contém nó de função elementar. |
| `symmath::has_trig_fn_surface` (bool · 1 param) | `src/algebra/trigonometric.cpp:889` | 7 | `/**` Testa se uma árvore contém alguma função da família trigonométrica em qualquer profundidade. |
| `symmath::hypothesis_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:410` | 9 | `/**` Aplica as regras condicionais de radical, valor absoluto, paridade, periodicidade e identidades. |
| `symmath::ideal_contains` (bool · 6 param) | `src/algebra/groebner.cpp:1214` | 8 | `/**` Testa se um polinômio pertence ao ideal pelo resto normal pela base. |
| `symmath::identity_fn_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:189` | 11 | `/**` Aplica identidades transcendentais e de Lambert como transformação. |
| `symmath::imaginary_inverse` (Expression · 0 param) | `src/algebra/trigonometric.cpp:470` | 1 | `/**` Constrói o inverso simbólico da unidade imaginária. |
| `symmath::integer_exponent` (bool · 1 param) | `src/algebra/complex.cpp:440` | 4 | `/**` Testa se um expoente é um número inteiro racional. |
| `symmath::integer_proof` (bool · 2 param) | `src/algebra/trigonometric.cpp:1089` | 5 | `/**` Testa se um expoente é demonstravelmente inteiro por hipótese ou literal. |
| `symmath::inv_c` (std::optional<LitC> · 1 param) | `src/algebra/complex.cpp:154` | 1 | `/**` Calcula o inverso exato de um par literal em Q(i). |
| `symmath::is_add_two_term_sum` (bool · 3 param) | `src/algebra/trigonometric.cpp:56` | 6 | `/**` Testa se um argumento é uma soma de exatamente dois termos extraindo seus operandos. |
| `symmath::is_closed_constant` (bool · 1 param) | `src/algebra/simplify.cpp:733` | 7 | `/**` Testa se uma árvore é fechada em constantes sem Symbol ou Fn. |
| `symmath::is_groebner` (bool · 5 param) | `src/algebra/groebner.cpp:1183` | 20 | `/**` Testa se um conjunto é base de Groebner pelo critério de Buchberger. |
| `symmath::is_nonzero_constant` (bool · 1 param) | `src/algebra/groebner.cpp:480` | 6 | `/**` Testa se um polinômio interno é uma constante não nula. |
| `symmath::kf_add` (std::optional<KFrac> · 3 param) | `src/algebra/polynomial.cpp:236` | 7 | `/**` Soma duas frações de coeficiente K dentro do orçamento. |
| `symmath::kf_den_is_one` (bool · 1 param) | `src/algebra/polynomial.cpp:214` | 3 | `/**` Testa se o denominador de uma fração de coeficiente K é o polinômio unitário. |
| `symmath::kf_div` (std::optional<KFrac> · 3 param) | `src/algebra/polynomial.cpp:276` | 4 | `/**` Divide duas frações de coeficiente K dentro do orçamento. |
| `symmath::kf_is_zero` (bool · 1 param) | `src/algebra/polynomial.cpp:205` | 3 | `/**` Testa se uma fração de coeficiente K é nula. |
| `symmath::kf_mul` (std::optional<KFrac> · 3 param) | `src/algebra/polynomial.cpp:262` | 6 | `/**` Multiplica duas frações de coeficiente K dentro do orçamento. |
| `symmath::kf_negated` (KFrac · 1 param) | `src/algebra/polynomial.cpp:223` | 5 | `/**` Nega o numerador de uma fração de coeficiente K. |
| `symmath::kf_sub` (std::optional<KFrac> · 3 param) | `src/algebra/polynomial.cpp:251` | 3 | `/**` Subtrai duas frações de coeficiente K dentro do orçamento. |
| `symmath::kf_zero` (KFrac · 0 param) | `src/algebra/polynomial.cpp:196` | 3 | `/**` Constrói a fração de coeficiente K nula. |
| `symmath::kfrac_render` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:383` | 13 | `/**` Renderiza uma fração de coeficiente K como expressão. |
| `symmath::last` (Result<Expression> · 1 param) | `src/algebra/structural.cpp:439` | 3 | `/**` Seleciona a última parte de uma expressão. |
| `symmath::length` (long long · 1 param) | `src/algebra/structural.cpp:464` | 1 | `/**` Conta os argumentos diretos de uma expressão. |
| `symmath::linear_mul_shape` (std::optional<DenominatorShape> · 3 param) | `src/algebra/rational.cpp:180` | 20 | `/**` Analisa a forma de denominador como produto de fatores lineares na variável. |
| `symmath::linear_value` (Rational · 2 param) | `src/algebra/rational.cpp:272` | 3 | `/**` Avalia uma forma linear em um ponto racional. |
| `symmath::lit_of` (std::optional<LitC> · 1 param) | `src/algebra/complex.cpp:147` | 1 | `/**` Reconhece uma expressão como par literal em Q(i) a partir da profundidade inicial. |
| `symmath::lit_of_depth` (std::optional<LitC> · 2 param) | `src/algebra/complex.cpp:87` | 1 | `/**` Declara o reconhecimento de pares literais em Q(i) com limite de profundidade. |
| `symmath::lit_of_depth` (std::optional<LitC> · 2 param) | `src/algebra/complex.cpp:129` | 12 | `/**` Reconhece uma expressão como par literal em Q(i) dentro do limite de profundidade. |
| `symmath::literal_rational` (std::optional<Rational> · 1 param) | `src/algebra/simplify.cpp:235` | 29 | `/**` Obtém o valor racional de um literal, potência inteira ou produto de literais. |
| `symmath::make_ctx` (Ctx · 4 param) | `src/algebra/groebner.cpp:984` | 8 | `/**` Constrói o contexto interno de um cálculo de Groebner a partir de ordem, domínio e limites. |
| `symmath::matching_base` (std::optional<Expression> · 2 param) | `src/algebra/rational.cpp:342` | 10 | `/**` Encontra a base estrutural cujo canon casa com o denominador da razão. |
| `symmath::max_symbol_position` (int · 2 param) | `src/algebra/groebner.cpp:1660` | 8 | `/**` Obtém a maior posição de variável declarada em qualquer folha de uma expressão. |
| `symmath::min_exponent_of` (long long · 2 param) | `src/algebra/factor.cpp:139` | 11 | `/**` Obtém o menor expoente de um átomo nos monômios de um polinômio canônico. |
| `symmath::min_symbol_position` (int · 2 param) | `src/algebra/groebner.cpp:1674` | 9 | `/**` Obtém a menor posição de variável declarada em qualquer folha de uma expressão. |
| `symmath::mod_pow_integer` (Integer · 3 param) | `src/algebra/expand.cpp:699` | 10 | `/**` Potencia modular exata por quadrados binarios (Integer, sem overflow). |
| `symmath::modulus_prime_verdict` (ModulusPrimeVerdict · 1 param) | `src/algebra/expand.cpp:668` | 11 | `/**` Primalidade por trial division impar, com orcamento nomeado. |
| `symmath::monic_normalize` (std::optional<std::vector<Rational>> · 1 param) | `src/algebra/polynomial.cpp:1107` | 10 | `/**` Normaliza um polinômio denso racional dividindo pelo coeficiente líder. |
| `symmath::monic_poly` (std::optional<Poly> · 2 param) | `src/algebra/groebner.cpp:397` | 8 | `/**` Normaliza um polinômio interno dividindo todos os coeficientes pelo líder. |
| `symmath::mono_rest_for` (std::optional<MonoKey> · 3 param) | `src/algebra/polynomial.cpp:96` | 18 | `/**` Extrai o resto de um monômio removendo a variável de expoente n. |
| `symmath::monomial_content` (MonoKey · 1 param) | `src/algebra/trigonometric.cpp:902` | 24 | `/**` Calcula o conteúdo monomial mínimo coordenada a coordenada de um polinômio. |
| `symmath::monomial_divides` (bool · 2 param) | `src/algebra/groebner.cpp:1349` | 4 | `/**` Testa se um monômio de expoentes divide outro. |
| `symmath::monomial_lcm` (std::vector<long long> · 2 param) | `src/algebra/groebner.cpp:1372` | 4 | `/**` Calcula o mínimo múltiplo comum de dois monômios por vetores de expoentes. |
| `symmath::monomial_list` (std::vector<Expression> · 1 param) | `src/algebra/polynomial.cpp:700` | 11 | `/**` Lista os monômios distintos de uma expressão. |
| `symmath::monomial_quotient` (std::optional<std::vector<long long>> · 2 param) | `src/algebra/groebner.cpp:1360` | 5 | `/**` Calcula o quociente de dois monômios dados por vetores de expoentes. |
| `symmath::monomials_coprime` (bool · 2 param) | `src/algebra/groebner.cpp:1383` | 6 | `/**` Testa se dois monômios por vetores de expoentes são coprimos. |
| `symmath::mul_c` (LitC · 2 param) | `src/algebra/complex.cpp:79` | 1 | `/**` Multiplica dois pares literais em Q(i) na representação compartilhada. |
| `symmath::mul_lit` (std::optional<LitC> · 2 param) | `src/algebra/complex.cpp:95` | 10 | `/**` Avalia um produto de fatores como par literal em Q(i) dentro do limite de profundidade. |
| `symmath::mul_pattern_replace` (std::optional<Expression> · 2 param) | `src/algebra/structural.cpp:215` | 48 | `/**` Reconstrói uma expressão substituindo profundamente seus filhos. |
| `symmath::mul_poly` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:378` | 12 | `/**` Multiplica dois polinômios internos termo a termo somando os produtos parciais. |
| `symmath::mul_term` (std::optional<Poly> · 4 param) | `src/algebra/groebner.cpp:357` | 13 | `/**` Multiplica um polinômio interno por um coeficiente e desloca todos os expoentes. |
| `symmath::n_evaluate` (Expression · 1 param) | `src/algebra/structural.cpp:1082` | 8 | `/**` Avalia numericamente uma árvore literal pura bottom-up. |
| `symmath::n_evaluate` (Expression · 2 param) | `src/algebra/structural.cpp:1097` | 3 | `/**` Avalia numericamente uma árvore literal pura ignorando hipóteses explicitamente. |
| `symmath::neg_sqrt_of_rational` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1341` | 4 | ⚠️ **sem doc** |
| `symmath::negated_argument` (Expression · 1 param) | `src/algebra/trigonometric.cpp:451` | 1 | `/**` Nega um ângulo multiplicando por −1. |
| `symmath::negated_core` (std::optional<Expression> · 1 param) | `src/algebra/simplify.cpp:334` | 9 | `/**` Extrai o núcleo de um produto mul(-1, v) como v. |
| `symmath::negated_part` (Expression · 1 param) | `src/algebra/complex.cpp:430` | 4 | `/**` Nega uma parte imaginária literal ou simbólica. |
| `symmath::nested_power_rule` (std::optional<Expression> · 2 param) | `src/algebra/trigonometric.cpp:1125` | 12 | `/**` Colapsa uma potência aninhada sob base positiva. |
| `symmath::nonzero_of` (Assumption · 1 param) | `src/algebra/rational.cpp:76` | 6 | `/**` Constrói a hipótese de não nulo para um sujeito. |
| `symmath::normal_form` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:426` | 32 | `/**` Reduz um polinômio interno pelos divisores pela ordem da lista até o resto normal. |
| `symmath::note_denominator_conditions` (void · 2 param) | `src/algebra/rational.cpp:101` | 7 | `/**` Registra as condições Nonzero dos denominadores de uma expressão em Assumptions. |
| `symmath::numerator` (Expression · 1 param) | `src/algebra/structural.cpp:402` | 4 | `/**` Obtém o numerador da fração canônica de uma expressão. |
| `symmath::ordered_candidates` (std::vector<Expression> · 2 param) | `src/algebra/simplify.cpp:589` | 13 | `/**` Ordena as formas candidatas por custo crescente com desempate estrutural. |
| `symmath::param_main_key` (std::optional<AtomId> · 2 param) | `src/algebra/polynomial.cpp:847` | 16 | `/**` Escolhe a variável principal determinística entre os átomos comuns. |
| `symmath::parametric_domain` (bool · 2 param) | `src/algebra/polynomial.cpp:831` | 9 | `/**` Testa se dois polinômios têm pelo menos dois átomos livres no universo. |
| `symmath::parametric_gcd` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:871` | 34 | `/**` Calcula o MDC sobre Q(átomos-livres)[v] por Euclides com coeficientes K. |
| `symmath::parity` (ParityReport · 2 param) | `src/algebra/parity.cpp:91` | 39 | `/**` Classifica a paridade de uma função em uma variável provando a identidade. |
| `symmath::parity_assumption` (std::optional<Assumption> · 2 param) | `src/algebra/parity.cpp:137` | 11 | `/**` Converte uma paridade provada em hipótese para um sujeito abstrato. |
| `symmath::parity_conflicted` (bool · 2 param) | `src/algebra/simplify.cpp:350` | 3 | `/**` Testa se uma função tem hipóteses even e odd declaradas ao mesmo tempo. |
| `symmath::parity_contradiction` (std::optional<const char*> · 1 param) | `src/algebra/simplify.cpp:1203` | 7 | `/**` Detecta contradição even e odd declaradas para o mesmo sujeito. |
| `symmath::parity_name` (const char* · 1 param) | `src/algebra/parity.cpp:75` | 9 | `/**` Devolve o nome estável de um tipo de paridade. |
| `symmath::parity_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:360` | 11 | `/**` Reescreve f(−v) a partir de uma hipótese declarada de paridade de função customizada. |
| `symmath::parse_euler` (std::optional<EulerShape> · 1 param) | `src/algebra/trigonometric.cpp:747` | 21 | `/**` Reconhece uma expressão como imagem da forma exponencial de Euler de uma função trigonométrica. |
| `symmath::parse_generator` (std::optional<Poly> · 2 param) | `src/algebra/groebner.cpp:720` | 12 | `/**` Converte um gerador em polinômio interno interpretando igualdade como diferença dos lados. |
| `symmath::parse_poly` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:512` | 1 | `/**` Declara a conversão de uma expressão em polinômio interno. |
| `symmath::parse_poly` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:574` | 139 | `/**` Converte uma expressão polinomial em polinômio interno nas variáveis do contexto. |
| `symmath::parse_pow` (std::optional<Poly> · 4 param) | `src/algebra/groebner.cpp:522` | 44 | `/**` Converte uma potência de expoente inteiro não negativo em polinômio interno por exponenciação binária. |
| `symmath::parse_radicand_add` (bool · 4 param) | `src/algebra/trigonometric.cpp:1382` | 24 | ⚠️ **sem doc** |
| `symmath::parse_sqrt_term` (bool · 3 param) | `src/algebra/trigonometric.cpp:1346` | 35 | ⚠️ **sem doc** |
| `symmath::part` (Result<Expression> · 2 param) | `src/algebra/structural.cpp:423` | 3 | `/**` Seleciona uma parte de uma expressão segundo posição, fim, todos ou intervalo. |
| `symmath::part_path` (Result<Expression> · 2 param) | `src/algebra/structural.cpp:449` | 9 | `/**` Aplica uma sequência de índices a uma expressão propagando erros. |
| `symmath::partial_fractions` (std::optional<Expression> · 3 param) | `src/algebra/rational.cpp:319` | 16 | `/**` Decompõe um numerador polinômio em frações parciais sobre a forma de denominador dada. |
| `symmath::peel_add_summand` (bool · 2 param) | `src/algebra/trigonometric.cpp:724` | 17 | `/**` Reconhece uma soma de dois expoentes com expoentes opostos para montar a forma de Euler. |
| `symmath::peel_exp_term` (bool · 3 param) | `src/algebra/trigonometric.cpp:648` | 19 | `/**` Extrai sinal e expoente de um termo exponencial simples. |
| `symmath::periodic_declared_for` (bool · 2 param) | `src/algebra/simplify.cpp:378` | 5 | `/**` Testa se uma hipótese declara periodicidade para a função dada. |
| `symmath::periodic_fold_add_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:390` | 13 | `/**` Reescreve f(x+T) como f(x) quando T é exatamente o período declarado. |
| `symmath::piecewise_expand` (Expression · 1 param) | `src/algebra/expand.cpp:1160` | 4 | `/**` Expande a aritmética sobre os casos de um Piecewise. |
| `symmath::piecewise_expand_node` (Expression · 1 param) | `src/algebra/expand.cpp:974` | 178 | `/**` Expande recursivamente um nó Piecewise distribuindo Add, Mul e potências inteiras não negativas sobre seus casos. |
| `symmath::poles_are_distinct` (bool · 1 param) | `src/algebra/rational.cpp:258` | 7 | `/**` Testa se todos os polos de uma forma de denominador têm raízes distintas. |
| `symmath::poly_equal` (bool · 2 param) | `src/algebra/groebner.cpp:412` | 6 | `/**` Testa se dois polinômios internos têm os mesmos termos e coeficientes na ordem dada. |
| `symmath::poly_is_unit` (bool · 1 param) | `src/algebra/rational_reduce.cpp:259` | 3 | `/**` Testa se um polinômio canônico é composto de um único monômio vazio. |
| `symmath::polynomial_discriminant` (std::optional<Expression> · 2 param) | `src/algebra/polynomial.cpp:1236` | 17 | `/**` Calcula o discriminante clássico de um polinômio sobre Q[v]. |
| `symmath::polynomial_discriminant_report` (FrontierReport · 2 param) | `src/algebra/polynomial.cpp:1260` | 7 | `/**` Relata o discriminante com canal estruturado de recusa. |
| `symmath::polynomial_gcd_report` (FrontierReport · 2 param) | `src/algebra/polynomial.cpp:945` | 10 | `/**` Relata o MDC polinomial com o mesmo corpo da face pura. |
| `symmath::polynomial_quotient` (Expression · 3 param) | `src/algebra/polynomial.cpp:764` | 4 | `/**` Calcula o quociente da divisão polinomial sobre Q[v]. |
| `symmath::polynomial_reduce` (GroebnerReductionResult · 6 param) | `src/algebra/groebner.cpp:1130` | 43 | `/**` Calcula o resto normal de um polinômio pela lista de divisores. |
| `symmath::polynomial_remainder` (Expression · 3 param) | `src/algebra/polynomial.cpp:776` | 4 | `/**` Calcula o resto da divisão polinomial sobre Q[v]. |
| `symmath::polynomial_resultant` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:1205` | 8 | `/**` Calcula a resultante de dois polinômios sobre Q[v]. |
| `symmath::polynomial_resultant_report` (FrontierReport · 3 param) | `src/algebra/polynomial.cpp:1221` | 8 | `/**` Relata a resultante com canal estruturado de recusa. |
| `symmath::positive_divisors` (std::vector<long long> · 1 param) | `src/algebra/trigonometric.cpp:1443` | 11 | ⚠️ **sem doc** |
| `symmath::pow_c_expression` (std::optional<Expression> · 2 param) | `src/algebra/complex.cpp:174` | 5 | `/**` Eleva um par literal em Q(i) a um expoente inteiro não negativo. |
| `symmath::powdenest` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1623` | 3 | `/**` Deninha potências sob hipóteses: distribuição de power_tree mais |
| `symmath::powdenest_tree` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1269` | 48 | `/**` Percorre a árvore deninhando potências e fundindo raízes positivas. |
| `symmath::power_expand` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1601` | 3 | `/**` Expande potências guardadas sob hipóteses demonstradas. |
| `symmath::power_expand` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1611` | 4 | `/**` Expande potências guardadas quando condicionais são permitidas. |
| `symmath::power_radical_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:271` | 13 | `/**` Reescreve sqrt(x²) como x sob positividade declarada. |
| `symmath::power_tree` (Expression · 2 param) | `src/algebra/trigonometric.cpp:1144` | 47 | `/**` Aplica as regras de potência guardadas recursivamente. |
| `symmath::product_power_mul_rule` (std::optional<Expression> · 3 param) | `src/algebra/trigonometric.cpp:1102` | 16 | `/**` Distribui uma potência sobre um produto sob fatores positivos ou expoente inteiro. |
| `symmath::product_square_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:291` | 13 | `/**` Reescreve sqrt(x·x) como x sob positividade declarada. |
| `symmath::proper_part` (std::optional<ProperPart> · 5 param) | `src/algebra/rational.cpp:369` | 15 | `/**` Separa a parte própria de uma fração polinômio pelo quociente e o resto da divisão. |
| `symmath::push_assumption` (Assumption · 2 param) | `src/algebra/structural.cpp:295` | 7 | `/**` Transporta uma hipótese pela mesma substituição aplicada à expressão guardada. |
| `symmath::push_factored_pieces` (void · 3 param) | `src/algebra/trigonometric.cpp:958` | 8 | `/**` Acrescenta as peças fatoradas reconstruídas como fatores do produto final. |
| `symmath::pushed_conditions` (std::optional<Assumptions> · 2 param) | `src/algebra/structural.cpp:322` | 11 | `/**` Transporta um conjunto de condições pela substituição rejeitando pontos vetados. |
| `symmath::pv_degree` (long long · 1 param) | `src/algebra/polynomial.cpp:288` | 5 | `/**` Obtém o grau de um polinômio sobre o corpo K pela maior posição não nula. |
| `symmath::pv_divrem` (std::optional<std::pair<PVoly, PVoly>> · 3 param) | `src/algebra/polynomial.cpp:326` | 9 | `/**` Executa a divisão euclidiana sobre o corpo K com coeficientes KFrac. |
| `symmath::pv_gcd` (std::optional<PVoly> · 3 param) | `src/algebra/polynomial.cpp:361` | 14 | `/**` Calcula o MDC mônico de dois polinômios sobre o corpo K pelo algoritmo de Euclides. |
| `symmath::pv_leading_is_rational` (bool · 1 param) | `src/algebra/polynomial.cpp:427` | 7 | `/**` Testa se o coeficiente líder de um polinômio sobre K é racional não nulo. |
| `symmath::pv_monic` (std::optional<PVoly> · 2 param) | `src/algebra/polynomial.cpp:342` | 11 | `/**` Normaliza um polinômio sobre o corpo K dividindo cada coeficiente pelo líder. |
| `symmath::pv_render` (std::optional<Expression> · 4 param) | `src/algebra/polynomial.cpp:405` | 15 | `/**` Renderiza um polinômio sobre o corpo K como fração única num/den. |
| `symmath::pv_split` (std::optional<PVoly> · 3 param) | `src/algebra/polynomial.cpp:301` | 17 | `/**` Converte um polinômio canônico em polinômio sobre o corpo K na variável principal. |
| `symmath::quotient_formula` (std::optional<Expression> · 3 param) | `src/algebra/trigonometric.cpp:70` | 8 | `/**` Aplica a fórmula de quociente de tan(a+b) ou tanh(a+b). |
| `symmath::radical_rule` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:311` | 4 | `/**` Aplica a regra de radical sob hipóteses, priorizando potência e quadrado de produto. |
| `symmath::radicand_of_pow_root` (bool · 3 param) | `src/algebra/trigonometric.cpp:1199` | 10 | `/**` Extrai o radicando de uma raiz quadrada provadamente positiva. |
| `symmath::radicand_positive_proof` (bool · 3 param) | `src/algebra/trigonometric.cpp:1435` | 7 | ⚠️ **sem doc** |
| `symmath::rat_deg` (long long · 1 param) | `src/algebra/polynomial.cpp:1001` | 5 | `/**` Obtém o grau de um polinômio denso racional pela maior posição não nula. |
| `symmath::rat_derivative` (std::vector<Rational> · 1 param) | `src/algebra/polynomial.cpp:1012` | 7 | `/**` Calcula a derivada formal de um polinômio denso racional. |
| `symmath::rat_divrem` (— · 2 param) | `src/algebra/polynomial.cpp:1027` | 22 | ⚠️ **sem doc** |
| `symmath::rat_exact_quotient` (std::optional<std::vector<Rational>> · 2 param) | `src/algebra/polynomial.cpp:1056` | 7 | `/**` Calcula o quociente exato de polinômios densos racionais. |
| `symmath::rat_gcd` (std::optional<std::vector<Rational>> · 2 param) | `src/algebra/polynomial.cpp:1126` | 15 | `/**` Calcula o MDC mônico de dois polinômios densos sobre os racionais. |
| `symmath::rat_rational_atom` (std::optional<Rational> · 1 param) | `src/algebra/complex.cpp:50` | 4 | `/**` Extrai o valor racional de uma expressão de nó racional. |
| `symmath::rat_vec_mul` (std::vector<Rational> · 2 param) | `src/algebra/polynomial.cpp:1312` | 10 | `/**` Multiplica dois polinômios densos racionais por convolução. |
| `symmath::rational_canonical_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:171` | 4 | `/**` Aplica a forma racional canônica como transformação de simplificação. |
| `symmath::rational_equivalent` (std::optional<GuardedExpression> · 3 param) | `src/algebra/rational.cpp:566` | 10 | `/**` Prova igualdade como função racional no domínio comum publicado. |
| `symmath::rational_form` (std::optional<RationalContext> · 1 param) | `src/algebra/rational.cpp:50` | 20 | `/**` Converte uma expressão em razão de polinômios canônicos com o registro de átomos. |
| `symmath::rational_form_candidate` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:121` | 45 | `/**` Gera uma candidata de forma racional canônica com cancelamento de fatores comuns. |
| `symmath::rational_linear_shape` (std::optional<DenominatorShape> · 4 param) | `src/algebra/rational.cpp:209` | 25 | `/**` Decompõe um denominador polinômio em polos simples lineares por fatoração sobre Q. |
| `symmath::rational_primitive_part` (std::optional<std::pair<Rational, std::vector<Rational>>> · 1 param) | `src/algebra/polynomial.cpp:1069` | 20 | `/**` Separa o conteúdo racional canônico e a parte primitiva de coeficientes racionais. |
| `symmath::rational_reduce` (Expression · 1 param) | `src/algebra/rational_reduce.cpp:426` | 4 | `/**` Reduz uma expressão à forma racional canônica num/den. |
| `symmath::rational_reduce_impl` (FrontierReport · 1 param) | `src/algebra/rational_reduce.cpp:268` | 150 | `/**` Reduz uma expressão à forma racional canônica com certificado de igualdade e motivos nomeados de recusa. |
| `symmath::rational_reduce_report` (FrontierReport · 1 param) | `src/algebra/rational_reduce.cpp:436` | 3 | `/**` Relata a redução racional canônica com canal estruturado de recusa. |
| `symmath::rational_resultant_value` (std::optional<Rational> · 2 param) | `src/algebra/polynomial.cpp:1190` | 5 | `/**` Calcula a resultante exata de dois polinômios densos racionais por Bareiss. |
| `symmath::rational_slice` (std::optional<RationalSlice> · 2 param) | `src/algebra/polynomial.cpp:972` | 23 | `/**` Projeta uma expressão em coeficientes ascendentes racionais de uma única variável. |
| `symmath::rebuild_piecewise` (Expression · 1 param) | `src/algebra/expand.cpp:852` | 13 | `/**` Reconstrói um Piecewise a partir de casos com e sem condição. |
| `symmath::rebuild_with` (Expression · 2 param) | `src/algebra/trigonometric.cpp:38` | 10 | `/**` Reconstrói um nó com novos filhos preservando o payload do nó. |
| `symmath::recombine_add_sums` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:431` | 11 | `/**` Recombina somas após redução de potências pares normalizando como polinômio sobre átomos transcendentes. |
| `symmath::reduce_expanded_mod_p` (Expression · 3 param) | `src/algebra/expand.cpp:739` | 33 | `/**` Reduz os coeficientes de uma forma JA expandida modulo p, sobre Add/Mul. |
| `symmath::reduce_node` (std::optional<Expression> · 1 param) | `src/algebra/complex.cpp:272` | 109 | `/**` Tenta fechar um nó Add, Mul, Pow ou Complex de operandos literais. |
| `symmath::reduce_one_poly` (CanonPoly · 0 param) | `src/algebra/rational_reduce.cpp:248` | 5 | `/**` Constrói o polinômio canônico constante 1. |
| `symmath::reduce_rational_mod_p` (Expression · 3 param) | `src/algebra/expand.cpp:717` | 14 | `/**` Reduz um coeficiente racional a/b modulo o primo p (residuo em [0, p)). |
| `symmath::reduce_tree` (Expression · 1 param) | `src/algebra/trigonometric.cpp:371` | 54 | `/**` Reduz recursivamente potências pares de funções trigonométricas ou hiperbólicas por ângulo duplo. |
| `symmath::refine` (Expression · 2 param) | `src/algebra/simplify.cpp:1162` | 23 | `/**` Aplica avaliação condicional sob hipóteses declaradas. |
| `symmath::refine_with_domain` (GuardedExpression · 2 param) | `src/algebra/simplify.cpp:1192` | 5 | `/**` Refina com condições de domínio geradas sob hipóteses declaradas. |
| `symmath::render_poly` (Expression · 2 param) | `src/algebra/groebner.cpp:773` | 7 | `/**` Renderiza um polinômio interno como soma de seus termos. |
| `symmath::render_rational_poly` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:1149` | 12 | `/**` Renderiza coeficientes ascendentes racionais como expressão polinomial. |
| `symmath::render_term` (Expression · 2 param) | `src/algebra/groebner.cpp:750` | 16 | `/**` Renderiza um termo interno como expressão usando as variáveis do contexto. |
| `symmath::replace_children` (Expression · 2 param) | `src/algebra/structural.cpp:82` | 2 | `/**` Substitui profundamente os filhos de uma expressão sem avaliação. |
| `symmath::replace_children` (Expression · 2 param) | `src/algebra/structural.cpp:264` | 18 | ↪ doc na declaração (header) |
| `symmath::replace_deep` (Expression · 2 param) | `src/algebra/structural.cpp:102` | 102 | ⚠️ **sem doc** |
| `symmath::restriction_for` (Expression · 1 param) | `src/algebra/rational.cpp:131` | 17 | `/**` Constrói a restrição de domínio de um denominador. |
| `symmath::rewrite_with_hypotheses` (Expression · 2 param) | `src/algebra/simplify.cpp:426` | 15 | `/**` Reescreve recursivamente uma expressão aplicando regras sob hipóteses até estabilizar. |
| `symmath::run_with_parsed` (GroebnerResult · 2 param) | `src/algebra/groebner.cpp:999` | 14 | `/**` Executa o cálculo de base sobre polinômios já convertidos e renderiza o resultado. |
| `symmath::s_polynomial` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:466` | 8 | `/**` Constrói o S-polinômio de dois polinômios internos pelo MMC dos monômios líderes. |
| `symmath::safe_cost` (long long · 2 param) | `src/algebra/simplify.cpp:450` | 4 | `/**` Avalia o custo de uma expressão normalizando valores negativos de custo. |
| `symmath::scaled_circular_angle` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:774` | 6 | `/**` Monta o ângulo escalado circular sin/cos(k*u) de uma forma de Euler. |
| `symmath::select_part` (Result<Expression> · 2 param) | `src/algebra/structural.cpp:54` | 21 | `/**` Seleciona uma parte de uma expressão segundo posição, fim, todos ou intervalo. |
| `symmath::shared_atom_gcd` (std::optional<Expression> · 3 param) | `src/algebra/polynomial.cpp:799` | 25 | `/**` Calcula o MDC pelo caminho histórico de um átomo compartilhado. |
| `symmath::shared_atom_key` (std::optional<AtomId> · 2 param) | `src/algebra/polynomial.cpp:169` | 11 | `/**` Obtém o único átomo compartilhado entre dois polinômios. |
| `symmath::sign_abs_reciprocal_candidate` (std::optional<Expression> · 2 param) | `src/algebra/simplify.cpp:635` | 36 | `/**` Dobra sign(u)·\|u\|^(-1) para u^(-1) num produto (identidade sign(u)/\|u\| = 1/u). |
| `symmath::simplified_or_original` (Assumptions · 1 param) | `src/algebra/simplify.cpp:1038` | 4 | `//` [PRED-SIMPL] Publicação simplificada das Conditions de um GuardedExpression |
| `symmath::simplify` (Expression · 3 param) | `src/algebra/simplify.cpp:967` | 4 | `/**` Simplifica uma expressão recursivamente com opções explícitas. |
| `symmath::simplify` (Expression · 2 param) | `src/algebra/simplify.cpp:978` | 3 | `/**` Simplifica uma expressão sob hipóteses com opções padrão. |
| `symmath::simplify` (Expression · 1 param) | `src/algebra/simplify.cpp:987` | 3 | `/**` Simplifica uma expressão com hipóteses e opções padrão. |
| `symmath::simplify` (GuardedExpression · 2 param) | `src/algebra/simplify.cpp:1003` | 16 | `/**` Simplifica uma expressão guardada consumindo suas condições como premissas. |
| `symmath::simplify_recursive` (Expression · 4 param) | `src/algebra/simplify.cpp:889` | 68 | `/**` Simplifica recursivamente uma expressão rebuscando candidatas enquanto o custo diminui. |
| `symmath::simplify_report` (FrontierReport · 3 param) | `src/algebra/simplify.cpp:1218` | 16 | `/**` Relata a simplificação com canal estruturado de recusa. |
| `symmath::simplify_with_domain` (GuardedExpression · 3 param) | `src/algebra/simplify.cpp:1064` | 20 | `/**` Simplifica com condições de domínio geradas sob opções explícitas. |
| `symmath::simplify_with_domain` (GuardedExpression · 2 param) | `src/algebra/simplify.cpp:1091` | 3 | `/**` Simplifica com condições de domínio geradas e opções padrão. |
| `symmath::sole_symbol_id` (std::optional<AtomId> · 1 param) | `src/algebra/rational.cpp:162` | 10 | `/**` Obtém o único símbolo de um registro de átomos. |
| `symmath::sorted_variables` (std::vector<AtomId> · 1 param) | `src/algebra/polynomial.cpp:141` | 9 | `/**` Lista os átomos distintos de um polinômio em ordem léxica de chave. |
| `symmath::span_part` (Result<Expression> · 2 param) | `src/algebra/structural.cpp:39` | 8 | `/**` Seleciona um intervalo inclusivo de partes. |
| `symmath::split_fraction` (std::optional<std::pair<Expression, Expression>> · 1 param) | `src/algebra/structural.cpp:378` | 16 | `/**` Separa uma expressão racional em numerador e denominador canônicos. |
| `symmath::split_piecewise` (std::optional<std::vector<PwCase>> · 1 param) | `src/algebra/expand.cpp:833` | 13 | `/**` Divide os argumentos de um Piecewise em pares condição/valor e caso padrão. |
| `symmath::sqrt_of_rational` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1336` | 4 | ⚠️ **sem doc** |
| `symmath::square_free_decomposition` (SquareFreeResult · 2 param) | `src/algebra/polynomial.cpp:1331` | 49 | `/**` Decompõe um polinômio em classes de multiplicidade sobre Q[v]. |
| `symmath::squarefree_classes` (— · 1 param) | `src/algebra/polynomial.cpp:1277` | 27 | ⚠️ **sem doc** |
| `symmath::strip_imaginary` (bool · 2 param) | `src/algebra/trigonometric.cpp:692` | 14 | `/**` Remove o token i de um expoente reportando o escalar raspado separadamente. |
| `symmath::strip_monomial` (CanonPoly · 2 param) | `src/algebra/trigonometric.cpp:933` | 17 | `/**` Divide cada monômio pelo conteúdo monomial comum. |
| `symmath::strip_var_power` (CanonPoly · 4 param) | `src/algebra/factor.cpp:159` | 17 | `/**` Remove conteúdo e potência mínima de uma variável de um polinômio canônico. |
| `symmath::sub_poly` (std::optional<Poly> · 3 param) | `src/algebra/groebner.cpp:343` | 5 | `/**` Subtrai dois polinômios internos negando os coeficientes do segundo. |
| `symmath::substitute` (Expression · 2 param) | `src/algebra/structural.cpp:472` | 4 | `/**` Substitui profundamente pares origem e substituto em uma expressão. |
| `symmath::substitute` (Expression · 2 param) | `src/algebra/structural.cpp:483` | 3 | `/**` Substitui profundamente pares origem e substituto em uma expressão. |
| `symmath::substitute` (Expression · 3 param) | `src/algebra/structural.cpp:494` | 4 | `/**` Substitui uma origem por um substituto em uma expressão. |
| `symmath::substitute` (Expression · 3 param) | `src/algebra/structural.cpp:525` | 4 | ↪ doc na declaração (header) |
| `symmath::substitute` (GuardedExpression · 2 param) | `src/algebra/structural.cpp:564` | 5 | `/**` Substitui em uma expressão guardada transportando suas condições. |
| `symmath::substitute` (GuardedExpression · 2 param) | `src/algebra/structural.cpp:576` | 5 | `/**` Substitui em uma expressão guardada transportando suas condições. |
| `symmath::substitute` (GuardedExpression · 3 param) | `src/algebra/structural.cpp:589` | 4 | `/**` Substitui uma origem por um substituto em uma expressão guardada. |
| `symmath::substitute_guarded` (std::optional<GuardedExpression> · 2 param) | `src/algebra/structural.cpp:358` | 8 | `/**` Substitui em uma expressão guardada transportando e completando suas condições de domínio. |
| `symmath::substitute_kind_tree` (Expression · 3 param) | `src/algebra/structural.cpp:502` | 21 | `//` [C-F12] Troca de cabeça FnKind: recursão local que preserva argumentos e |
| `symmath::sylvester_grid` (detail::RatGrid · 2 param) | `src/algebra/polynomial.cpp:1168` | 15 | `/**` Monta a matriz de Sylvester de dois polinômios densos racionais. |
| `symmath::symbol_position` (int · 2 param) | `src/algebra/groebner.cpp:1647` | 6 | `/**` Obtém a posição de um símbolo entre as incógnitas declaradas. |
| `symmath::tangent_euler` (std::optional<Expression> · 1 param) | `src/algebra/trigonometric.cpp:490` | 6 | `/**` Escreve tangente como quociente das formas exponenciais de seno e cosseno. |
| `symmath::term_from_residue` (std::optional<Expression> · 2 param) | `src/algebra/rational.cpp:306` | 5 | `/**` Monta o termo de fração parcial de um resíduo sobre um fator linear. |
| `symmath::terms_list` (std::vector<Expression> · 1 param) | `src/algebra/polynomial.cpp:717` | 5 | `/**` Lista os termos somados de uma expressão achatando Add. |
| `symmath::to_exp_tree` (Expression · 1 param) | `src/algebra/trigonometric.cpp:579` | 44 | `/**` Converte recursivamente uma árvore em formas exponenciais de funções trigonométricas e hiperbólicas. |
| `symmath::to_trig_tree` (Expression · 1 param) | `src/algebra/trigonometric.cpp:805` | 44 | `/**` Converte recursivamente uma árvore de formas exponenciais de Euler de volta a funções trigonométricas. |
| `symmath::together` (Expression · 1 param) | `src/algebra/rational.cpp:488` | 3 | `/**` Coloca uma soma de frações sobre denominador comum único. |
| `symmath::together_report` (FrontierReport · 1 param) | `src/algebra/rational.cpp:582` | 3 | `/**` Relata a colocação sobre denominador comum com canal estruturado de recusa. |
| `symmath::together_tagged` (Tagged · 1 param) | `src/algebra/rational.cpp:449` | 6 | `/**` Coloca sobre denominador comum rotulando o motivo de ausência. |
| `symmath::together_transform` (Expression · 2 param) | `src/algebra/simplify.cpp:180` | 3 | `/**` Aplica together como transformação de simplificação. |
| `symmath::trace_cancel_candidate` (void · 2 param) | `src/algebra/simplify.cpp:481` | 3 | `/**` Registra no canal de tracing a geração de uma candidata de cancelamento. |
| `symmath::trace_cancel_candidate` (void · 2 param) | `src/algebra/simplify.cpp:521` | 1 | `/**` No-op de tracing para candidata de cancelamento quando o canal está desativado. |
| `symmath::trace_candidate` (void · 4 param) | `src/algebra/simplify.cpp:467` | 7 | `/**` Registra no canal de tracing a geração de uma candidata de simplificação. |
| `symmath::trace_candidate` (void · 4 param) | `src/algebra/simplify.cpp:515` | 2 | `/**` No-op de tracing para candidata quando o canal de tracing está desativado. |
| `symmath::trace_decision` (void · 4 param) | `src/algebra/simplify.cpp:503` | 7 | `/**` Registra no canal de tracing a decisão entre entrada e resultado de simplificação. |
| `symmath::trace_decision` (void · 4 param) | `src/algebra/simplify.cpp:531` | 2 | `/**` No-op de tracing para decisão de simplificação quando o canal está desativado. |
| `symmath::trace_skipped_cancel` (void · 1 param) | `src/algebra/simplify.cpp:490` | 4 | `/**` Registra no canal de tracing um cancelamento pulado por domínio não coberto. |
| `symmath::trace_skipped_cancel` (void · 1 param) | `src/algebra/simplify.cpp:526` | 1 | `/**` No-op de tracing para cancelamento pulado quando o canal está desativado. |
| `symmath::transformation_scope_name` (const char* · 1 param) | `src/algebra/simplify.cpp:797` | 7 | `/**` Devolve o nome estável do escopo de transformações. |
| `symmath::trig_expand` (Expression · 1 param) | `src/algebra/trigonometric.cpp:857` | 1 | `/**` Expande somas de argumentos trigonométricos. |
| `symmath::trig_factor` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1037` | 3 | `/**` Fatora uma expressão trigonométrica sobre átomos trigonométricos. |
| `symmath::trig_factor_labeled` (TrigFactorResult · 1 param) | `src/algebra/trigonometric.cpp:998` | 31 | `/**` Fatora uma expressão sobre átomos trigonométricos rotulando o motivo de ausência. |
| `symmath::trig_factor_report` (FrontierReport · 1 param) | `src/algebra/trigonometric.cpp:1046` | 6 | `/**` Relata a fatoração trigonométrica com canal estruturado de recusa. |
| `symmath::trig_family` (bool · 1 param) | `src/algebra/trigonometric.cpp:878` | 5 | `/**` Testa se um FnKind pertence à família trigonométrica ou hiperbólica de expansão. |
| `symmath::trig_reduce` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1058` | 5 | `/**` Reduz potências trigonométricas e recombina somas quando há ganho estrito. |
| `symmath::trig_to_exp` (Expression · 1 param) | `src/algebra/trigonometric.cpp:1069` | 1 | `/**` Converte funções trigonométricas para suas definições exponenciais. |
| `symmath::unit_denominator` (bool · 1 param) | `src/algebra/simplify.cpp:86` | 4 | `/**` Testa se o denominador de uma forma racional é o polinômio unitário. |
| `symmath::unit_product` (bool · 2 param) | `src/algebra/simplify.cpp:226` | 3 | `/**` Testa se o produto de dois racionais é exatamente 1. |
| `symmath::validate_domain` (std::optional<const char*> · 1 param) | `src/algebra/groebner.cpp:951` | 6 | `/**` Valida o domínio de coeficientes de um cálculo de Groebner. |
| `symmath::validate_symbol_vars` (bool · 2 param) | `src/algebra/groebner.cpp:964` | 12 | `/**` Valida e registra as variáveis simbólicas distintas de um cálculo de Groebner. |
| `symmath::variable_atom` (std::optional<AtomId> · 2 param) | `src/algebra/factor.cpp:119` | 13 | `/**` Obtém o átomo puro de uma variável para factor_terms. |
| `symmath::walk` (Expression · 2 param) | `src/algebra/complex.cpp:388` | 1 | `/**` Percorre uma expressão em pós-ordem dobrando nós literais em Q(i). |
| `symmath::walk` (Expression · 2 param) | `src/algebra/complex.cpp:411` | 13 | `/**` Percorre uma expressão em pós-ordem dobrando nós literais em Q(i) dentro do orçamento. |
| `symmath::walks_into` (bool · 1 param) | `src/algebra/complex.cpp:256` | 10 | `/**` Testa se um nó pertence a uma das cabeças percorridas pela expansão complexa. |
