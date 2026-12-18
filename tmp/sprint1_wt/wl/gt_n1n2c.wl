hmin = Table[D[x^2 + y^2, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["MIN-H@0: ", hmin /. {x -> 0, y -> 0}, " eig=", Eigenvalues[hmin /. {x -> 0, y -> 0}]];
hmax = Table[D[-(x^2) - y^2, v1, v2], {v1, {x, y}}, {v2, {x, y}}];
Print["MAX-H@0: ", hmax /. {x -> 0, y -> 0}, " eig=", Eigenvalues[hmax /. {x -> 0, y -> 0}]];
Print["GRAD-POLY: ", Grad[x^2*y, {x, y}]];
Print["SCALARCURL2: ", D[y^3, x] - D[x^2, y]];
