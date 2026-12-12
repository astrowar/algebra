// Enderecamento de niveis — ESQUELETO (valor tipado, sem strings).
//
// Concentra a especificacao de "onde aplicar" usada por Map, Apply, replace_all,
// transform e rewrite. Antes cada modulo tinha sua propria nocao de nivel; agora ha
// um unico valor compartilhado, imutavel e comparavel estruturalmente.
#pragma once

namespace symmath {

struct LevelSpec {
  // -1 representa "todos os niveis" (Infinity do Wolfram).
  long long depth = -1;
  bool include_self = false;  // nivel 0 (o proprio no)
};

// Fabricas explicitas: deixam a intencao legivel na chamada.
inline LevelSpec every_level() { return LevelSpec{-1, false}; }
inline LevelSpec including_root() { return LevelSpec{-1, true}; }
inline LevelSpec at_depth(long long depth) { return LevelSpec{depth, depth == 0}; }
inline LevelSpec first_level() { return LevelSpec{1, false}; }  // padrao de Map

bool level_spec_equal(const LevelSpec& left, const LevelSpec& right);

}  // namespace symmath
