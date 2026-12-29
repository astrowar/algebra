// Instanciação única de vector<vector<Expression>> (copy-ctor e demais
// membros): referenciado por eigen.cpp/vector_ops.cpp/solve.cpp, mas com
// -Os/-Oz o GCC não o emite em nenhum TU (o link Xtensa falha). TU
// dedicada, sem código próprio — a definição fica aqui.
#include "symmath/core/expression.hpp"

#include <vector>

template class std::vector<std::vector<symmath::Expression>>;
