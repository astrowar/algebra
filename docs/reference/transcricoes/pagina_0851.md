# Complete System of Orthogonal Step Functions
**802** ... **7.351**

**7.35 Combinations of Chebyshev polynomials and elementary functions**

**7.351** $$\int_0^1 x^{-1/2} \left(1-x^2\right)^{-\frac{1}{2}} e^{-\frac{2a}{x}}\, T_n(x)\, dx = \pi^{1/2} D_{n-\frac{1}{2}}\left(2a^{1/2}\right) D_{-n-\frac{1}{2}}\left(2a^{1/2}\right)$$
$$[\operatorname{Re} a > 0] \qquad \text{ET II 272(13)}$$

**7.352**

1. $$\int_0^\infty \frac{x\, U_n\left[a\left(a^2+x^2\right)^{-1/2}\right]}{(a^2+x^2)^{\frac{1}{2}n+1}\left(e^{\pi x}+1\right)}\, dx = \frac{a^{-n}}{2n} - 2^{-n-1} \zeta\left(n+1, \frac{a+1}{2}\right)$$
$$[\operatorname{Re} a > 0] \qquad \text{ET II 275(39)}$$

2. $$\int_0^\infty \frac{x\, U_n\left[a\left(a^2+x^2\right)^{-1/2}\right]}{(a^2+x^2)^{\frac{1}{2}n+1}\left(e^{2\pi x}-1\right)}\, dx = \frac{1}{2} \zeta(n+1, a) - \frac{a^{-n-1}}{4} - \frac{a^{-n}}{2n}$$
$$[\operatorname{Re} a > 0] \qquad \text{ET II 276(40)}$$

**7.353**

1. $$\begin{aligned} \int_0^\infty \left(a^2+x^2\right)^{-\frac{1}{2}n} \operatorname{sech}\left(\frac{1}{2}\pi x\right) T_n\left[a\left(a^2+x^2\right)^{-1/2}\right]\, dx &= 2^{1-2n}\left[\zeta\left(n, \frac{a+1}{4}\right) - \zeta\left(n, \frac{a+3}{4}\right)\right] \\ &= 2^{1-n} \Phi\left(-1, n, \frac{a+1}{2}\right) \end{aligned}$$
$$[\operatorname{Re} a > 0] \qquad \text{ET II 273(19)}$$

2. $$\int_0^\infty \left(a^2+x^2\right)^{-\frac{1}{2}n} \left[\cosh\left(\frac{1}{2}\pi x\right)\right]^{-2} T_n\left[a\left(a^2+x^2\right)^{-1/2}\right]\, dx = \pi^{-1} n 2^{1-n} \zeta\left(n+1, \frac{a+1}{2}\right)$$
$$[\operatorname{Re} a > 0] \qquad \text{ET II 273(20)}$$

**7.354**

1. $$\int_{-1}^1 \sin(xyz) \cos\left[\left(1-x^2\right)^{1/2} \left(1-y^2\right)^{1/2} z\right] T_{2n+1}(x)\, dx = (-1)^n \pi\, T_{2n+1}(y) J_{2n+1}(x)$$
$$\text{ET II 271(4)}$$

2. $$\int_{-1}^1 \sin(xyz) \sin\left[\left(1-x^2\right)^{1/2} \left(1-y^2\right)^{1/2} z\right] U_{2n+1}(x)\, dx = (-1)^n \pi \left(1-y^2\right)^{1/2} U_{2n+1}(y) J_{2n+2}(z)$$
$$\text{ET II 274(25)}$$

3. $$\int_{-1}^1 \cos(xyz) \cos\left[\left(1-x^2\right)^{1/2} \left(1-y^2\right)^{1/2} z\right] T_{2n}(x)\, dx = (-1)^n \pi\, T_{2n}(y) J_{2n}(z)$$
$$\text{ET II 271(5)}$$

4. $$\int_{-1}^1 \cos(xyz) \sin\left[\left(1-x^2\right)^{1/2} \left(1-y^2\right)^{1/2} z\right] U_{2n}(x)\, dx = (-1)^n \pi \left(1-y^2\right)^{1/2} U_{2n}(y) J_{2n+1}(z)$$
$$\text{ET II 274(24)}$$

**7.355**

1. $$\int_0^1 T_{2n+1}(x) \sin ax \frac{dx}{\sqrt{1-x^2}} = (-1)^n \frac{\pi}{2} J_{2n+1}(a) \qquad [a > 0]$$
$$\text{ET I 94(3)a}$$

2. $$\int_0^1 T_{2n}(x) \cos ax \frac{dx}{\sqrt{1-x^2}} = (-1)^n \frac{\pi}{2} J_{2n}(a) \qquad [a > 0]$$
$$\text{ET I 38(2)a}$$
