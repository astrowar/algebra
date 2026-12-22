# Associated Legendre Functions
**770** ... **7.114**

2. $$\int_0^1 Q_\nu(x)\, Q_\sigma(x)\, dx = \frac{\psi(\nu+1) - \psi(\sigma+1) - \frac{\pi}{2}\left[(A - A^{-1})\sin\frac{\pi(\sigma+\nu)}{2}\,(A + A^{-1})\sin\frac{\pi(\sigma-\nu)}{2}\right]}{(\sigma-\nu)(\sigma+\nu+1)}$$
$$[\operatorname{Re}\nu > 0,\quad \operatorname{Re}\sigma > 0] \quad \text{EH I 171(16)}$$

3. $$\int_0^1 P_\nu(x)\, Q_\sigma(x)\, dx = \frac{A^{-1}\cos\frac{\pi(\nu-\sigma)}{2} - 1}{(\sigma-\nu)(\sigma+\nu+1)}$$
$$[\operatorname{Re}\nu > 0,\quad \operatorname{Re}\sigma > 0] \quad \text{EH I 171(17)}$$

**7.114**

1. $$\int_1^\infty P_\nu(x)\, Q_\sigma(x)\, dx = \frac{1}{(\sigma-\nu)(\sigma+\nu+1)}$$
$$[\operatorname{Re}(\sigma-\nu) > 0,\quad \operatorname{Re}(\sigma+\nu) > -1]$$
$$\text{ET II 324(19)}$$

2. $$\int_1^\infty Q_\nu(x)\, Q_\sigma(x)\, dx = \frac{\psi(\sigma+1) - \psi(\nu+1)}{(\sigma-\nu)(\sigma+\nu+1)}$$
$$[\operatorname{Re}(\nu+\sigma) > -1;\quad \sigma,\nu \neq -1,-2,-3,\ldots] \quad \text{EH I 170(5)}$$

3. $$\int_1^\infty [Q_\nu(x)]^2\, dx = \frac{\psi'(\nu+1)}{2\nu+1}$$
$$[\operatorname{Re}\nu > -\tfrac{1}{2}] \quad \text{EH I 170(6)}$$

**7.115** $$\int_1^\infty Q_\nu(x)\, dx = \frac{1}{\nu(\nu+1)}$$
$$[\operatorname{Re}\nu > 0] \quad \text{ET II 324(18)}$$

**7.12–7.13 Combinations of associated Legendre functions and powers**

**7.121** $$\int_{\cos\varphi}^1 x\, P_\nu(x)\, dx = \frac{-\sin\varphi}{(\nu-1)(\nu+2)}\left[\sin\varphi\, P_\nu(\cos\varphi) + \cos\varphi\, P_\nu^1(\cos\varphi)\right]$$
$$\text{MO 90}$$

**7.122**

1. $$\int_0^1 \frac{[P_n^m(x)]^2}{1-x^2}\, dx = \frac{1}{2m}\,\frac{(n+m)!}{(n-m)!}$$
$$[0 < m \leq n] \quad \text{MO 74}$$

2. $$\int_0^1 [P_\nu^\mu(x)]^2\, \frac{dx}{1-x^2} = -\frac{\Gamma(1+\mu+\nu)}{2\mu\,\Gamma(1-\mu+\nu)}$$
$$[\operatorname{Re}\mu < 0,\quad \nu+\mu \text{ is a positive integer}]$$
$$\text{EH I 172(26)}$$

3. $$\int_0^1 [P_\nu^{n-\nu}(x)]^2\, \frac{dx}{1-x^2} = -\frac{n!}{2(n-\nu)\,\Gamma(1-n+2\nu)}$$
$$[n = 0,1,2,\ldots;\quad \operatorname{Re}\nu > n]$$
$$\text{ET II 315(9)}$$

**7.123** $$\int_{-1}^1 P_n^m(x)\, P_n^k(x)\, \frac{dx}{1-x^2} = 0$$
$$[0 \leq m \leq n,\quad 0 \leq k \leq n;\quad m \neq k]$$
$$\text{MO 74}$$

**7.124** $$\int_{-1}^1 x^k (z-x)^{-1}\, (1-x^2)^{\frac{1}{2}m}\, P_n^m(x)\, dx = (-2)^m\, (z^2-1)^{\frac{1}{2}m}\, Q_n^m(z) \cdot z^k$$
$$[m \leq n;\, k = 0,1,\ldots,n-m;$$
$$z \text{ is in the complex plane with a cut along the interval } (-1,1) \text{ on the real axis}]$$
$$\text{ET II 279(26)}$$
