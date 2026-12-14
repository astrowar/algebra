// Harness compartilhado entre os binários de teste.
//
// Existir uma vez evita a divergência silenciosa que sempre aparece quando cada arquivo de teste
// tem sua própria cópia: contagem, formatação de falha e o "grupo corrente" precisam ser idênticos
// para que `tools/api_coverage.sh` e a leitura do log signifiquem a mesma coisa em ambos.
#pragma once

#include <symmath/symmath.hpp>

#include <iostream>
#include <string>
#include <vector>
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

// Tolerâncias canônicas da casa — ÚNICO lugar onde os números moram
// (tests/CONVENTIONS.md §M2). Inteiros/racionais comparam por igualdade estrutural EXATA,
// sem epsilon. Tolerância mais estrita que estas exige constexpr nomeado + justificativa.
inline constexpr double tol_decimal = 1e-10;   // decimais/trig vs stdlib do host
inline constexpr double tol_numeric = 1e-7;    // derivada/integral numéricas
inline constexpr double tol_complex = 1e-6;    // componentes complexos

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

// --- Registro de suítes consolidadas ---------------------------------------------
// Cada arquivo de teste registra UMA suíte (nome estável = id histórico do binário antigo,
// família = rótulo usado pelo ctest para agrupar invocações do mesmo executável). O driver
// genérico `suite_main` seleciona por argv: sem argumentos roda tudo; com argumentos roda as
// suítes cujo NOME ou FAMÍLIA casa com algum argumento (prefixo não é aplicado — correspondência
// exata). Assim poucos executáveis atendem a todos os grupos do ctest mantendo o paralelismo.
struct SuiteEntry {
  std::string name;
  std::string family;
  int (*run)();
};

inline std::vector<SuiteEntry>& registry() { static std::vector<SuiteEntry> entries; return entries; }

inline bool register_suite(std::string name, std::string family, int (*fn)()) {
  registry().push_back({std::move(name), std::move(family), fn});
  return true;
}

inline bool suite_selected(const SuiteEntry& entry, const std::vector<std::string>& filters) {
  if (filters.empty()) return true;
  for (const std::string& filter : filters)
    if (entry.name == filter || entry.family == filter) return true;
  return false;
}

inline int suite_main(int argc, char** argv) {
  std::vector<std::string> filters;
  for (int i = 1; i < argc; ++i) filters.emplace_back(argv[i]);
  std::size_t ran = 0;
  for (const SuiteEntry& entry : registry()) {
    if (!suite_selected(entry, filters)) continue;
    ++ran;
#ifndef SYMMATH_NO_EXCEPTIONS
    try {
      entry.run();
    } catch (const std::exception& error) {
      ++checks();
      ++failures();
      std::cout << "  ERRO NAO ESPERADO em [" << entry.name << "]: " << error.what() << "\n";
    }
#else
    entry.run();   // modo embarcado: sem unwind; entrada inválida é trap
#endif
  }
  if (ran == 0) {
    std::cout << "NENHUMA suíte corresponde ao filtro" << std::endl;
    return 2;
  }
  std::cout << "\nsuite_resumo: suites=" << ran << " verificacoes=" << checks()
            << " falhas=" << failures() << "\n";
  return failures() == 0 ? 0 : 1;
}

// Declara a função da suíte (definida no mesmo TU) e a registra em tempo de inicialização.
// Uso no fim de cada arquivo de teste:
//   SYM_MATH_REGISTER("core_context", "core", symmath_suite_core_context)
#define SYM_MATH_REGISTER(name, family, fn)                                       \
  static const bool symmath_registered_##fn =                                     \
    ::symmath::testing::register_suite(name, family, fn);

// Fábricas curtas usadas pelos cenários.
inline Expression X() { return symbol("x"); }
inline Expression Y() { return symbol("y"); }
inline Expression N(long long value) { return number(value); }

}  // namespace symmath::testing
