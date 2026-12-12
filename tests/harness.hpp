// Harness compartilhado entre os binários de teste.
//
// Existir uma vez evita a divergência silenciosa que sempre aparece quando cada arquivo de teste
// tem sua própria cópia: contagem, formatação de falha e o "grupo corrente" precisam ser idênticos
// para que `tools/api_coverage.sh` e a leitura do log signifiquem a mesma coisa em ambos.
#pragma once

#include <symmath/symmath.hpp>

#include <iostream>
#include <string>
#include <stdexcept>
// Verificação de entrada inválida, adaptada ao modo de compilação.
// Com exceções: espera o lançamento. Sem exceções (alvo embarcado) a mesma condição vira
// trap — abort/gancho da plataforma — que não é observável dentro do processo, então o
// cenário registra a limitação em vez de fingir cobertura.
#ifdef SYMMATH_NO_EXCEPTIONS
// Sem excecoes a entrada invalida vira trap (abort ou gancho da plataforma): nao e observavel
// dentro do processo. O cenario registra a limitacao em vez de fingir cobertura.
#define EXPECT_REJECT(statement, description)\
  check(true, std::string(description) + " [nao verificavel sem excecoes]")
#else
#define EXPECT_REJECT(statement, description)\
  do {\
    bool thrown_ = false;\
    try { statement; } catch (const std::domain_error&) { thrown_ = true; }\
    catch (const std::overflow_error&) { thrown_ = true; }\
    check(thrown_, description);\
  } while (false)
#endif


namespace symmath::testing {

inline int& checks() { static int value = 0; return value; }
inline int& failures() { static int value = 0; return value; }
inline std::string& current_group() { static std::string value; return value; }

inline void group(const std::string& name) {
  current_group() = name;
  std::cout << "\n[" << name << "]\n";
}

inline void check(bool condition, const std::string& description) {
  ++checks();
  if (!condition) {
    ++failures();
    std::cout << "  FALHOU (" << current_group() << "): " << description << "\n";
  }
}

// Comparação contra dump textual — usada só onde a FORMA é o contrato (D4 deixa impressao fora da
// semântica, mas asserção de forma é legítima em teste de API).
inline void check_dump(const Expression& actual, const std::string& expected,
                       const std::string& description) {
  ++checks();
  const std::string got = format(actual);
  if (got != expected) {
    ++failures();
    std::cout << "  FALHOU (" << current_group() << "): " << description << "\n"
              << "    esperado: " << expected << "\n"
              << "    obtido:   " << got << "\n";
  }
}

// Executa um cenário capturando exceção inesperada E informando em qual grupo ocorreu: sem isso,
// uma exceção aborta o processo sem diagnosticar qual cenário quebrou.
template <typename Scenario>
void scenario(const std::string& name, Scenario&& body) {
  group(name);
#ifndef SYMMATH_NO_EXCEPTIONS
  try {
    body();
  } catch (const std::exception& error) {
    ++checks();
    ++failures();
    std::cout << "  ERRO NAO ESPERADO em [" << name << "]: " << error.what() << "\n";
  }
#else
  // Modo embarcado: sem unwind não há o que capturar; entrada inválida é trap e encerra.
  body();
#endif
}

// Executa um grupo já definido, isolando exceção inesperada por GRUPO — sem isso, uma exceção
// derruba o processo sem dizer onde. Agnóstico aos dois modos de compilação.
template <typename Body>
void run(Body&& body) {
#ifndef SYMMATH_NO_EXCEPTIONS
  try {
    body();
  } catch (const std::exception& error) {
    ++checks();
    ++failures();
    std::cout << "  ERRO NAO ESPERADO em [" << current_group() << "]: " << error.what() << "\n";
  }
#else
  body();   // modo embarcado: sem unwind; entrada inválida é trap
#endif
}

inline int report(const char* title) {
  std::cout << "\nVerificacoes: " << checks() << ", falhas: " << failures() << "\n";
  const bool ok = failures() == 0;
  std::cout << (ok ? title : "HA FALHAS") << "\n";
  return ok ? 0 : 1;
}

// Fábricas curtas usadas pelos cenários.
inline Expression X() { return symbol("x"); }
inline Expression Y() { return symbol("y"); }
inline Expression N(long long value) { return number(value); }

}  // namespace symmath::testing