Print[{f[a,a], f[a,b]} /. f[x_, x_] -> p[x]]
Print[f[a,b] /. f[x_, y_] -> x^2 + y]
