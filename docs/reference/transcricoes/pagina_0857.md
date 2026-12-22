# Complete System of Orthogonal Step Functions
**808** ... **7.392**

**7.392**

1. $$\int_0^1 x^{\lambda-1}(1-x)^{\mu-1} P_n^{(\alpha,\beta)}(1-\gamma x)\,dx = \frac{\Gamma(\alpha+n+1)\,\Gamma(\lambda)\,\Gamma(\mu)}{n!\,\Gamma(\alpha+1)\,\Gamma(\lambda+\mu)}\;{}_3F_2\left(-n,\,n+\alpha+\beta+1,\,\lambda;\,\alpha+1,\,\lambda+\mu;\,\frac{1}{2}\gamma\right)$$
$$[\operatorname{Re}\lambda>0,\quad\operatorname{Re}\mu>0]\qquad\text{ET II 192(46)a}$$

2. $$\int_0^1 x^{\lambda-1}(1-x)^{\mu-1} P_n^{(\alpha,\beta)}(\gamma x-1)\,dx = (-1)^n\,\frac{\Gamma(\beta+n+1)\,\Gamma(\lambda)\,\Gamma(\mu)}{n!\,\Gamma(\beta+1)\,\Gamma(\lambda+\mu)}\;{}_3F_2\left(-n,\,n+\alpha+\beta+1,\,\lambda;\,\beta+1,\,\lambda+\mu;\,\frac{1}{2}\gamma\right) a$$
$$[\operatorname{Re}\lambda>0,\quad\operatorname{Re}\mu>0]\qquad\text{ET II 192(47)a}$$

3. $$\int_0^1 x^{\alpha}(1-x)^{\mu-1} P_n^{(\alpha,\beta)}(1-\gamma x)\,dx = \frac{\Gamma(\alpha+n+1)\,\Gamma(\mu)}{\Gamma(\alpha+\mu+n+1)}\,P_n^{(\alpha+\mu,\beta-\mu)}(1-\gamma)$$
$$[\operatorname{Re}\alpha>-1,\quad\operatorname{Re}\mu>0]\qquad\text{ET II 191(43)a}$$

4. $$\int_0^1 x^{\beta}(1-x)^{\mu-1} P_n^{(\alpha,\beta)}(\gamma x-1)\,dx = \frac{\Gamma(\beta+n+1)\,\Gamma(\mu)}{\Gamma(\beta+\mu+n+1)}\,P_n^{(\alpha-\mu,\beta+\mu)}(\gamma-1)$$
$$[\operatorname{Re}\beta>-1,\quad\operatorname{Re}\mu>0]\qquad\text{ET II 191(44)a}$$

**7.393**

1. $$\int_0^1 (1-x^2)^{\nu}\,\sin bx\;P_{2n+1}^{(\nu,\nu)}(x)\,dx = \frac{(-1)^n\sqrt{\pi}\,\Gamma(2n+\nu+2)\,J_{2n+\nu+\frac{3}{2}}(b)}{2^{\frac{1}{2}-\nu}\,(2n+1)!\,b^{\nu+\frac{1}{2}}}$$
$$[b>0,\quad\operatorname{Re}\nu>-1]\qquad\text{ET I 94(5)}$$

2. $$\int_0^1 (1-x^2)^{\nu}\,\cos bx\;P_{2n}^{(\nu,\nu)}(x)\,dx = \frac{(-1)^n\,2^{\nu-\frac{1}{2}}\sqrt{\pi}\,\Gamma(2n+\nu+1)\,J_{2n+\nu+\frac{1}{2}}(b)}{(2n)!\,b^{\nu+\frac{1}{2}}}$$
$$[b>0,\quad\operatorname{Re}\nu>-1]\qquad\text{ET I 38(4)}$$

**7.41–7.42 Laguerre polynomials**

**7.411**

1. $$\int_0^t L_n(x)\,dx = L_n(t) - L_{n+1}(t)/(n+1)\qquad\text{MO 110}$$

2. $$\int_0^t L_n^{\alpha}(x)\,dx = L_n^{\alpha}(t) - L_{n+1}^{\alpha}(t) - \binom{n+\alpha}{n} + \binom{n+1+\alpha}{n+1}\qquad\text{EH II 189(16)a}$$

3. $$\int_0^t L_{n-1}^{\alpha+1}(x)\,dx = -\,L_n^{\alpha}(t) + \binom{n+\alpha}{n}\qquad\text{EH II 189(15)a}$$

4. $$\int_0^t L_m(x)\,L_n(t-x)\,dx = L_{m+n}(t) - L_{m+n+1}(t)\qquad\text{EH II 191(31)}$$

5. $$\sum_{k=0}^{\infty}\left[\int_0^t \frac{L_k(x)}{k!}\,dx\right]^2 = e^t - 1\qquad [t\ge 0]\qquad\text{MO 110}$$
