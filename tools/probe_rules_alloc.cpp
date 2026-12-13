#include "symmath/engine/rules.hpp"
#include "symmath/core/expression.hpp"
#include <cstdio>
#include <cstdlib>
namespace { unsigned long long g_a=0,g_p=0,g_l=0; bool arm=false;
void note(size_t s){ if(!arm)return; ++g_a; g_l+=(long long)s; if((unsigned long long)g_l>g_p)g_p=g_l; } }
void* operator new(size_t s){ void*p=std::malloc(s?s:1); note(s); return p; }
void operator delete(void*p) noexcept{ if(p){std::free(p);} }
void operator delete(void*p,size_t s) noexcept{ if(p){ g_l-=(long long)s; std::free(p);} }
void* operator new[](size_t s){ void*p=std::malloc(s?s:1); note(s); return p; }
void operator delete[](void*p) noexcept{ if(p){std::free(p);} }
void operator delete[](void*p,size_t s) noexcept{ if(p){ g_l-=(long long)s; std::free(p);} }
using namespace symmath;
int main(){
  auto mk=[&]{ RuleSet rs = algebraic_rules();
                TransformResult r = transform(add({symbol("x"), number(0)}), rs);
                return r.converged()?1:0; };
  mk(); arm=true; g_a=g_p=g_l=0; const int ok=mk(); arm=false;
  printf("rules-path allocs=%llu pico=%llu live_final=%lld conv=%d\n", g_a,g_p,g_l,ok);
  return 0;
}
