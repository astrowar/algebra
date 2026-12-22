# Gegenbauer polynomials $C_n^\nu(x)$ and powers
**795** ... **7.313**

## 7.3–7.4 Orthogonal Polynomials

### 7.31 Combinations of Gegenbauer polynomials $C_n^\nu(x)$ and powers

**7.311**

1. $$\int_{-1}^{1} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_n^\nu(x)\, dx = 0 \qquad \left[n > 0, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 280(1)}$$

2. $$\begin{aligned} \int_0^1 x^{n+2\rho} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_n^\nu(x)\, dx &= \frac{\Gamma(2\nu+n)\,\Gamma(2\rho+n+1)\,\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\rho+\frac{1}{2}\right)}{2^{n+1}\,\Gamma(2\nu)\,\Gamma(2\rho+1)\,n!\,\Gamma(n+\nu+\rho+1)} \\ &\qquad \left[\operatorname{Re}\rho > -\frac{1}{2}, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 280(2)} \end{aligned}$$

3. $$\begin{aligned} \int_{-1}^{1} (1-x)^{\nu-\frac{1}{2}} (1+x)^{\beta}\, C_n^\nu(x)\, dx &= \frac{2^{\beta+\nu+\frac{1}{2}}\,\Gamma(\beta+1)\,\Gamma\left(\nu+\frac{1}{2}\right)\Gamma(2\nu+n)\,\Gamma\left(\beta-\nu+\frac{3}{2}\right)}{n!\,\Gamma(2\nu)\,\Gamma\left(\beta-\nu-n+\frac{3}{2}\right)\Gamma\left(\beta+\nu+n+\frac{3}{2}\right)} \\ &\qquad \left[\operatorname{Re}\beta > -1, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 280(3)} \end{aligned}$$

4. $$\begin{aligned} \int_{-1}^{1} (1-x)^{\alpha} (1+x)^{\beta}\, C_n^\nu(x)\, dx &= \frac{2^{\alpha+\beta+1}\,\Gamma(\alpha+1)\,\Gamma(\beta+1)\,\Gamma(n+2\nu)}{n!\,\Gamma(2\nu)\,\Gamma(\alpha+\beta+2)} \\ &\quad \times\, {}_3F_2\left(-n,\, n+2\nu,\, \alpha+1;\, \nu+\frac{1}{2},\, \alpha+\beta+2;\, 1\right) \\ &\qquad \left[\operatorname{Re}\alpha > -1, \quad \operatorname{Re}\beta > -1\right] \qquad \text{ET II 281(4)} \end{aligned}$$

**7.312** In the following integrals, $z$ belongs to the complex plane with a cut along the interval of the real axis from $-1$ to $1$.

1. $$\begin{aligned} \int_{-1}^{1} x^m (z-x)^{-1} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_n^\nu(x)\, dx &= \frac{\pi^{1/2} 2^{\frac{3}{2}-\nu}}{\Gamma(\nu)}\, e^{-\left(\nu-\frac{1}{2}\right)\pi i}\, z^m \left(z^2-1\right)^{\frac{1}{2}\nu-\frac{1}{4}} Q_{n+\nu-\frac{1}{2}}^{\nu-\frac{1}{2}}(z) \\ &\qquad \left[m \le n, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 281(5)} \end{aligned}$$

2. $$\begin{aligned} \int_{-1}^{1} x^{n+1} (z-x)^{-1} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_n^\nu(x)\, dx &= \frac{\pi^{1/2} 2^{\frac{3}{2}-\nu}}{\Gamma(\nu)}\, e^{-\left(\nu-\frac{1}{2}\right)\pi i}\, z^{n+1} \left(z^2-1\right)^{\frac{1}{2}\nu-\frac{1}{4}} Q_{n+\nu-\frac{1}{2}}^{\nu-\frac{1}{2}}(z) \\ &\quad - \frac{\pi 2^{1-2\nu}\, n!}{\Gamma(\nu)\,\Gamma(\nu+n+1)} \\ &\qquad \left[\operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 281(6)} \end{aligned}$$

3.$^6$ $$\begin{aligned} \int_{-1}^{1} (z-x)^{-1} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_m^\nu(x)\, C_n^\nu(x)\, dx &= \frac{\pi^{1/2} 2^{\frac{3}{2}-\nu}}{\Gamma(\nu)}\, e^{-\left(\nu-\frac{1}{2}\right)\pi i}\, \left(z^2-1\right)^{\frac{1}{2}\nu-\frac{1}{4}} C_m^\nu(z)\, Q_{n+\nu-\frac{1}{2}}^{\nu-\frac{1}{2}}(z) \\ &\qquad \left[m \le n, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 283(17)} \end{aligned}$$

**7.313**

1. $$\begin{aligned} \int_{-1}^{1} \left(1-x^2\right)^{\nu-\frac{1}{2}} C_m^\nu(x)\, C_n^\nu(x)\, dx &= 0 \\ &\qquad \left[m \ne n, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \\ &\qquad \text{ET II 282(12), MO 98a, EH I 177(16)} \end{aligned}$$

2. $$\begin{aligned} \int_{-1}^{1} \left(1-x^2\right)^{\nu-\frac{1}{2}} \left[C_n^\nu(x)\right]^2\, dx &= \frac{\pi 2^{1-2\nu}\, \Gamma(2\nu+n)}{n!\,(n+\nu)\,\left[\Gamma(\nu)\right]^2} \\ &\qquad \left[\operatorname{Re}\nu > -\frac{1}{2}\right] \\ &\qquad \text{ET II 281(8), MO 98a, EH I 177(17)} \end{aligned}$$
