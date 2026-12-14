// Utilidades compartilhadas do tour da superfície pública SymMath — usadas pelo monólito
// examples/api_tour.cpp e pelos tours por família (examples/tour/tour_family_main.cpp).
#ifndef SYMMATH_EXAMPLES_TOUR_OUT_HPP
#define SYMMATH_EXAMPLES_TOUR_OUT_HPP

#include <symmath/symmath.hpp>

// Saída por stdout puro (cstdio): SEM iostream/locale nem operator<< — é o que mantém o tour
// dentro do orçamento de flash do perfil embarcado (medição em docs/size_ledger.md §exemplos).
// Bytes da saída IDÊNTICOS aos antigos std::cout: todo caractere vinha de operator<< sobre
// std::string/const char*/numerais; aqui os mesmos fragmentos são concatenados e gravados.
#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

const Expression x = symbol("x");
const Expression y = symbol("y");

void out(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }
void section(const char* title) { out(std::string("\n== ") + title + "\n"); }
void say(const std::string& line) { out(line + "\n"); }

// Rational não tem format(); numerator/denominator é a impressão canônica estável.
std::string rat(const Rational& value) {
  return std::string(value.numerator().to_decimal()) + "/" +
         std::string(value.denominator().to_decimal());
}

std::string yes_no(bool value) { return value ? "sim" : "nao"; }

}  // namespace

#endif  // SYMMATH_EXAMPLES_TOUR_OUT_HPP
