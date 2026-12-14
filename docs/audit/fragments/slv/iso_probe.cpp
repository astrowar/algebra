// iso_probe.cpp — isola o gatilho de recusa AF-03/FU-03: slope-div × offset × c≠0
#include "symmath/symmath.hpp"
#include <cstdio>
using namespace symmath;
static Expression X(){return symbol("x");}
static void run(const char* id, const Expression& e){
  SolveOptions o; o.domain=SolveDomain::Real;
  SolutionSet s=solve({cond_equal(e,number(0))},{X()},{},o);
  std::printf("%s | status=%s failure=%s nsol=%zu\n", id, solve_status_name(s.status),
              failure_kind_name(s.failure), s.solutions.size());
}
int main(){
  Expression half = X()/number(2);
  run("P1 sin(x/2)=1/2       ", sin(half)-rational(1,2));
  run("P2 sin(x*(1/2))=1/2   ", sin(X()*rational(1,2))-rational(1,2));
  run("P3 sin(x/2-pi/3)=1/2  ", sin(half-pi()/number(3))-rational(1,2));
  run("P4 sin(x*(1/2)-pi/3)=1/2", sin(X()*rational(1,2)-pi()/number(3))-rational(1,2));
  run("P5 sin(2x-pi/3)=1/2   ", sin(number(2)*X()-pi()/number(3))-rational(1,2));
  run("P6 cos(x/2-pi/3)=1/2  ", cos(half-pi()/number(3))-rational(1,2));
  // como o core renderiza as formas?
  std::printf("FMT x/2      : %s\n", format(half).c_str());
  std::printf("FMT x*(1/2)  : %s\n", format(X()*rational(1,2)).c_str());
  std::printf("FMT x/2-pi/3 : %s\n", format(half-pi()/number(3)).c_str());
  return 0;
}
