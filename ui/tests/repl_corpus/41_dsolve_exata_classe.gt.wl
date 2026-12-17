(* M dx + N dy = 0 com M = 2x+y, N = 2y+x: forma exata, potencial F = x^2 + x y + y^2 *)
Print[Simplify[D[x^2 + x y + y^2, x] == 2 x + y && D[x^2 + x y + y^2, y] == 2 y + x]];
Print[DSolve[(2 x + y[x]) + (2 y[x] + x) y'[x] == 0, y[x], x]];
