// probe_extra.cpp — classe ÚNICA do CPL-10: recíprocos com denominadores NÃO-polinomiais
// (split_rat não-parseáveis) onde a rota racional geral é estruturalmente cega.
#include "symmath/symmath.hpp"
#include <cstdio>
#include <string>
using namespace symmath;
namespace {
std::string ser(const Expression& e) {
  if (e.is_null()) return "null";
  auto qa=[&](const std::string t){std::string o="[\""+t+"\"";for(const Expression&a:e.args())o+=","+ser(a);return o+"]";};
  switch(e.type()){
    case NodeType::Rational:{const Rational r=e.rational_value();return "[\"rat\","+r.numerator().to_decimal()+","+r.denominator().to_decimal()+"]";}
    case NodeType::Symbol: return "[\"sym\",\""+std::string(e.symbol_identity().text())+"\"]";
    case NodeType::Add: return qa("add"); case NodeType::Mul: return qa("mul"); case NodeType::Pow: return qa("pow");
    case NodeType::Fn:{const char* n="fn";switch(e.fn_kind()){case FnKind::Sin:n="sin";break;case FnKind::Tan:n="tan";break;case FnKind::Exp:n="exp";break;default:break;}return qa(n);}
    default: return "[\"other\"]";
  }
}
Expression X(){return symbol("x");}
Expression inv(const Expression& e){return pow(e,number(-1));}
void lim(const char* id,const Expression& f,const Expression& tgt,DirectionKind d){
  const LimitResult r=limit(f,limit_point(X(),tgt,Direction{d}));
  std::printf("{\"id\":\"%s\",\"op\":\"limit\",\"f\":%s,\"point\":%s,\"direction\":\"%s\",\"engine\":{\"status\":\"%s\",\"failure\":\"%s\",\"value\":%s}}\n",
    id,ser(f).c_str(),ser(tgt).c_str(),direction_kind_name(d),limit_status_name(r.status),failure_kind_name(r.failure),
    r.value.is_null()?"null":ser(r.value).c_str());
}
}
int main(){
  // cot x − 1/x → 0 (D1=tan x não-polinomial; slope 1, curvatura 0; guard M'=1·1+(−1)·1=0)
  lim("E01-cot-x-1/x@0=0-cpl10-unico", inv(tan(X())) - inv(X()), number(0), DirectionKind::TwoSided);
  // 2/(sin x + x) − 1/x → 0 (D1=sin x+x slope 2; guard 2·1+(−1)·2=0; líderes curvatura 0)
  lim("E02-2/(sinx+x)-1/x@0=0-cpl10-unico", number(2)*inv(sin(X())+X()) - inv(X()), number(0), DirectionKind::TwoSided);
  // mesmo par com curvatura≠0: 1/(sin x + 2x) − ... guard: a1=3; s2=−3: 1/(sin x+2x) − 3/x →?
  // D1≈3x−x³/6: 1/(3x) +... limite real: 1/(sin x+2x) − 3/x ~ (1/(3x))(1+ x²/36..) − 3/x → diverge! (M'≠0 → ausência esperada)
  lim("E03-1/(sinx+2x)-3/x@0-M'-nao-zero", inv(sin(X())+number(2)*X()) - number(3)*inv(X()), number(0), DirectionKind::TwoSided);
  return 0;
}
