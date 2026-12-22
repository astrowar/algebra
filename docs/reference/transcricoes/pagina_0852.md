# Hermite polynomials
**803** ... **7.374**

**7.36 Combinations of Chebyshev polynomials and Bessel functions**

**7.361** $$\begin{aligned} \int_0^1 (1-x^2)^{-1/2}\, T_n(x)\, J_\nu(xy)\, dx &= \frac{1}{2}\pi\, J_{\frac{1}{2}(\nu+n)}\left(\frac{1}{2}y\right) J_{\frac{1}{2}(\nu-n)}\left(\frac{1}{2}y\right) \\ &\qquad [y > 0, \quad \operatorname{Re}\nu > -n-1] \end{aligned}$$ ET II 42(1)

**7.362** $$\begin{aligned} \int_1^\infty (x^2-1)^{-\frac{1}{2}}\, T_n\left(\frac{1}{x}\right) K_{2\mu}(ax)\, dx &= \frac{\pi}{2a}\, W_{\frac{1}{2}n,\mu}(a)\, W_{-\frac{1}{2}n,\mu}(a) \\ &\qquad [\operatorname{Re} a > 0] \end{aligned}$$ ET II 366(17)a

**7.37–7.38 Hermite polynomials**

**7.371** $$\int_0^x H_n(y)\, dy = [2(n+1)]^{-1}\left[H_{n+1}(x) - H_{n+1}(0)\right]$$ EH II 194(27)

**7.372** $$\begin{aligned} \int_{-1}^1 (1-t^2)^{\alpha-\frac{1}{2}}\, H_{2n}\left(\sqrt{x}t\right)\, dx &= \frac{(-1)^n \pi^{1/2} (2n)! \,\Gamma\left(\alpha+\frac{1}{2}\right) L_n^\alpha(x)}{\Gamma(n+\alpha+1)} \\ &\qquad \left[\operatorname{Re} a > -\frac{1}{2}\right] \end{aligned}$$ EH II 195(34)

**7.373**

1. $$\int_0^x e^{-y^2}\, H_n(y)\, dy = H_{n-1}(0) - e^{-x^2}\, H_{n-1}(x) \qquad [\text{see } \mathbf{8.956}]$$ EH II 194(26)

2. $$\int_{-\infty}^\infty e^{-x^2}\, H_{2m}(xy)\, dx = \sqrt{\pi}\,\frac{(2m)!}{m!}\,(y^2-1)^m$$ EH II 195(28)

**7.374**

1. $$\begin{aligned} \int_{-\infty}^\infty e^{-x^2}\, H_n(x)\, H_m(x)\, dx &= 0 \qquad [m \neq n] \\ &= 2^n \cdot n! \sqrt{\pi} \qquad [m = n] \end{aligned}$$ SM II 567, SM II 568

2.$^{11}$ $$\begin{aligned} \int_{-\infty}^\infty e^{-2x^2}\, H_m(x)\, H_n(x)\, dx &= (-1)^{\lfloor \frac{m}{2} \rfloor + \lfloor \frac{n}{2} \rfloor} 2^{\frac{m+n-1}{2}}\, \Gamma\left(\frac{m+n+1}{2}\right) \qquad [m+n \text{ is even}] \\ &= 0 \qquad [m+n \text{ is odd}] \end{aligned}$$ ET II 289(10)a

3. $$\int_{-\infty}^\infty e^{-x^2}\, H_m(ax)\, H_n(x)\, dx = 0 \qquad [m < n]$$ ET II 290(20)a

4. $$\int_{-\infty}^\infty e^{-x^2}\, H_{2m+n}(ax)\, H_n(x)\, dx = \sqrt{\pi}\, 2^n\, \frac{(2m+n)!}{m!}\,(a^2-1)^m\, a^n$$ ET II 291(21)a

5. $$\begin{aligned} \int_{-\infty}^\infty e^{-2\alpha^2 x^2}\, H_m(x)\, H_n(x)\, dx &= 2^{\frac{m+n-1}{2}} \alpha^{-m-n-1} (1-2\alpha^2)^{\frac{m+n}{2}}\, \Gamma\left(\frac{m+n+1}{2}\right) \\ &\quad \times {}_2F_1\left(-m, n; \frac{1-m-n}{2}; \frac{\alpha^2}{2\alpha^2-1}\right) \\ &\qquad \left[\operatorname{Re}\alpha^2 > 0, \quad \alpha^2 \neq \frac{1}{2}, \quad m+n \text{ is even}\right] \end{aligned}$$ ET II 289(12)a

6. $$\int_{-\infty}^\infty e^{-(x-y)^2}\, H_n(x)\, dx = \pi^{1/2} y^n 2^n$$ ET II 288(2)a, EH II 195(31)
