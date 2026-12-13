# Powers of hyperbolic functions
**121** ... **2.428**

2. $$\begin{aligned}
\int \sinh ax \sinh bx \cosh cx \, dx = \frac{\sinh(a+b+c)x}{4(a+b+c)} &- \frac{\sinh(-a+b+c)x}{4(-a+b+c)} \\
&- \frac{\sinh(a-b+c)x}{4(a-b+c)} + \frac{\sinh(a+b-c)x}{4(a+b-c)}
\end{aligned}$$

GU (352)(4b)

3. $$\begin{aligned}
\int \sinh ax \cosh bx \cosh cx \, dx = \frac{\cosh(a+b+c)x}{4(a+b+c)} &- \frac{\cosh(-a+b+c)x}{4(-a+b+c)} \\
&+ \frac{\cosh(a-b+c)x}{4(a-b+c)} + \frac{\cosh(a+b-c)x}{4(a+b-c)}
\end{aligned}$$

GU (352)(4c)

4. $$\begin{aligned}
\int \cosh ax \cosh bx \cosh cx \, dx = \frac{\sinh(a+b+c)x}{4(a+b+c)} &+ \frac{\sinh(-a+b+c)x}{4(-a+b+c)} \\
&+ \frac{\sinh(a-b+c)x}{4(a-b+c)} + \frac{\sinh(a+b-c)x}{4(a+b-c)}
\end{aligned}$$

GU (352)(4d)

**2.427**

1. $$\int \sinh^p x \sinh ax \, dx = \frac{1}{p+a} \left\{ \sinh px \cosh ax - p \int \sinh^{p-1} x \cosh(a-1)x \, dx \right\}$$

2. $$\begin{aligned}
\int \sinh^p x \sinh(2n+1)x \, dx &= \frac{\Gamma(p+1)}{\Gamma \left( \frac{p+3}{2} + n \right)} \\
&\quad \times \left[ \sum_{k=0}^{n-1} \frac{\Gamma \left( \frac{p+1}{2} + n - 2k \right)}{2^{2k+1} \Gamma \left( p - 2k + 1 \right)} \sinh^{p-2k} x \cosh(2n-2k+1)x \right. \\
&\qquad \left. - \frac{\Gamma \left( \frac{p-1}{2} + n - 2k \right)}{2^{2k+2} \Gamma(p-2k)} \sinh^{p-2k-1} x \sinh(2n-2k)x \right] \\
&\quad + \frac{\Gamma \left( \frac{p+3}{2} - n \right)}{2^{2n} \Gamma(p+1-2n)} \int \sinh^{p-2n} x \sinh x \, dx
\end{aligned}$$

$[p \text{ is not a negative integer}]$

3. $$\begin{aligned}
\int \sinh^p x \sinh 2nx \, dx &= \frac{\Gamma(p+1)}{\Gamma \left( \frac{p}{2} + n + 1 \right)} \\
&\quad \times \sum_{k=0}^{n-1} \left[ \frac{\Gamma \left( \frac{p}{2} + n - 2k \right)}{2^{2k+1} \Gamma(p-2k+1)} \sinh^{p-2k} x \cosh(2n-2k)x \right. \\
&\qquad \left. - \frac{\Gamma \left( \frac{p}{2} + n - 2k - 1 \right)}{2^{2k+2} \Gamma(p-2k)} \sinh^{p-2k-1} x \sinh(2n-2k-1)x \right]
\end{aligned}$$

$[p \text{ is not a negative integer}]$ GU (352)(5)a

**2.428**

1. $$\int \sinh^p x \cosh ax \, dx = \frac{1}{p+a} \left\{ \sinh^p x \sinh ax - p \int \sinh^{p-1} x \sinh(a-1)x \, dx \right\}$$
