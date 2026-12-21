Print[Cases[{1,0,2,0,3}, Except[0]]]
Print[Cases[{a,b,0,1,2,x,y}, Except[_Integer]]]
Print[Cases[{a,b,0,1,2,x,y}, Except[0, _Integer]]]
Print[Cases[{3,4,x,x^2,x^3}, x^_]]
