Print[Piecewise[{{x,x>0},{-x,x<=0}}]];
Print[PiecewiseExpand[2*Piecewise[{{x,x>0},{-x,x<=0}}]]];
Print[PiecewiseExpand[Piecewise[{{x^2,x>0},{0,True}}]^2]];
Print[PiecewiseExpand[Piecewise[{{x,x>0},{-x,x<=0}}]*Piecewise[{{1,x>0},{2,x<=0}}]]];
