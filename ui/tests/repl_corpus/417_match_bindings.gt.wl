Print[Match[f[a,b], f[x_, y_]]]
Print[Match[f[a,b,c], f[x__, y_]]]
Print[Match[f[h[4], h[4]], f[x : h[_], x_]]]
