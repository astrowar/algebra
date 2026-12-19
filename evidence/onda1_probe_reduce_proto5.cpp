// onda1-lib PROTO5 item2: reduce ESTRUTURAL v3 — por termo: fatores Pow de expoente inteiro
// NEGATIVO viram bases (denominadores); o restante vira fragmento CanonPoly (nested Add/Mul
// expandem via canon). N = soma fragmentos * prod bases^(E-e); D = prod bases^E.
#include <cstdio>
#include <functional>
#include "symmath/calculus/vector_ops.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "internal/poly_canon.hpp"
using namespace symmath;

static std::string txt(const Expression& e) {
  if (e.is_null()) return "<null>";
  std::size_t n = format_into(e, nullptr, 0);
  std::string b(n + 1, '\0');
  format_into(e, b.data(), b.size());
  b.resize(n);
  return b;
}

struct TermParse {
  bool ok = true;
  std::vector<Expression> frag_parts;                 // fatores do fragmento (produto)
  std::vector<std::pair<Expression, long long>> dens; // (base, expoente NEGATIVO)
};

// Caminha os FATORES de um produto: Pow(b,k) inteiro negativo -> denominador; senão fragmento.
static void parse_factors(const Expression& node, TermParse& out) {
  if (!out.ok) return;
  if (node.type() == NodeType::Add) {
    // soma DENTRO de produto:整体 vai para o fragmento (canon expande depois)
    out.frag_parts.push_back(node);
    return;
  }
  if (node.type() == NodeType::Mul) {
    for (const Expression& f : node.args()) parse_factors(f, out);
    return;
  }
  if (node.type() == NodeType::Pow) {
    const auto args = node.args();
    if (args.size() != 2) { out.ok = false; return; }
    const auto k = args[1].try_rational();
    if (!k || !k->is_integer() || !k->numerator().fits_long_long()) { out.ok = false; return; }
    const long long kk = k->numerator().to_long_long();
    if (kk < -64 || kk > 64) { out.ok = false; return; }
    if (kk < 0) out.dens.emplace_back(args[0], kk);
    else out.frag_parts.push_back(node);
    return;
  }
  out.frag_parts.push_back(node);
}

static CanonPoly poly_one() {
  CanonPoly one;
  one.emplace(MonoKey{}, Rational(1));
  return one;
}

int main() {
  auto x = symbol("x"); auto y = symbol("y");
  Expression num = make_mul({x, y, make_add({make_pow(x, number(2)), make_mul({number(-1), make_pow(y, number(2))})})});
  Expression den = make_add({make_pow(x, number(2)), make_pow(y, number(2))});
  Expression g = make_mul({num, make_pow(den, number(-1))});
  HessianResult r = hessian(g, std::vector<DiffVar>{diff_var(x), diff_var(y)});
  printf("certainty=%s\n", hessian_certainty_name(r.certainty));
  for (long long i = 1; i <= r.hessian.rows(); ++i)
    for (long long j = 1; j <= r.hessian.cols(); ++j) {
      Expression c = r.hessian.at(i, j);
      CanonBudget rbudget{4096};
      CanonAtoms atoms;
      if (!canon_rational_form(c, Assumptions{}, rbudget, &atoms)) {
        printf("H[%lld][%lld]: registry ausente\n", i, j); continue;
      }
      // Distribuir produto-sobre-soma ate folhas puras de PRODUTO (+ � assoc./comm.; a
      // distribuicao e algebraicamente exata; cota de folhas protege o orcamento da onda 1).
      std::vector<Expression> terms;
      bool too_big = false;
      {
        std::function<std::vector<Expression>(const Expression&)> spread =
            [&](const Expression& node) -> std::vector<Expression> {
          if (node.type() == NodeType::Add) {
            std::vector<Expression> acc;
            for (const Expression& t : node.args()) {
              auto part = spread(t);
              for (auto& q : part) acc.push_back(q);
              if (acc.size() > 64) { too_big = true; return acc; }
            }
            return acc;
          }
          if (node.type() == NodeType::Mul) {
            std::vector<Expression> acc{Expression()};   // marcador neutro: lista vazia = 1
            acc.clear();
            acc.push_back(make_mul({}));                 // placeholder identitario (mul vazio=1?)
            // identidade: usamos Rational 1 direto
            acc.assign({number(1)});
            for (const Expression& f : node.args()) {
              auto factors = spread(f);
              std::vector<Expression> next;
              for (const Expression& r : acc)
                for (const Expression& q : factors) {
                  next.push_back(make_mul({r, q}));
                  if (next.size() > 64) { too_big = true; return next; }
                }
              acc = next;
            }
            return acc;
          }
          return {node};
        };
        terms = spread(c);
      }
      if (too_big || terms.empty()) { printf("H[%lld][%lld]: distribuicao fora da dobra\n", i, j); continue; }
      std::vector<const Expression*> parsed_terms;
      for (const Expression& t : terms) parsed_terms.push_back(&t);
      std::vector<TermParse> parsed;
      bool pok = true;
      for (const Expression* t : parsed_terms) {
        TermParse tp;
        parse_factors(*t, tp);
        if (!tp.ok || tp.dens.empty()) { /* termo sem denominador: frag puro */ }
        parsed.push_back(tp);
        pok = pok && tp.ok;
      }
      if (!pok) { printf("H[%lld][%lld]: parse ausencia\n", i, j); continue; }
      // bases globais com E = max expoente
      std::vector<Expression> bases;
      std::vector<long long> emax;
      for (const TermParse& tp : parsed)
        for (const auto& pr : tp.dens) {
          bool seen = false;
          for (std::size_t k = 0; k < bases.size(); ++k)
            if (bases[k] == pr.first) { emax[k] = std::max(emax[k], -pr.second); seen = true; break; }
          if (!seen) {
            if (bases.size() >= 8) { pok = false; break; }
            bases.push_back(pr.first); emax.push_back(-pr.second);
          }
        }
      if (!pok) { printf("H[%lld][%lld]: bases>8\n", i, j); continue; }
      CanonBudget budget{16384};
      std::vector<std::vector<CanonPoly>> bpow(bases.size());
      pok = true;
      for (std::size_t k = 0; pok && k < bases.size(); ++k) {
        CanonBudget bb{4096};
        auto pb = canon_polynomial(bases[k], Assumptions{}, bb);
        if (!pb) { pok = false; break; }
        bpow[k].push_back(poly_one());
        for (long long e = 1; e <= emax[k]; ++e) {
          auto next = canon_poly_mul(bpow[k].back(), *pb, budget);
          if (!next) { pok = false; break; }
          bpow[k].push_back(*next);
        }
      }
      if (!pok) { printf("H[%lld][%lld]: canon base ausente\n", i, j); continue; }
      CanonPoly N;
      for (const TermParse& tp : parsed) {
        // fragmento: produto dos frag_parts via canon_polynomial de cada e multiplicacao canon
        CanonPoly frag = poly_one();
        for (const Expression& part : tp.frag_parts) {
          CanonBudget ab{4096};
          auto pa = canon_polynomial(part, Assumptions{}, ab);
          if (!pa) { printf("H[%lld][%lld]: frag NAO-canon [%s]\n", i, j, txt(part).substr(0,160).c_str()); continue; }
          auto prod = canon_poly_mul(frag, *pa, budget);
          if (prod) frag = *prod;
        }
        // fatores de base: E_j - e_ij
        for (std::size_t k = 0; k < bases.size(); ++k) {
          long long have = 0;
          for (const auto& pr : tp.dens)
            if (bases[k] == pr.first) have = std::max(have, -pr.second);
          long long need = emax[k] - have;
          if (need > 0) {
            auto prod = canon_poly_mul(frag, bpow[k][static_cast<std::size_t>(need)], budget);
            if (prod) frag = *prod;
          }
        }
        N = N.empty() ? frag : canon_poly_add(N, frag);
      }
      CanonPoly D = poly_one();
      for (std::size_t k = 0; k < bases.size(); ++k) {
        auto prod = canon_poly_mul(D, bpow[k][static_cast<std::size_t>(emax[k])], budget);
        if (prod) D = *prod;
      }
      auto nn = canon_render(N, atoms, CanonRenderOrder::DegreeDesc);
      auto dd = canon_render(D, atoms, CanonRenderOrder::DegreeDesc);
      if (!nn || !dd) { printf("H[%lld][%lld]: render ausente\n", i, j); continue; }
      Expression whole = D.size() == 1 && D.begin()->first.empty()
                           ? *nn
                           : make_mul({*nn, make_pow(*dd, number(-1))});
      CanonBudget eb{65536};
      bool ok = canon_rat_functions_equal(whole, c, Assumptions{}, eb);
      std::string s = txt(whole);
      printf("H[%lld][%lld]: certificado=%d TAMANHO=%zu B\n   %s\n", i, j, (int)ok, s.size(), s.c_str());
    }
  return 0;
}