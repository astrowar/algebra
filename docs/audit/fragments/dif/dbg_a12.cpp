#include "symmath/symmath.hpp"
#include <cstdio>
using namespace symmath;
int main(){
  auto x=symbol("x");
  Expression hx=custom_function(Identifier{"h"},{x});
  Pattern p; p.kind=PatternKind::Any; p.parts={variable(Identifier{"t"})};
  RewriteTable t=RewriteTable{}.with_rule(Identifier{"h"},
    rule_delayed(1u, p, [](const MatchResult& m){return m.bound(Identifier{"t"})+number(1);}));
  RewriteOutcome o=rewrite(hx,t);
  std::printf("default: failed=%d iters=%lld expr=%s\n",(int)o.failed(),o.iterations,o.expression.is_null()?"null":format(o.expression).c_str());
  auto d=differentiate(hx,x,t);
  std::printf("diff(default-table) null=%d %s\n",(int)d.is_null(), d.is_null()?"":format(d).c_str());
  return 0;
}
