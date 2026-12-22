# Trigonometric Functions
**466** ... **3.829**

21.<sup>8</sup> $$\begin{aligned}
\int_0^\infty \frac{\sin^2 ax\, \sin^3 bx}{x^3}\, dx &= \frac{3b^2 \pi}{16} & [2a > 3b] \\
&= \frac{a^2 \pi}{12} & [2a = 3b] \\
&= \frac{6b^2 - (3b - 2a)^2}{32}\, \pi & [3b > 2a > b] \\
&= \frac{a^2 \pi}{4} & [b \ge 2a]
\end{aligned}$$

BI (157)(18)

**3.829**

1. $$\int_0^\infty \frac{x^n - \sin^n x}{x^{n+2}}\, dx = \frac{\pi}{2^n (n+1)!} \sum_{k=0}^{[(n-1)/2]} (-1)^k \binom{n}{k} (n-2k)^{n+1}$$ GW (333)(63)

2. $$\int_0^\infty \left(1 - \cos^{2m-1} x\right) \frac{dx}{x^2} = \int_0^\infty \left(1 - \cos^{2m} x\right) \frac{dx}{x^2} = \frac{m\pi}{2^{2m}} \binom{2m}{m}$$ BI (158)(7, 8)

**3.831**

1. $$\int_0^\infty \frac{\sin^{2n} ax - \sin^{2n} bx}{x}\, dx = \frac{(2n-1)!!}{(2n)!!} \ln \frac{b}{a} \qquad [ab > 0,\quad n = 1,2,\ldots]$$ FI II 651

2. $$\int_0^\infty \frac{\cos^{2n} ax - \cos^{2n} bx}{x}\, dx = \left[1 - \frac{(2n-1)!!}{(2n)!!}\right] \ln \frac{b}{a} \qquad [ab > 0,\quad n = 0,1,\ldots]$$ FI II 651

3. $$\int_0^\infty \frac{\cos^{2m+1} ax - \cos^{2m+1} bx}{x}\, dx = \ln \frac{b}{a} \qquad [ab > 0,\quad m = 0,1,\ldots]$$ FI II

4. $$\begin{aligned}
\int_0^\infty \frac{\cos^m ax \cos ma x - \cos^m bx \cos mb x}{x}\, dx &= \left(1 - \frac{1}{2^m}\right) \ln \frac{b}{a} \\
&\qquad [ab > 0,\quad m = 0,1,\ldots]
\end{aligned}$$ LI (155)(8)

**3.832**

1. $$\begin{aligned}
\int_0^{\pi/2} x \cos^{p-1} x \sin ax\, dx &= \frac{\pi}{2^{p+1}} \Gamma(p) \frac{\psi\left(\frac{p+a+1}{2}\right) - \psi\left(\frac{p-a+1}{2}\right)}{\Gamma\left(\frac{p+a+1}{2}\right) \Gamma\left(\frac{p-a+1}{2}\right)} \\
&\qquad [p > 0,\quad -(p+1) < a < p+1]
\end{aligned}$$ BI (205)(6)

2.<sup>3</sup> $$\begin{aligned}
\int_0^\infty \sin^{2m+1} x \sin 2mx\, \frac{dx}{a^2 + x^2} &= \frac{(-1)^m \pi}{2^{2m+1} a} \left[(1 - e^{-2a})^{2m} - 1\right] \sinh a \\
&\qquad [a > 0,\quad m = 0,1,\ldots]
\end{aligned}$$ BI (162)(17)

3. $$\begin{aligned}
\int_0^\infty \sin^{2m-1} x \sin[(2m-1)x]\, \frac{dx}{a^2 + x^2} &= \frac{(-1)^{m+1} \pi}{2^{2m} a} (1 - e^{-2a})^{2m-1} \\
&\qquad [a > 0,\quad m = 1,2,\ldots]
\end{aligned}$$ BI (162)(11)

4. $$\begin{aligned}
\int_0^\infty \sin^{2m-1} x \sin[(2m+1)x]\, \frac{dx}{a^2 + x^2} &= \frac{(-1)^{m-1} \pi}{2^{2m} a} e^{-2a} (1 - e^{-2a})^{2m-1} \\
&\qquad [a > 0,\quad m = 1,2,\ldots]
\end{aligned}$$ BI (162)(12)
