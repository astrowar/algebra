# Gegenbauer functions and Bessel functions
**799** ... **7.334**

**7.332**

1. $$\int_0^\infty x^{\nu+1} \left(x^2+\beta^2\right)^{-\frac{1}{2}\nu-\frac{3}{4}} C_{2n+1}^{\nu+\frac{1}{2}} \left[ \left(x^2+\beta^2\right)^{-1/2} \beta \right] J_{\nu+\frac{3}{2}+2n} \left[ \left(x^2+\beta^2\right)^{1/2} a \right] J_\nu(xy) \, dx$$
$$= (-1)^n 2^{1/2} \pi^{-1/2} a^{\frac{1}{2}-\nu} y^\nu \left(a^2-y^2\right)^{-1/2} \sin \left[ \beta \left(a^2-y^2\right)^{1/2} \right] C_{2n+1}^{\nu+\frac{1}{2}} \left[ \left(1-\frac{y^2}{a^2}\right)^{1/2} \right]$$
$$\begin{array}{r}
[0 < y < a]
\end{array}$$
$$= 0$$
$$\begin{array}{r}
[a < y < \infty] \\
[a > 0, \quad \operatorname{Re} \beta > 0, \quad \operatorname{Re} \nu > -1]
\end{array}$$
ET II 59(23)

2. $$\int_0^\infty x^{\nu+1} \left(x^2+\beta^2\right)^{-\frac{1}{2}\nu-\frac{3}{4}} C_{2n}^{\nu+\frac{1}{2}} \left[ \beta \left(x^2+\beta^2\right)^{-1/2} \right] J_{\nu+\frac{1}{2}+2n} \left[ \left(x^2+\beta^2\right)^{1/2} a \right] J_\nu(xy) \, dx$$
$$= (-1)^n 2^{1/2} \pi^{-1/2} a^{\frac{1}{2}-\nu} y^\nu \left(a^2-y^2\right)^{-1/2} \cos \left[ \beta \left(a^2-y^2\right)^{1/2} \right] C_{2n}^{\nu+\frac{1}{2}} \left[ \left(1-\frac{y^2}{a^2}\right)^{1/2} \right]$$
$$\begin{array}{r}
[0 < y < a]
\end{array}$$
$$= 0$$
$$\begin{array}{r}
[a < y < \infty] \\
[a > 0, \quad \operatorname{Re} \beta > 0, \quad \operatorname{Re} \nu > -1]
\end{array}$$
ET II 59(24)

**7.333**

1. $$\int_0^\pi (\sin x)^{\nu+1} \cos{(a \cos \theta \cos x)} \, C_n^{\nu+\frac{1}{2}} (\cos x) \, J_\nu (a \sin \theta \sin x) \, dx$$
$$= (-1)^{\frac{n}{2}} \left(\frac{2\pi}{a}\right)^{1/2} (\sin \theta)^\nu C_n^{\nu+\frac{1}{2}} (\cos \theta) \, J_{\nu+\frac{1}{2}+n}(a) \quad [n=0,2,4,\ldots]$$
$$= 0 \quad [n=1,3,5,\ldots]$$
$$[\operatorname{Re} \nu > -1]$$
WA 414(2)a

2. $$\int_0^\pi (\sin x)^{\nu+1} \sin{(a \cos \theta \cos x)} \, C_n^{\nu+\frac{1}{2}} (\cos x) \, J_\nu (a \sin \theta \sin x) \, dx$$
$$= 0 \quad [n=0,2,4,\ldots]$$
$$= (-1)^{\frac{n-1}{2}} \left(\frac{2\pi}{a}\right)^{1/2} (\sin \theta)^\nu C_n^{\nu+\frac{1}{2}} (\cos \theta) \, J_{\nu+\frac{1}{2}+n}(a) \quad [n=1,3,5,\ldots]$$
$$[\operatorname{Re} \nu > -1]$$
WA 414(3)a

**7.334**

1. $$\int_0^\pi (\sin x)^{2\nu} C_n^\nu (\cos x) \frac{J_\nu(\omega)}{\omega^\nu} \, dx = \frac{\pi \, \Gamma(2\nu+n)}{2^{\nu-1} n! \, \Gamma(\nu)} \frac{J_{\nu+n}(\alpha)}{\alpha^\nu} \frac{J_{\nu+n}(\beta)}{\beta^\nu},$$
$$\omega = (\alpha^2+\beta^2-2\alpha\beta \cos x)^{1/2} \quad [n=0,1,2,\ldots; \quad \operatorname{Re} \nu > -\frac{1}{2}]$$
ET II 362(29)

2. $$\int_0^\pi (\sin x)^{2\nu} C_n^\nu (\cos x) \frac{Y_\nu(\omega)}{\omega^\nu} \, dx = \frac{\pi \, \Gamma(2\nu+n)}{2^{\nu-1} n! \, \Gamma(\nu)} \frac{Y_{\nu+n}(\alpha)}{\alpha^\nu} \frac{Y_{\nu+n}(\beta)}{\beta^\nu},$$
$$\omega = (\alpha^2+\beta^2-2\alpha\beta \cos x)^{1/2} \quad [|\alpha| < |\beta|, \quad \operatorname{Re} \nu - \frac{1}{2}]$$
ET II 362(30)
