# Legendre polynomials and powers
**791** ... **7.232**

3. $$\int_{-1}^{1} (1-x)^{-1/2}\, P_n(x)\, dx = \frac{2^{3/2}}{2n+1}$$ \quad EH II 183(49)

4. $$\int_{-1}^{1} (\cosh 2p - x)^{-1/2}\, P_n(x)\, dx = \frac{2\sqrt{2}}{2n+1} \exp[-(2n+1)p]$$
$$[p > 0]$$ \quad WH

5.$^{10}$ $$\begin{aligned} \frac{1}{2}\int_{-1}^{1} \frac{P_{\ell}(z)\, dz}{\sqrt{(xy-z)^2 - (x^2-1)(y^2-1)}} &= P_{\ell}(x)\, Q_{\ell}(y) \quad (1 < x \le y) \\ &= P_{\ell}(y)\, Q_{\ell}(x) \quad (1 < y \le x) \end{aligned}$$

**7.226**

1. $$\int_{-1}^{1} (1-x^2)^{-1/2}\, P_{2m}(x)\, dx = \left[\frac{\Gamma\left(\frac{1}{2}+m\right)}{m!}\right]^2$$ \quad ET II 276(4)

2. $$\int_{-1}^{1} x\, (1-x^2)^{-1/2}\, P_{2m+1}(x)\, dx = \frac{\Gamma\left(\frac{1}{2}+m\right)\Gamma\left(\frac{3}{2}+m\right)}{m!\,(m+1)!}$$ \quad ET II 276(5)

3. $$\int_{-1}^{1} (1+px^2)^{-m-3/2}\, P_{2m}(x)\, dx = \frac{2}{2m+1}(-p)^m (1+p)^{-m-1/2}$$
$$[|p| < 1]$$ \quad MO 71

**7.227** $$\int_{0}^{1} x\, (a^2+x^2)^{-1/2}\, P_n(1-2x^2)\, dx = \frac{\left[a+(a^2+1)^{1/2}\right]^{-2n-1}}{2n+1}$$
$$[\operatorname{Re} a > 0]$$ \quad ET II 278(23)

**7.228$^{6}$** $$\frac{1}{2}\Gamma(1+\mu)\int_{-1}^{1} P_l(x)(z-x)^{-\mu-1}\, dx = (z^2-1)^{-\mu/2}\, e^{-i\pi\mu}\, Q_l^{\mu}(z)$$
$$[l = 0, 1, 2, \ldots, \quad |\arg(z-1)| < \pi]$$

**7.23 Combinations of Legendre polynomials and powers**

**7.231**

1. $$\int_{0}^{1} x^{\lambda}\, P_{2m}(x)\, dx = \frac{(-1)^m\, \Gamma\left(m-\frac{1}{2}\lambda\right)\Gamma\left(\frac{1}{2}+\frac{1}{2}\lambda\right)}{2\,\Gamma\left(-\frac{1}{2}\lambda\right)\Gamma\left(m+\frac{3}{2}+\frac{1}{2}\lambda\right)}$$ \quad $[\operatorname{Re} \lambda > -1]$ \quad EH II 183(51)

2.$^{6}$ $$\int_{0}^{1} x^{\lambda}\, P_{2m+1}(x)\, dx = \frac{(-1)^m\, \Gamma\left(m+\frac{1}{2}-\frac{1}{2}\lambda\right)\Gamma\left(1+\frac{1}{2}\lambda\right)}{2\,\Gamma\left(\frac{1}{2}-\frac{1}{2}\lambda\right)\Gamma\left(m+2+\frac{1}{2}\lambda\right)}$$
$$[\operatorname{Re} \lambda > -2]$$ \quad EH II 183(52)

**7.232**

1. $$\begin{aligned} \int_{-1}^{1} (1-x)^{a-1}\, P_m(x)\, P_n(x)\, dx \\ = \frac{2^a\, \Gamma(a)\, \Gamma(n-a+1)}{\Gamma(1-a)\, \Gamma(n+a+1)}\; {}_4F_3(-m, m+1, a, a; 1, a+n+1, a-n; 1) \end{aligned}$$
$$[\operatorname{Re} a > 0]$$ \quad ET II 278(17)
