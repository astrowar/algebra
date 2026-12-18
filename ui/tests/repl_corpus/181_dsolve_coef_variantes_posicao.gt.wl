Print[{DSolve[D[D[2 y[x], x], x] + 1 == 0, y[x], x], DSolve[D[2 D[D[y[x], x], x], x] + 1 == 0, y[x], x], DSolve[D[3 D[2 D[y[x], x], x], x] == 0, y[x], x]}];
