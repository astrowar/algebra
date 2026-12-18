h = x^3*y + y^2;
Print["LAPLACE-H: ", Simplify[Tr[Table[D[h, v1, v2], {v1, {x, y}}, {v2, {x, y}}]]]];
hex(x_) := Table[D[x, v1, v2], {v1, {x, y}}[[i]], {v2, {x, y}}[[j]]];
heq = Table[D[h, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["MIN-EIG: ", Eigenvalues[heq /. {x -> 0, y -> 0}]];
hm = Table[D[-(x^2) - y^2, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["MAX-EIG: ", Eigenvalues[hm /. {x -> 0, y -> 0}]];
hd = Table[D[x^4 + y^4, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["DEGEN-EIG@0: ", Eigenvalues[hd /. {x -> 0, y -> 0}]];
hd2 = Table[D[-(x^4) - y^4, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["DEGEN2-EIG@0: ", Eigenvalues[hd2 /. {x -> 0, y -> 0}]];
hs = Table[D[x*y, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["SADDLE-EIG: ", Eigenvalues[hs /. {x -> 0, y -> 0}]];
h4 = Table[D[x^3 - 3*x + y^3 - 3*y, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Do[
  Print["CP(", px, ",", py, "): val=", (x^3 - 3*x + y^3 - 3*y) /. {x -> px, y -> py},
        " eig=", Eigenvalues[h4 /. {x -> px, y -> py}]],
  {px, {-1, 1}}, {py, {-1, 1}}];
g67 = x*y*(x^2 - y^2)/(x^2 + y^2);
gx67 = D[g67, x]; gy67 = D[g67, y];
Print["EX67 f_xy(0,0) (d/dy depois d/dx): ", Limit[((D[gx67, y]) /. x -> 0), y -> 0]];
Print["EX67 f_yx(0,0) (d/dx depois d/dy): ", Limit[((D[gy67, x]) /. y -> 0), x -> 0]];
grad_poly = Grad[x^2*y, {x, y}];
Print["GRAD-POLY: ", grad_poly];
cpoly = Solve[Grad[x^2 - y^2 + x, {x, y}] == {0, 0}, {x, y}];
Print["CP-SIMPLE: ", cpoly];
