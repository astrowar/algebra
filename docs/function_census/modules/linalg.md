# Modulo: linalg — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 308 funcoes · 255 definicoes · 245 com `///` · 63 sem doc.

## Public (74)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::DetResult::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:206` | 1 | `/**` Indica se o resultado de determinante carrega uma falha nomeada. |
| `symmath::DiagonalizationReport::failed` (bool · 0 param) | `include/symmath/linalg/eigen.hpp:61` | 1 | `/**` Indica se o relatório de diagonalização carrega uma falha nomeada. |
| `symmath::EigenResult::failed` (bool · 0 param) | `include/symmath/linalg/eigen.hpp:38` | 1 | `/**` Indica se o resultado carrega uma falha nomeada. |
| `symmath::GramSchmidtResult::failed` (bool · 0 param) | `include/symmath/linalg/vector_geometry.hpp:110` | 1 | `/**` Indica se o resultado de Gram-Schmidt carrega uma falha nomeada. |
| `symmath::InverseResult::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:189` | 1 | `/**` Indica se o resultado de inversa carrega uma falha nomeada. |
| `symmath::LUFactors::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:83` | 1 | `/**` Indica se a fatoração carrega uma falha nomeada. |
| `symmath::LeastSquaresResult::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:128` | 1 | `/**` Indica se o resultado de mínimos quadrados carrega uma falha nomeada. |
| `symmath::LinearSolution::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:70` | 1 | `/**` Indica se a solução carrega uma falha nomeada. |
| `symmath::LinearSolution::unique` (bool · 0 param) | `include/symmath/linalg/solve.hpp:65` | 1 | `/**` Indica se a solução é única incondicionalmente. |
| `symmath::LinearSystem::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:106` | 1 | `/**` Indica se o sistema carregado carrega uma falha nomeada. |
| `symmath::LpResult::failed` (bool · 0 param) | `include/symmath/linalg/linear_programming.hpp:60` | 1 | `/**` Indica se o resultado carrega uma falha nomeada. |
| `symmath::Matrix::Matrix` (— · 0 param) | `include/symmath/linalg/matrix.hpp:41` | 1 | `/**` Cria a matriz vazia 0×0. |
| `symmath::Matrix::at` (Result<Expression> · 2 param) | `include/symmath/linalg/matrix.hpp:97` | 1 | `/**` Lê a entrada na coordenada 1-based. |
| `symmath::Matrix::block` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:122` | 1 | `/**` Extrai a submatriz selecionada por índices de linha e coluna. |
| `symmath::Matrix::cols` (long long · 0 param) | `include/symmath/linalg/matrix.hpp:84` | 1 | `/**` Devolve o número de colunas da matriz. |
| `symmath::Matrix::diagonal` (Matrix · 1 param) | `include/symmath/linalg/matrix.hpp:73` | 1 | `/**` Cria a matriz diagonal quadrada a partir das entradas. |
| `symmath::Matrix::empty` (bool · 0 param) | `include/symmath/linalg/matrix.hpp:89` | 1 | `/**` Indica se a matriz é vazia (zero linhas ou colunas). |
| `symmath::Matrix::from_function` (Result<Matrix> · 3 param) | `include/symmath/linalg/matrix.hpp:59` | 2 | `/**` Constrói uma matriz avaliando uma função pura por coordenada. |
| `symmath::Matrix::from_rows` (Result<Matrix> · 1 param) | `include/symmath/linalg/matrix.hpp:49` | 1 | `/**` Constrói uma matriz a partir de linhas. |
| `symmath::Matrix::identity` (Result<Matrix> · 1 param) | `include/symmath/linalg/matrix.hpp:67` | 1 | `/**` Cria a matriz identidade de ordem size. |
| `symmath::Matrix::rows` (long long · 0 param) | `include/symmath/linalg/matrix.hpp:79` | 1 | `/**` Devolve o número de linhas da matriz. |
| `symmath::Matrix::rows_data` (const std::vector<Vector>& · 0 param) | `include/symmath/linalg/matrix.hpp:132` | 1 | `/**` Devolve as linhas armazenadas da matriz. |
| `symmath::Matrix::transpose` (Matrix · 0 param) | `include/symmath/linalg/matrix.hpp:126` | 1 | `/**` Devolve a matriz transposta. |
| `symmath::Matrix::try_at` (std::optional<Expression> · 2 param) | `include/symmath/linalg/matrix.hpp:105` | 1 | `/**` Lê a entrada na coordenada 1-based sem reportar erro. |
| `symmath::Matrix::with_entry` (Result<Matrix> · 3 param) | `include/symmath/linalg/matrix.hpp:115` | 1 | `/**` Devolve uma cópia da matriz com uma entrada substituída. |
| `symmath::MatrixReadReport::failed` (bool · 0 param) | `include/symmath/linalg/matrix.hpp:168` | 1 | `/**` Indica se o relatório de leitura carrega uma falha. |
| `symmath::RowReduceResult::failed` (bool · 0 param) | `include/symmath/linalg/solve.hpp:95` | 1 | `/**` Indica se o resultado de redução carrega uma falha nomeada. |
| `symmath::adjugate` (Result<Matrix> · 2 param) | `include/symmath/linalg/solve.hpp:244` | 1 | `/**` Calcula a adjunta (matriz dos cofatores transposta). |
| `symmath::angle_cos` (AngleCosResult · 2 param) | `include/symmath/linalg/vector_geometry.hpp:65` | 1 | `/**` Calcula o cosseno do ângulo entre dois vetores. |
| `symmath::characteristic_polynomial` (Result<Expression> · 2 param) | `include/symmath/linalg/eigen.hpp:82` | 1 | `/**` Calcula o polinômio característico det(x·I − A). |
| `symmath::coefficient_arrays` (LinearSystem · 2 param) | `include/symmath/linalg/solve.hpp:169` | 2 | `/**` Converte equações lineares em matriz de coeficientes e lado direito. |
| `symmath::cofactor` (Result<Expression> · 3 param) | `include/symmath/linalg/solve.hpp:237` | 1 | `/**` Calcula o cofator (-1)^(i+j) det(minor) de uma entrada. |
| `symmath::columnspace` (Result<std::vector<Vector>> · 1 param) | `include/symmath/linalg/solve.hpp:264` | 1 | `/**` Calcula uma base do espaço-coluna. |
| `symmath::commutator` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:237` | 1 | `/**` Calcula o comutador [A,B] = AB − BA. |
| `symmath::consistency_name` (const char* · 1 param) | `include/symmath/linalg/solve.hpp:50` | 1 | `/**` Devolve o nome textual de uma consistência. |
| `symmath::constraint_sense_name` (const char* · 1 param) | `include/symmath/linalg/linear_programming.hpp:26` | 1 | `/**` Devolve o nome textual do sentido de uma restrição. |
| `symmath::cross` (Result<Vector> · 2 param) | `include/symmath/linalg/vector_geometry.hpp:34` | 1 | `/**` Calcula o produto vetorial em R^3. |
| `symmath::default_zero_test` (ZeroKind · 1 param) | `include/symmath/linalg/solve.hpp:33` | 1 | `/**` Classifica uma expressão quanto a ser zero. |
| `symmath::determinant` (DetResult · 2 param) | `include/symmath/linalg/solve.hpp:214` | 1 | `/**` Calcula o determinante de uma matriz quadrada. |
| `symmath::diagonalize` (DiagonalizationReport · 1 param) | `include/symmath/linalg/eigen.hpp:74` | 1 | `/**` Decide diagonalizabilidade real por política sobre os dados de `eigensystem`: |
| `symmath::dot` (Result<Expression> · 2 param) | `include/symmath/linalg/matrix.hpp:193` | 1 | `/**` Calcula o produto interno de dois vetores. |
| `symmath::eigensystem` (EigenResult · 2 param) | `include/symmath/linalg/eigen.hpp:47` | 2 | `/**` Computa autovalores e bases de autovetores exatos de uma matriz. |
| `symmath::gram_schmidt` (GramSchmidtResult · 2 param) | `include/symmath/linalg/vector_geometry.hpp:122` | 2 | `/**` Processo de Gram-Schmidt clássico (columnwise, na ordem de entrada): |
| `symmath::inverse` (InverseResult · 2 param) | `include/symmath/linalg/solve.hpp:197` | 1 | `/**` Calcula a inversa de uma matriz quadrada. |
| `symmath::least_squares` (LeastSquaresResult · 3 param) | `include/symmath/linalg/solve.hpp:141` | 2 | `/**` Resolve mínimos quadrados exatos por equações normais AᵀA x = Aᵀy. |
| `symmath::linear_programming` (LpResult · 2 param) | `include/symmath/linalg/linear_programming.hpp:69` | 2 | `/**` Resolve um programa linear exato por simplex racional. |
| `symmath::linear_solve` (LinearSolution · 3 param) | `include/symmath/linalg/solve.hpp:115` | 2 | `/**` Resolve o sistema linear Ax = b. |
| `symmath::lp_status_name` (const char* · 1 param) | `include/symmath/linalg/linear_programming.hpp:49` | 1 | `/**` Devolve o nome textual de um status de programação linear. |
| `symmath::lu_factor` (LUFactors · 2 param) | `include/symmath/linalg/solve.hpp:149` | 1 | `/**` Fatora uma matriz quadrada em fatores L e U com permutação. |
| `symmath::lu_solve` (LinearSolution · 2 param) | `include/symmath/linalg/solve.hpp:155` | 1 | `/**` Resolve Ax = b a partir de fatores LU pré-computados. |
| `symmath::matmul` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:183` | 1 | `/**` Calcula o produto de matrizes. |
| `symmath::matrix_add` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:213` | 1 | `/**` Soma duas matrizes elemento a elemento. |
| `symmath::matrix_negate` (Result<Matrix> · 1 param) | `include/symmath/linalg/matrix.hpp:231` | 1 | `/**` Negra cada entrada da matriz. |
| `symmath::matrix_power` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:206` | 1 | `/**` Eleva uma matriz quadrada a uma potência inteira. |
| `symmath::matrix_scale` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:226` | 1 | `/**` Multiplica cada entrada da matriz por um escalar. |
| `symmath::matrix_status_name` (const char* · 1 param) | `include/symmath/linalg/solve.hpp:178` | 1 | `/**` Devolve o nome textual de um status de matriz. |
| `symmath::matrix_sub` (Result<Matrix> · 2 param) | `include/symmath/linalg/matrix.hpp:219` | 1 | `/**` Subtrai duas matrizes elemento a elemento. |
| `symmath::matvec` (Result<Vector> · 2 param) | `include/symmath/linalg/matrix.hpp:188` | 1 | `/**` Multiplica uma matriz por um vetor. |
| `symmath::minor` (Result<Matrix> · 3 param) | `include/symmath/linalg/solve.hpp:229` | 1 | `/**` Remove uma linha e uma coluna, formando a submatriz menor. |
| `symmath::norm` (Result<Expression> · 1 param) | `include/symmath/linalg/vector_geometry.hpp:47` | 1 | `/**` Calcula a norma ‖v‖ em forma fechada exata. |
| `symmath::norm_sq` (Result<Expression> · 1 param) | `include/symmath/linalg/vector_geometry.hpp:40` | 1 | `/**` Calcula a norma ao quadrado v·v. |
| `symmath::nullspace` (Result<std::vector<Vector>> · 1 param) | `include/symmath/linalg/solve.hpp:258` | 1 | `/**` Calcula uma base do núcleo {x : Ax = 0}. |
| `symmath::permanent` (Result<Expression> · 1 param) | `include/symmath/linalg/solve.hpp:251` | 1 | `/**` Calcula o permanente (soma sobre permutações sem sinais). |
| `symmath::project_onto` (ProjectionResult · 3 param) | `include/symmath/linalg/vector_geometry.hpp:86` | 2 | `/**` Projeta v sobre a reta do eixo. |
| `symmath::rank` (Result<long long> · 2 param) | `include/symmath/linalg/solve.hpp:220` | 1 | `/**` Calcula o posto (número de colunas-pivô) de uma matriz. |
| `symmath::row_reduce` (RowReduceResult · 2 param) | `include/symmath/linalg/solve.hpp:161` | 1 | `/**` Reduz a matriz à forma escalonada reduzida (RREF). |
| `symmath::rowspace` (Result<std::vector<Vector>> · 1 param) | `include/symmath/linalg/solve.hpp:270` | 1 | `/**` Calcula uma base do espaço-linha. |
| `symmath::to_expression` (Expression · 1 param) | `include/symmath/linalg/matrix.hpp:145` | 1 | `/**` Converte a matriz em nó autodescritivo Matrix(r, c, dados) da AST. |
| `symmath::trace` (Result<Expression> · 1 param) | `include/symmath/linalg/matrix.hpp:198` | 1 | `/**` Calcula o traço (soma da diagonal) de uma matriz quadrada. |
| `symmath::try_matrix` (std::optional<Matrix> · 1 param) | `include/symmath/linalg/matrix.hpp:152` | 1 | `/**` Reconstrói uma matriz a partir de um nó autodescritivo Matrix(...). |
| `symmath::try_matrix_report` (MatrixReadReport · 1 param) | `include/symmath/linalg/matrix.hpp:176` | 1 | `/**` Lê uma matriz de uma expressão reportando recusa nomeada. |
| `symmath::vector_add` (Result<Vector> · 2 param) | `include/symmath/linalg/vector_geometry.hpp:93` | 1 | `/**` Soma dois vetores componente a componente. |
| `symmath::vector_sub` (Result<Vector> · 2 param) | `include/symmath/linalg/vector_geometry.hpp:98` | 1 | `/**` Subtrai dois vetores componente a componente. |
| `symmath::zero_kind_name` (const char* · 1 param) | `include/symmath/linalg/solve.hpp:26` | 1 | `/**` Devolve o nome textual de um tipo de zero. |

## Internal (234)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `LinearSolution::unique` (bool · 0 param) | `src/linalg/solve.cpp:1158` | 8 | ⚠️ **sem doc** |
| `Matrix::at` (Result<Expression> · 2 param) | `src/linalg/matrix.cpp:141` | 6 | ⚠️ **sem doc** |
| `Matrix::block` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:164` | 40 | ⚠️ **sem doc** |
| `Matrix::diagonal` (Matrix · 1 param) | `src/linalg/matrix.cpp:129` | 11 | ⚠️ **sem doc** |
| `Matrix::from_function` (Result<Matrix> · 3 param) | `src/linalg/matrix.cpp:113` | 7 | ⚠️ **sem doc** |
| `Matrix::from_rows` (Result<Matrix> · 1 param) | `src/linalg/matrix.cpp:74` | 16 | ⚠️ **sem doc** |
| `Matrix::identity` (Result<Matrix> · 1 param) | `src/linalg/matrix.cpp:121` | 7 | ⚠️ **sem doc** |
| `Matrix::transpose` (Matrix · 0 param) | `src/linalg/matrix.cpp:205` | 10 | ⚠️ **sem doc** |
| `Matrix::try_at` (std::optional<Expression> · 2 param) | `src/linalg/matrix.cpp:148` | 5 | ⚠️ **sem doc** |
| `Matrix::with_entry` (Result<Matrix> · 3 param) | `src/linalg/matrix.cpp:154` | 9 | ⚠️ **sem doc** |
| `symmath::RadicalSplit::absorb_linear_residual` (bool · 2 param) | `src/linalg/eigen.cpp:927` | 8 | `/**` Absorve um resíduo linear (grau 1) como raiz racional exata. |
| `symmath::RadicalSplit::append_residual_entries` (bool · 3 param) | `src/linalg/eigen.cpp:888` | 16 | `/**` Adiciona as raízes do resíduo fechado, racionais a found e radicais a roots. |
| `symmath::RadicalSplit::attempt_higher_degree` (std::optional<EigenResult> · 2 param) | `src/linalg/eigen.cpp:963` | 17 | `/**` Resolve o caso racional de grau >= 3 por charpoly, deflação e fechamento. |
| `symmath::RadicalSplit::certified_multiplicity` (std::optional<long long> · 2 param) | `src/linalg/eigen.cpp:796` | 14 | `/**` Certifica a multiplicidade de u + w√d por divisões exatas pelo polinômio mínimo. |
| `symmath::RadicalSplit::classify_split_mul_term` (bool · 5 param) | `src/linalg/eigen.cpp:724` | 26 | `/**` Classifica um termo aditivo como racional ou coef·√m. |
| `symmath::RadicalSplit::closed_residual_roots` (std::optional<std::vector<Expression>> · 1 param) | `src/linalg/eigen.cpp:845` | 9 | `/**` Fecha as raízes de resíduos quadráticos, biquadrados ou quartos de Ferrari. |
| `symmath::RadicalSplit::divide_by_monic_quad` (std::pair<DensePoly, DensePoly> · 3 param) | `src/linalg/eigen.cpp:776` | 14 | `/**` Divide um polinômio por t² + Bt + C mônico. |
| `symmath::RadicalSplit::finish_higher` (std::optional<EigenResult> · 2 param) | `src/linalg/eigen.cpp:909` | 13 | `/**` Fecha um resultado de grau >= 3 verificando a soma das multiplicidades. |
| `symmath::RadicalSplit::rational_entries` (std::optional<std::vector<CertifiedRoot>> · 2 param) | `src/linalg/eigen.cpp:859` | 19 | `/**` Agrupa raízes racionais deflacionadas com multiplicidades e núcleos. |
| `symmath::RadicalSplit::residual_root_entry` (std::optional<CertifiedRoot> · 2 param) | `src/linalg/eigen.cpp:827` | 13 | `/**` Monta uma entrada certificada para autovalor radical de resíduo. |
| `symmath::RadicalSplit::root_value_proven` (bool · 2 param) | `src/linalg/eigen.cpp:815` | 6 | `/**` Prova que λ é raiz do resíduo pós-deflação. |
| `symmath::RadicalSplit::route_residual_rational` (bool · 3 param) | `src/linalg/eigen.cpp:879` | 2 | ⚠️ **sem doc** |
| `symmath::RadicalSplit::route_residual_rational` (bool · 3 param) | `src/linalg/eigen.cpp:941` | 16 | `/**` Conta a multiplicidade de uma raiz racional por divisões sintéticas exatas. |
| `symmath::RadicalSplit::split_add_radical` (std::optional<RadicalSplit> · 1 param) | `src/linalg/eigen.cpp:755` | 14 | `/**` Decompõe um autovalor como u + w√d. |
| `symmath::accumulate_folded` (Expression · 2 param) | `src/linalg/matrix.cpp:48` | 7 | `/**` Acumula uma soma com fold (racionais somam exatos). |
| `symmath::accumulate_folded` (Expression · 2 param) | `src/linalg/vector_geometry.cpp:275` | 7 | `/**` Acumula uma soma com fold racional. |
| `symmath::accumulate_product` (CanonPoly · 4 param) | `src/linalg/eigen.cpp:342` | 13 | `/**` Acumula coeff·quotient·factor em um polinômio, anulando entradas que zeram. |
| `symmath::adjugate` (Result<Matrix> · 2 param) | `src/linalg/solve.cpp:1364` | 16 | ⚠️ **sem doc** |
| `symmath::angle_cos` (AngleCosResult · 2 param) | `src/linalg/vector_geometry.cpp:375` | 20 | ↪ doc na declaração (header) |
| `symmath::append_identity` (RatGrid · 1 param) | `src/linalg/solve.cpp:286` | 7 | `/**` Anexa a identidade à direita, formando [A\|I]. |
| `symmath::append_nonzero_fact` (bool · 3 param) | `src/linalg/solve.cpp:634` | 7 | `/**` Acrescenta um fato Nonzero(render(numerador)) à condição acumulada. |
| `symmath::append_upper_bound_rows` (void · 2 param) | `src/linalg/linear_programming.cpp:307` | 16 | `/**` Adiciona uma linha AtMost para cada upper bound finito. |
| `symmath::assemble_bounded_optimal` (LpResult · 2 param) | `src/linalg/linear_programming.cpp:359` | 11 | `/**` Monta um LpResult ótimo a partir do tableau final. |
| `symmath::assemble_pairs` (std::optional<EigenResult> · 2 param) | `src/linalg/eigen.cpp:440` | 10 | `/**` Verifica pares e monta um EigenResult com failure None. |
| `symmath::assign_rendered` (bool · 3 param) | `src/linalg/solve.cpp:881` | 6 | `/**` Renderiza uma forma em target. |
| `symmath::atom_key_of` (std::optional<AtomKey> · 2 param) | `src/linalg/eigen.cpp:261` | 8 | `/**` Extrai a chave-átomo de uma expressão. |
| `symmath::back_substitute` (RatVec · 2 param) | `src/linalg/solve.cpp:188` | 13 | `/**` Resolve Ux = rhs por substituição retroativa. |
| `symmath::base_positive` (bool · 1 param) | `src/linalg/vector_geometry.cpp:194` | 6 | `/**` Testa se a base de uma potência tem sinal positivo provado. |
| `symmath::build_function` (Matrix · 3 param) | `src/linalg/matrix.cpp:97` | 14 | `/**` Monta uma matriz sem validação avaliando build linha a linha. |
| `symmath::canonically_same` (bool · 3 param) | `src/linalg/eigen.cpp:188` | 5 | `/**` Testa a igualdade canônica de polinômios. |
| `symmath::characteristic_polynomial` (Result<Expression> · 2 param) | `src/linalg/eigen.cpp:1088` | 28 | ↪ doc na declaração (header) |
| `symmath::charpoly_at` (Rational · 2 param) | `src/linalg/eigen.cpp:55` | 11 | `/**` Avalia det(tI − A) para t inteiro em matriz racional. |
| `symmath::charpoly_dense` (std::optional<DensePoly> · 1 param) | `src/linalg/eigen.cpp:632` | 12 | `/**` Computa o polinômio característico denso crescente por interpolação em pontos inteiros. |
| `symmath::coefficient_arrays` (LinearSystem · 2 param) | `src/linalg/solve.cpp:1225` | 16 | ↪ doc na declaração (header) |
| `symmath::cofactor` (Result<Expression> · 3 param) | `src/linalg/solve.cpp:1350` | 13 | ↪ doc na declaração (header) |
| `symmath::collect_cost_monomials` (MonomialVectors · 1 param) | `src/linalg/linear_programming.cpp:480` | 10 | `/**` Agrega os monômios do custo em vetores de coeficientes por variável. |
| `symmath::collect_equality_system` (EquiSystem · 3 param) | `src/linalg/linear_programming.cpp:455` | 17 | `/**` Coleta o sistema de igualdades (linhas Equal e bounds fixas). |
| `symmath::columnspace` (Result<std::vector<Vector>> · 1 param) | `src/linalg/solve.cpp:1427` | 12 | ↪ doc na declaração (header) |
| `symmath::combine_sub` (Expression · 2 param) | `src/linalg/vector_geometry.cpp:287` | 13 | `/**` Subtrai com fold racional. |
| `symmath::commutator` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:458` | 13 | ↪ doc na declaração (header) |
| `symmath::consistency_name` (const char* · 1 param) | `src/linalg/solve.cpp:1070` | 8 | ↪ doc na declaração (header) |
| `symmath::constancy_multiplier` (std::optional<RatVec> · 2 param) | `src/linalg/linear_programming.cpp:495` | 13 | `/**` Certifica que um vetor direção está no rowspace racional das igualdades. |
| `symmath::constant_part` (std::optional<Rational> · 1 param) | `src/linalg/linear_programming.cpp:139` | 5 | `/**` Extrai a parte constante de um CanonPoly. |
| `symmath::constraint_sense_name` (const char* · 1 param) | `src/linalg/linear_programming.cpp:591` | 8 | ↪ doc na declaração (header) |
| `symmath::cross` (Result<Vector> · 2 param) | `src/linalg/vector_geometry.cpp:341` | 13 | ↪ doc na declaração (header) |
| `symmath::dec51_entry_participates` (bool · 1 param) | `src/linalg/eigen.cpp:1027` | 11 | `/**` Testa se uma entrada participa do domínio Q(átomos livres) do charpoly simbólico. |
| `symmath::default_zero_test` (ZeroKind · 1 param) | `src/linalg/solve.cpp:1062` | 7 | ↪ doc na declaração (header) |
| `symmath::deflate_rationals` (DeflateOutcome · 3 param) | `src/linalg/eigen.cpp:654` | 35 | `/**` Deflaciona raízes racionais do polinômio por Ruffini até grau <= 2. |
| `symmath::denominator_is_constant` (bool · 1 param) | `src/linalg/eigen.cpp:251` | 5 | `/**` Indica se um denominador é constante (sem átomos). |
| `symmath::detail::build_standard_form` (SimplexTableau · 3 param) | `src/linalg/lp_detail.cpp:162` | 26 | ↪ doc na declaração (header) |
| `symmath::detail::build_standard_form` (SimplexTableau · 3 param) | `src/linalg/lp_detail.hpp:40` | 2 | `/**` Monta a forma padronizada do simplex (Ax ⋛ b) com folgas e artificiais. |
| `symmath::detail::choose_entering` (long long · 2 param) | `src/linalg/lp_detail.cpp:64` | 8 | `/**` Escolhe a coluna de entrada pela regra de Bland. |
| `symmath::detail::choose_leaving` (long long · 2 param) | `src/linalg/lp_detail.cpp:77` | 18 | `/**` Escolhe a linha de saída pelo teste da razão mínima de Bland. |
| `symmath::detail::evaluate_objective` (Rational · 2 param) | `src/linalg/lp_detail.cpp:227` | 8 | ↪ doc na declaração (header) |
| `symmath::detail::evaluate_objective` (Rational · 2 param) | `src/linalg/lp_detail.hpp:65` | 1 | `/**` Avalia o objetivo c·x na solução da base atual. |
| `symmath::detail::find_exit_column` (long long · 2 param) | `src/linalg/lp_detail.cpp:154` | 5 | `/**` Encontra a primeira coluna não artificial não nula de uma linha. |
| `symmath::detail::flip_sense` (ConstraintSense · 1 param) | `src/linalg/lp_detail.cpp:30` | 5 | `/**` Inverte o sentido de uma restrição (AtLeast ↔ AtMost). |
| `symmath::detail::install_artificial_columns` (void · 4 param) | `src/linalg/lp_detail.cpp:124` | 17 | `/**` Instala colunas artificiais e a base inicial nas linhas que precisam. |
| `symmath::detail::is_basic` (bool · 2 param) | `src/linalg/lp_detail.cpp:55` | 3 | `/**` Indica se uma coluna está na base do tableau. |
| `symmath::detail::negated_row` (RatVec · 1 param) | `src/linalg/lp_detail.cpp:19` | 6 | `/**` Negra cada entrada de uma linha. |
| `symmath::detail::pivot` (void · 3 param) | `src/linalg/lp_detail.cpp:101` | 16 | `/**` Realiza um pivô normalizando a linha e eliminando a coluna nas demais linhas. |
| `symmath::detail::read_solution` (std::optional<RatVec> · 1 param) | `src/linalg/lp_detail.cpp:218` | 8 | ↪ doc na declaração (header) |
| `symmath::detail::read_solution` (std::optional<RatVec> · 1 param) | `src/linalg/lp_detail.hpp:60` | 1 | `/**` Lê a solução de decisão das colunas originais na base final. |
| `symmath::detail::reduced_cost` (Rational · 3 param) | `src/linalg/lp_detail.cpp:41` | 9 | `/**` Calcula o custo reduzido c_j − c_B·B^{-1}A_j de uma coluna. |
| `symmath::detail::remove_artificials` (void · 1 param) | `src/linalg/lp_detail.cpp:199` | 18 | ↪ doc na declaração (header) |
| `symmath::detail::remove_artificials` (void · 1 param) | `src/linalg/lp_detail.hpp:54` | 1 | `/**` Remove artificiais da base quando possível e descarta linhas redundantes. |
| `symmath::detail::row_has_artificial` (bool · 2 param) | `src/linalg/lp_detail.cpp:146` | 3 | `/**` Indica se a base de uma linha é artificial. |
| `symmath::detail::run_simplex` (LpOutcome · 2 param) | `src/linalg/lp_detail.cpp:189` | 9 | ↪ doc na declaração (header) |
| `symmath::detail::run_simplex` (LpOutcome · 2 param) | `src/linalg/lp_detail.hpp:49` | 1 | `/**` Minimiza objective·x no tableau até o ótimo de Bland. |
| `symmath::determinant` (DetResult · 2 param) | `src/linalg/solve.cpp:1291` | 32 | ⚠️ **sem doc** |
| `symmath::diagonal_basis` (std::vector<Vector> · 2 param) | `src/linalg/eigen.cpp:116` | 6 | `/**` Dá a base de autovetores de uma matriz diagonal 2×2. |
| `symmath::diagonal_matrix` (bool · 1 param) | `src/linalg/eigen.cpp:95` | 3 | `/**` Indica se a matriz 2×2 é diagonal (entradas fora da diagonal zero). |
| `symmath::diagonalize` (DiagonalizationReport · 1 param) | `src/linalg/eigen.cpp:1117` | 62 | ↪ doc na declaração (header) |
| `symmath::dot` (Result<Expression> · 2 param) | `src/linalg/matrix.cpp:321` | 11 | ↪ doc na declaração (header) |
| `symmath::eigen_vector_2x2` (Vector · 2 param) | `src/linalg/eigen.cpp:85` | 5 | `/**` Constrói um autovetor de matriz 2×2 para um autovalor. |
| `symmath::eigensystem` (EigenResult · 2 param) | `src/linalg/eigen.cpp:983` | 38 | ↪ doc na declaração (header) |
| `symmath::eliminate_lu_column` (bool · 3 param) | `src/linalg/solve.cpp:104` | 16 | `/**` Elimina uma coluna LU com pivoteamento parcial (maior módulo). |
| `symmath::entry_at` (Expression · 3 param) | `src/linalg/eigen.cpp:179` | 4 | `/**` Lê uma entrada por índices 0-based. |
| `symmath::entry_is_parameter` (bool · 1 param) | `src/linalg/eigen.cpp:161` | 3 | `/**` Indica se uma entrada é parâmetro (símbolo ou racional). |
| `symmath::entry_or_null` (Expression · 3 param) | `src/linalg/matrix.cpp:68` | 3 | `/**` Lê uma entrada por coordenadas 1-based. |
| `symmath::exact_rational` (std::optional<Rational> · 1 param) | `src/linalg/matrix.cpp:21` | 4 | `/**` Lê um racional exato de um literal Rational. |
| `symmath::expand_matrix` (void · 4 param) | `src/linalg/linear_programming.cpp:286` | 17 | `/**` Expande as restrições para as colunas expandidas e ajusta rhs pelos shifts. |
| `symmath::expand_program` (Expansion · 6 param) | `src/linalg/linear_programming.cpp:328` | 10 | `/**` Monta o programa expandido completo (plano, matriz e upper bounds). |
| `symmath::extract_inverse_block` (RatGrid · 2 param) | `src/linalg/solve.cpp:298` | 7 | `/**` Extrai o bloco n×n de inversa de uma matriz reduzida. |
| `symmath::extract_linear_system` (LinearSystem · 3 param) | `src/linalg/solve.cpp:244` | 22 | `/**` Extrai o sistema linear completo a partir das equações. |
| `symmath::extract_one_equation` (bool · 5 param) | `src/linalg/solve.cpp:224` | 15 | `/**` Extrai coeficientes e constante de uma equação do tipo EvEqual. |
| `symmath::find_unknown_column` (int · 2 param) | `src/linalg/solve.cpp:208` | 8 | `/**` Localiza a incógnita de um monômio linear. |
| `symmath::first_radical` (Expression · 1 param) | `src/linalg/eigen.cpp:284` | 8 | `/**` Encontra o primeiro radical (Pow de expoente 1/2) na árvore. |
| `symmath::fold_product` (Expression · 2 param) | `src/linalg/matrix.cpp:30` | 13 | `/**` Multiplica dois fatores com fold trivial (zero anula, um desaparece, racionais combinam). |
| `symmath::fold_product` (Expression · 2 param) | `src/linalg/vector_geometry.cpp:205` | 65 | `/**` Multiplica dois fatores com fold racional e combinação de potências de mesma base positiva. |
| `symmath::fold_quotient` (Expression · 2 param) | `src/linalg/vector_geometry.cpp:306` | 12 | `/**` Divide com fold quando ambos os lados são racionais. |
| `symmath::fold_sum` (Expression · 2 param) | `src/linalg/matrix.cpp:392` | 7 | `/**` Soma dois termos com fold (zero some, racionais combinam). |
| `symmath::folded_dot` (Expression · 2 param) | `src/linalg/vector_geometry.cpp:323` | 7 | `/**` Calcula o produto interno com fold. |
| `symmath::forward_substitute` (RatVec · 2 param) | `src/linalg/solve.cpp:173` | 10 | `/**` Resolve Lx = rhs por substituição direta. |
| `symmath::gauss_solution` (LinearSolution · 1 param) | `src/linalg/solve.cpp:63` | 11 | `/**` Converte um resultado ExactGauss em LinearSolution. |
| `symmath::gram_schmidt` (GramSchmidtResult · 2 param) | `src/linalg/vector_geometry.cpp:448` | 92 | ⚠️ **sem doc** |
| `symmath::horner_tree` (Expression · 2 param) | `src/linalg/eigen.cpp:73` | 7 | `/**` Monta o polinômio como árvore a partir de coeficientes crescentes. |
| `symmath::inconsistent_solution` (LinearSolution · 1 param) | `src/linalg/solve.cpp:51` | 7 | `/**` Monta um LinearSolution inconsistente com o posto dado. |
| `symmath::infeasible_result` (LpResult · 0 param) | `src/linalg/linear_programming.cpp:386` | 6 | `/**` Cria um LpResult de status Infeasible. |
| `symmath::inverse` (InverseResult · 2 param) | `src/linalg/solve.cpp:1252` | 12 | ⚠️ **sem doc** |
| `symmath::is_half_power` (bool · 1 param) | `src/linalg/eigen.cpp:274` | 5 | `/**` Indica se um nó é Pow de expoente 1/2 (radical). |
| `symmath::is_linear_unknowns` (bool · 1 param) | `src/linalg/solve.cpp:271` | 8 | `/**` Testa se as incógnitas são símbolos não nulos e distintos. |
| `symmath::is_literal_rational_zero` (bool · 1 param) | `src/linalg/eigen.cpp:169` | 3 | `/**` Indica se um valor é literal racional zero. |
| `symmath::kernel_basis` (std::vector<Vector> · 2 param) | `src/linalg/eigen.cpp:694` | 19 | `/**` Calcula uma base do núcleo de A − λI em racionais. |
| `symmath::least_squares` (LeastSquaresResult · 3 param) | `src/linalg/solve.cpp:1108` | 49 | ⚠️ **sem doc** |
| `symmath::linear_programming` (LpResult · 2 param) | `src/linalg/linear_programming.cpp:610` | 21 | ⚠️ **sem doc** |
| `symmath::linear_solve` (LinearSolution · 3 param) | `src/linalg/solve.cpp:1079` | 28 | ⚠️ **sem doc** |
| `symmath::lower_triangle_of` (RatGrid · 1 param) | `src/linalg/solve.cpp:147` | 9 | `/**` Extrai a matriz L unitária de uma matriz fatorada. |
| `symmath::lp_status_name` (const char* · 1 param) | `src/linalg/linear_programming.cpp:600` | 9 | ↪ doc na declaração (header) |
| `symmath::lu_decompose` (LuWork · 1 param) | `src/linalg/solve.cpp:131` | 11 | `/**` Decompõe uma matriz racional em LU com pivoteamento parcial. |
| `symmath::lu_factor` (LUFactors · 2 param) | `src/linalg/solve.cpp:1180` | 26 | ⚠️ **sem doc** |
| `symmath::lu_solve` (LinearSolution · 2 param) | `src/linalg/solve.cpp:1207` | 17 | ↪ doc na declaração (header) |
| `symmath::map_pair` (Matrix · 3 param) | `src/linalg/matrix.cpp:414` | 8 | `/**` Aplica combine elemento a elemento em formas iguais já validadas. |
| `symmath::mat03_allowed_entry` (bool · 1 param) | `src/linalg/solve.cpp:352` | 3 | `/**` Indica se uma entrada é símbolo ou racional. |
| `symmath::mat03_canonicalize` (std::optional<Mat03Canon> · 1 param) | `src/linalg/solve.cpp:366` | 17 | `/**` Canonicaliza uma matriz quadrada de ordem 1..kMat03MaxDim com entradas Rational\|Symbol. |
| `symmath::mat03_det` (std::optional<CanonPoly> · 2 param) | `src/linalg/solve.cpp:413` | 12 | `/**` Calcula o determinante por expansão de cofatores da primeira linha. |
| `symmath::mat03_formal_inverse` (std::optional<Matrix> · 2 param) | `src/linalg/solve.cpp:430` | 14 | `/**` Monta a inversa formal adjugada/det. |
| `symmath::mat03_identity_proven` (bool · 3 param) | `src/linalg/solve.cpp:468` | 11 | `/**` Prova que A·B = I entrada a entrada como função racional. |
| `symmath::mat03_minor` (PolyGrid · 3 param) | `src/linalg/solve.cpp:388` | 11 | `/**` Suprime uma linha e uma coluna de uma grade de CanonPoly. |
| `symmath::mat03_negated` (CanonPoly · 1 param) | `src/linalg/solve.cpp:404` | 4 | `/**` Negra os coeficientes de um polinômio. |
| `symmath::mat03_product_entry` (Expression · 4 param) | `src/linalg/solve.cpp:451` | 12 | `/**` Calcula a entrada 0-based (row, column) de matrix·inverse. |
| `symmath::mat04_augmented_rref` (std::optional<ParametricRref> · 2 param) | `src/linalg/solve.cpp:783` | 17 | `/**` Reduz a matriz aumentada [A\|b] à RREF sobre funções racionais. |
| `symmath::mat04_cell` (std::optional<CanonRatForm> · 2 param) | `src/linalg/solve.cpp:773` | 5 | `/**` Converte uma entrada polynomializável em forma racional canônica. |
| `symmath::mat04_degenerate_verdict` (std::optional<LinearSolution> · 2 param) | `src/linalg/solve.cpp:844` | 32 | `/**` Decide posto, consistência e família geral por RREF aumentada no corpo de funções racionais. |
| `symmath::mat04_doolittle_sweep` (bool · 4 param) | `src/linalg/solve.cpp:970` | 24 | `/**` Executa Doolittle sem permutação registrando multiplicadores e condições. |
| `symmath::mat04_join_nonzero` (std::optional<Expression> · 2 param) | `src/linalg/solve.cpp:647` | 12 | `/**` Junta fatos Nonzero de numeradores simbólicos em uma condição única. |
| `symmath::mat04_lu_proven` (bool · 3 param) | `src/linalg/solve.cpp:928` | 13 | `/**` Prova que L·U == A entrada a entrada como função racional. |
| `symmath::mat04_nullspace` (std::optional<std::vector<Vector>> · 2 param) | `src/linalg/solve.cpp:819` | 19 | `/**` Monta a base do núcleo a partir das colunas livres da RREF. |
| `symmath::mat04_particular` (std::optional<Vector> · 2 param) | `src/linalg/solve.cpp:805` | 9 | `/**` Lê a solução particular da RREF (pivôs com valor, livres zero). |
| `symmath::mat04_publish_lu` (std::optional<LUFactors> · 5 param) | `src/linalg/solve.cpp:946` | 19 | `/**` Publica LUFactors com condições e prova L·U == A. |
| `symmath::mat04_render_lu` (bool · 5 param) | `src/linalg/solve.cpp:910` | 13 | `/**` Renderiza todas as linhas de L e U. |
| `symmath::mat04_render_lu_row` (bool · 6 param) | `src/linalg/solve.cpp:893` | 12 | `/**` Renderiza uma linha de L e U. |
| `symmath::matmul` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:286` | 16 | ↪ doc na declaração (header) |
| `symmath::matrix_add` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:425` | 6 | ↪ doc na declaração (header) |
| `symmath::matrix_negate` (Result<Matrix> · 1 param) | `src/linalg/matrix.cpp:450` | 7 | ↪ doc na declaração (header) |
| `symmath::matrix_power` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:344` | 33 | ↪ doc na declaração (header) |
| `symmath::matrix_scale` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:441` | 8 | ↪ doc na declaração (header) |
| `symmath::matrix_status_name` (const char* · 1 param) | `src/linalg/solve.cpp:1242` | 9 | ↪ doc na declaração (header) |
| `symmath::matrix_sub` (Result<Matrix> · 2 param) | `src/linalg/matrix.cpp:432` | 8 | ↪ doc na declaração (header) |
| `symmath::matvec` (Result<Vector> · 2 param) | `src/linalg/matrix.cpp:303` | 17 | ↪ doc na declaração (header) |
| `symmath::minor` (Result<Matrix> · 3 param) | `src/linalg/solve.cpp:1333` | 16 | ↪ doc na declaração (header) |
| `symmath::mono_exponent` (int · 2 param) | `src/linalg/eigen.cpp:198` | 6 | `/**` Devolve o expoente de um átomo em um monômio. |
| `symmath::mono_merge` (MonoKey · 2 param) | `src/linalg/eigen.cpp:226` | 20 | `/**` Multiplica dois monômios ordenados. |
| `symmath::mono_without` (MonoKey · 3 param) | `src/linalg/eigen.cpp:210` | 11 | `/**` Remove até amount do expoente de um átomo em um monômio. |
| `symmath::negate_entry` (Expression · 1 param) | `src/linalg/matrix.cpp:404` | 5 | `/**` Negra uma entrada (racional exato ou −entry). |
| `symmath::norm` (Result<Expression> · 1 param) | `src/linalg/vector_geometry.cpp:361` | 13 | ↪ doc na declaração (header) |
| `symmath::norm_sq` (Result<Expression> · 1 param) | `src/linalg/vector_geometry.cpp:355` | 5 | ↪ doc na declaração (header) |
| `symmath::nullspace` (Result<std::vector<Vector>> · 1 param) | `src/linalg/solve.cpp:1406` | 20 | ↪ doc na declaração (header) |
| `symmath::pair_for` (Eigenpair · 3 param) | `src/linalg/eigen.cpp:103` | 8 | `/**` Monta um Eigenpair a partir de valor, multiplicidade e base. |
| `symmath::parametric_charpoly` (Expression · 2 param) | `src/linalg/eigen.cpp:508` | 6 | `/**` Monta x² − tr(x) + det(x) de uma matriz 2×2 paramétrica. |
| `symmath::parametric_diagonal` (std::optional<EigenResult> · 1 param) | `src/linalg/eigen.cpp:455` | 16 | `/**` Calcula os pares de uma matriz diagonal 2×2 paramétrica. |
| `symmath::parametric_fallback` (EigenResult · 1 param) | `src/linalg/eigen.cpp:572` | 12 | `/**` Tenta os caminhos paramétricos 1×1/2×2 (diagonal, triangular, geral). |
| `symmath::parametric_general` (std::optional<EigenResult> · 1 param) | `src/linalg/eigen.cpp:533` | 19 | `/**` Calcula os pares de uma matriz 2×2 paramétrica pelo polinômio característico. |
| `symmath::parametric_inverse` (std::optional<InverseResult> · 1 param) | `src/linalg/solve.cpp:484` | 22 | `/**` Inverte uma matriz paramétrica (Rational\|Symbol, ordem <= 3) sob condição det ≠ 0. |
| `symmath::parametric_linear_system` (std::optional<LinearSolution> · 2 param) | `src/linalg/solve.cpp:1023` | 27 | `/**` Resolve um sistema quadrado paramétrico por Cramer ou veredito degenerado. |
| `symmath::parametric_lu_factor` (std::optional<LUFactors> · 1 param) | `src/linalg/solve.cpp:1000` | 17 | `/**` Fatora uma matriz paramétrica por Doolittle sem permutação. |
| `symmath::parametric_one_by_one` (std::optional<EigenResult> · 1 param) | `src/linalg/eigen.cpp:557` | 10 | `/**` Calcula o único par de uma matriz 1×1 paramétrica. |
| `symmath::parametric_row_reduce` (std::optional<RowReduceResult> · 1 param) | `src/linalg/solve.cpp:698` | 10 | `/**` Reduz uma matriz paramétrica à RREF sob condições de pivô. |
| `symmath::parametric_triangular` (std::optional<EigenResult> · 1 param) | `src/linalg/eigen.cpp:476` | 27 | `/**` Calcula os pares de uma matriz triangular 2×2 paramétrica. |
| `symmath::parse_entry` (bool · 3 param) | `src/linalg/linear_programming.cpp:128` | 6 | `/**` Canonicaliza uma entrada como CanonPoly. |
| `symmath::parse_program` (std::optional<ParsedProgram> · 1 param) | `src/linalg/linear_programming.cpp:161` | 29 | `/**` Parseia um programa em matriz/rhs/custos racionais e polinômios de custo. |
| `symmath::permanent` (Result<Expression> · 1 param) | `src/linalg/solve.cpp:1381` | 24 | ↪ doc na declaração (header) |
| `symmath::phase_one_feasible_point` (FeasibleSolution · 1 param) | `src/linalg/linear_programming.cpp:520` | 17 | `/**` Encontra um ponto viável por fase 1 com custo zero. |
| `symmath::plan_and_cost` (void · 4 param) | `src/linalg/linear_programming.cpp:264` | 17 | `/**` Planeja as colunas expandidas (shift/split) e o custo expandido. |
| `symmath::project_onto` (ProjectionResult · 3 param) | `src/linalg/vector_geometry.cpp:396` | 27 | ⚠️ **sem doc** |
| `symmath::proven_candidate` (std::optional<Vector> · 2 param) | `src/linalg/eigen.cpp:519` | 9 | `/**` Constrói e verifica um candidato a autovetor no caso geral 2×2. |
| `symmath::rank` (Result<long long> · 2 param) | `src/linalg/solve.cpp:1326` | 6 | ⚠️ **sem doc** |
| `symmath::rat_neg` (Rational · 1 param) | `src/linalg/vector_geometry.cpp:188` | 1 | `/**` Troca o sinal de um racional. |
| `symmath::rational_inverse` (InverseResult · 1 param) | `src/linalg/solve.cpp:311` | 20 | `/**` Inverte uma matriz racional por Gauss-Jordan sobre [A\|I]. |
| `symmath::rational_list` (Expression · 1 param) | `src/linalg/solve.cpp:28` | 5 | `/**` Converte uma lista de racionais em Expression para um TraceStep (diagnóstico). |
| `symmath::rational_of_entry` (std::optional<Rational> · 2 param) | `src/linalg/linear_programming.cpp:149` | 6 | `/**` Lê uma entrada que precisa ser racional constante. |
| `symmath::rational_tree_value` (std::optional<Rational> · 1 param) | `src/linalg/vector_geometry.cpp:26` | 157 | `/**` Avalia uma árvore puramente racional (soma, produto, Pow inteira ou raiz perfeita) como racional exato. |
| `symmath::read_matrix_node` (std::optional<Matrix> · 1 param) | `src/linalg/matrix.cpp:243` | 23 | `/**` Lê um nó LinearAlgebra::Matrix verificando que cada operando é um List. |
| `symmath::reconstruct` (detail::RatVec · 2 param) | `src/linalg/linear_programming.cpp:343` | 11 | `/**` Reconstrói o vetor original x a partir de valores expandidos. |
| `symmath::reduce_modulo_square` (bool · 3 param) | `src/linalg/eigen.cpp:360` | 11 | `/**` Reduz um polinômio módulo (s² − disc), substituindo s² por disc no maior expoente. |
| `symmath::require_dimensions` (bool · 2 param) | `src/linalg/matrix.cpp:60` | 1 | `/**` Indica se ambas as dimensões são positivas. |
| `symmath::require_same_shape` (bool · 2 param) | `src/linalg/matrix.cpp:384` | 3 | `/**` Indica se duas matrizes têm a mesma forma (rows e cols). |
| `symmath::require_square` (bool · 1 param) | `src/linalg/solve.cpp:43` | 3 | `/**` Indica se a matriz é quadrada. |
| `symmath::require_square_dim` (bool · 2 param) | `src/linalg/vector_geometry.cpp:335` | 3 | `/**` Indica se ambos os vetores são não vazios e de mesmo tamanho. |
| `symmath::residual_artificials` (Rational · 1 param) | `src/linalg/linear_programming.cpp:375` | 7 | `/**` Soma as artificiais básicas restantes na base final da fase 1. |
| `symmath::residual_proven_zero` (bool · 2 param) | `src/linalg/eigen.cpp:376` | 7 | `/**` Testa se um resíduo é zero como função, direto ou módulo s² = disc. |
| `symmath::resolve_bounds` (std::optional<BoundSet> · 3 param) | `src/linalg/linear_programming.cpp:203` | 28 | `/**` Resolve os limites por variável aplicando o default de assume_nonnegative. |
| `symmath::resource_limited` (EigenResult · 0 param) | `src/linalg/eigen.cpp:622` | 5 | `/**` Cria um EigenResult de limite de recurso. |
| `symmath::row_dot` (Expression · 3 param) | `src/linalg/eigen.cpp:389` | 9 | `/**` Calcula o produto interno da linha 0-based com um vetor. |
| `symmath::row_reduce` (RowReduceResult · 2 param) | `src/linalg/solve.cpp:1167` | 12 | ⚠️ **sem doc** |
| `symmath::rowspace` (Result<std::vector<Vector>> · 1 param) | `src/linalg/solve.cpp:1440` | 14 | ↪ doc na declaração (header) |
| `symmath::shc097_binder_collides` (bool · 2 param) | `src/linalg/eigen.cpp:1067` | 20 | `/**` Testa se algum símbolo da matriz tem o mesmo nome de texto que a variável. |
| `symmath::signed_unit` (Rational · 1 param) | `src/linalg/linear_programming.cpp:90` | 3 | `/**` Devolve a unidade com sinal conforme sign. |
| `symmath::sld05_clear_row` (bool · 4 param) | `src/linalg/solve.cpp:561` | 13 | `/**` Zera a coluna-pivô da linha-alvo usando a linha-pivô normalizada. |
| `symmath::sld05_conditions` (std::optional<Expression> · 1 param) | `src/linalg/solve.cpp:664` | 3 | `/**` Coleta as condições Nonzero dos numeradores de pivô. |
| `symmath::sld05_cramer` (std::optional<Vector> · 3 param) | `src/linalg/solve.cpp:727` | 14 | `/**` Calcula a solução por Cramer (det com coluna trocada por b dividido por det(A)). |
| `symmath::sld05_pivot_step` (bool · 3 param) | `src/linalg/solve.cpp:580` | 15 | `/**` Normaliza a linha-pivô e limpa a coluna nas demais linhas. |
| `symmath::sld05_publish` (std::optional<RowReduceResult> · 1 param) | `src/linalg/solve.cpp:672` | 21 | `/**` Publica um RowReduceResult a partir da RREF paramétrica. |
| `symmath::sld05_render_form` (std::optional<Expression> · 2 param) | `src/linalg/solve.cpp:621` | 8 | `/**` Renderiza uma forma racional como Expression. |
| `symmath::sld05_rref` (std::optional<ParametricRref> · 1 param) | `src/linalg/solve.cpp:600` | 16 | `/**` Executa Gauss-Jordan sobre formas racionais até a RREF. |
| `symmath::sld05_sides` (std::optional<std::vector<CanonPoly>> · 2 param) | `src/linalg/solve.cpp:713` | 9 | `/**` Canonicaliza o lado direito como polinômios. |
| `symmath::sld05_solution_proven` (bool · 4 param) | `src/linalg/solve.cpp:746` | 12 | `/**` Prova que A·x − b == 0 entrada a entrada como função racional. |
| `symmath::sld05_symbolic_rows` (std::optional<std::vector<SymRow>> · 2 param) | `src/linalg/solve.cpp:539` | 15 | `/**` Converte as linhas da matriz em formas CanonRatForm. |
| `symmath::solve_expanded` (LpResult · 1 param) | `src/linalg/linear_programming.cpp:424` | 19 | `/**` Resolve um programa expandido por simplex em duas fases. |
| `symmath::solve_parametric` (LpResult · 3 param) | `src/linalg/linear_programming.cpp:552` | 36 | `/**` Resolve custo simbólico certificado constante no conjunto viável. |
| `symmath::solve_without_rows` (LpResult · 1 param) | `src/linalg/linear_programming.cpp:407` | 11 | `/**` Resolve um programa expandido sem restrições. |
| `symmath::sound_parametric_key` (bool · 1 param) | `src/linalg/linear_programming.cpp:543` | 3 | `/**` Testa se uma chave de monômio é sonora para o ramo paramétrico. |
| `symmath::square_proof` (std::optional<SquareProof> · 1 param) | `src/linalg/eigen.cpp:305` | 14 | `/**` Prepara uma prova modular para autovalor com radical. |
| `symmath::swap_rows` (void · 4 param) | `src/linalg/solve.cpp:93` | 5 | `/**` Troca duas linhas e a permutação correspondente. |
| `symmath::symbolic_charpoly` (std::optional<Expression> · 2 param) | `src/linalg/eigen.cpp:1044` | 17 | `/**` Calcula det(tI − A) simbólico via determinant() como dono único. |
| `symmath::symbolic_determinant` (std::optional<Expression> · 1 param) | `src/linalg/solve.cpp:1271` | 19 | `/**` Calcula o determinante simbólico por cofatores sobre CanonPoly. |
| `symmath::to_expression` (Expression · 1 param) | `src/linalg/matrix.cpp:216` | 16 | ↪ doc na declaração (header) |
| `symmath::top_square_term` (std::optional<std::pair<MonoKey, Rational>> · 2 param) | `src/linalg/eigen.cpp:324` | 13 | `/**` Encontra o termo de maior expoente >= 2 em um átomo. |
| `symmath::trace` (Result<Expression> · 1 param) | `src/linalg/matrix.cpp:333` | 10 | ↪ doc na declaração (header) |
| `symmath::trivial_no_constraints` (LpResult · 1 param) | `src/linalg/linear_programming.cpp:99` | 10 | `/**` Resolve o caso sem restrições a partir dos custos expandidos. |
| `symmath::try_matrix` (std::optional<Matrix> · 1 param) | `src/linalg/matrix.cpp:282` | 3 | ↪ doc na declaração (header) |
| `symmath::try_matrix_report` (MatrixReadReport · 1 param) | `src/linalg/matrix.cpp:269` | 12 | ↪ doc na declaração (header) |
| `symmath::two_by_two_pairs` (std::vector<Eigenpair> · 1 param) | `src/linalg/eigen.cpp:127` | 14 | `/**` Computa os pares autovalor/base para matriz racional 2×2. |
| `symmath::unbounded_result` (LpResult · 0 param) | `src/linalg/linear_programming.cpp:396` | 6 | `/**` Cria um LpResult de status Unbounded. |
| `symmath::unique_solution` (LinearSolution · 1 param) | `src/linalg/solve.cpp:79` | 8 | `/**` Monta um LinearSolution único de sistema quadrado não singular. |
| `symmath::unsupported` (EigenResult · 0 param) | `src/linalg/eigen.cpp:43` | 5 | `/**` Cria um EigenResult de recusa NotSupported (ausência honesta). |
| `symmath::unsupported` (LpResult · 1 param) | `src/linalg/linear_programming.cpp:78` | 7 | `/**` Cria um LpResult de recusa NotSupported (ausência honesta). |
| `symmath::upper_triangle_of` (RatGrid · 1 param) | `src/linalg/solve.cpp:161` | 7 | `/**` Extrai a matriz U de uma matriz fatorada. |
| `symmath::vector_add` (Result<Vector> · 2 param) | `src/linalg/vector_geometry.cpp:424` | 11 | ↪ doc na declaração (header) |
| `symmath::vector_proven` (bool · 4 param) | `src/linalg/eigen.cpp:403` | 9 | `/**` Verifica Av = λv linha a linha. |
| `symmath::vector_sub` (Result<Vector> · 2 param) | `src/linalg/vector_geometry.cpp:436` | 11 | ↪ doc na declaração (header) |
| `symmath::verified_vector` (std::optional<Vector> · 3 param) | `src/linalg/eigen.cpp:417` | 6 | `/**` Devolve um candidato a autovetor somente após prová-lo. |
| `symmath::verify_pair` (std::optional<Eigenpair> · 2 param) | `src/linalg/eigen.cpp:428` | 7 | `/**` Verifica cada vetor da base de um par. |
| `symmath::zero_kind_name` (const char* · 1 param) | `src/linalg/solve.cpp:1053` | 8 | ↪ doc na declaração (header) |
