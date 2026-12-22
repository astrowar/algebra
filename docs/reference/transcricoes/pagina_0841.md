# Associated Legendre Functions
**792** ... **7.233**

2. $$\int_{-1}^{1} (1-x)^{a-1}(1+x)^{b-1}\, P_n(x)\, dx = \frac{2^{a+b-1}\, \Gamma(a)\, \Gamma(b)}{\Gamma(a+b)}\; {}_3F_2(-n,\, 1+n,\, a;\, 1,\, a+b;\, 1)$$
$$[\operatorname{Re} a > 0,\quad \operatorname{Re} b > 0] \qquad \text{ET II 276(6)}$$

3. $$\int_{0}^{1} (1-x)^{\mu-1}\, P_n(1-\gamma x)\, dx = \frac{\Gamma(\mu)\, n!}{\Gamma(\mu+n+1)}\, P_n^{(\mu,\,-\mu)}(1-\gamma)$$
$$[\operatorname{Re} \mu > 0] \qquad \text{ET II 190(37)a}$$

4. $$\int_{0}^{1} (1-x)^{\mu-1} x^{\nu-1}\, P_n(1-\gamma x)\, dx = \frac{\Gamma(\mu)\, \Gamma(\nu)}{\Gamma(\mu+\nu)}\; {}_3F_2\left(-n,\, n+1,\, \nu;\, 1,\, \mu+\nu;\, \frac{1}{2}\gamma\right)$$
$$[\operatorname{Re} \mu > 0,\quad \operatorname{Re} \nu > 0] \qquad \text{ET II 190(38)}$$

**7.233** $$\int_{0}^{1} x^{2\mu-1}\, P_n\left(1-2x^2\right)\, dx = \frac{(-1)^n\, [\Gamma(\mu)]^2}{2\, \Gamma(\mu+n+1)\, \Gamma(\mu-n)}$$
$$[\operatorname{Re} \mu > 0] \qquad \text{ET II 278(22)}$$

**7.24 Combinations of Legendre polynomials and other elementary functions**

**7.241** $$\begin{aligned} \int_{0}^{\infty} P_n(1-x)\, e^{-ax}\, dx &= e^{-a} a^n \left(\frac{1}{a}\frac{d}{da}\right)^n \left(\frac{e^a}{a}\right) \\ &= a^n \left(1+\frac{1}{2}\frac{d}{da}\right)^n \left(\frac{1}{a^{n+1}}\right) \end{aligned}$$
$$[\operatorname{Re} a > 0] \qquad \text{ET I 171(2)}$$

**7.242** $$\int_{0}^{\infty} P_n\left(e^{-x}\right) e^{-ax}\, dx = \frac{(a-1)(a-2)\cdots(a-n+1)}{(a+n)(a+n-2)\cdots(a-n+2)}$$
$$[n \geq 2,\quad \operatorname{Re} a > 0] \qquad \text{ET I 171(3)}$$

**7.243**

1. $$\int_{0}^{\infty} P_{2n}(\cosh x)\, e^{-ax}\, dx = \frac{(a^2-1^2)(a^2-3^2)\cdots\left[a^2-(2n-1)^2\right]}{a\,(a^2-2^2)(a^2-4^2)\cdots\left[a^2-(2n)^2\right]}$$
$$[\operatorname{Re} a > 2n] \qquad \text{ET I 171(6)}$$

2. $$\int_{0}^{\infty} P_{2n+1}(\cosh x)\, e^{-ax}\, dx = \frac{a\,(a^2-2^2)(a^2-4^2)\cdots\left[a^2-(2n)^2\right]}{(a^2-1)(a^2-3^2)\cdots\left[a^2-(2n+1)^2\right]}$$
$$[\operatorname{Re} a > 2n+1] \qquad \text{ET I 171(7)}$$

3. $$\int_{0}^{\infty} P_{2n}(\cos x)\, e^{-ax}\, dx = \frac{(a^2+1^2)(a^2+3^2)\cdots\left[a^2+(2n-1)^2\right]}{a\,(a^2+2^2)(a^2+4^2)\cdots\left[a^2+(2n)^2\right]}$$
$$[\operatorname{Re} a > 0] \qquad \text{ET I 171(4)}$$

4. $$\int_{0}^{\infty} P_{2n+1}(\cos x)\, e^{-ax}\, dx = \frac{a\,(a^2+2^2)(a^2+4^2)\cdots\left[a^2+(2n)^2\right]}{(a^2+1^2)(a^2+3^2)\cdots\left[a^2+(2n+1)^2\right]}$$
$$[\operatorname{Re} a > 0] \qquad \text{ET I 171(5)}$$

5.$^{11}$ $$\int_{-1}^{1} e^{ix\alpha}\, P_n(x)\, dx = i^n \sqrt{\frac{2\pi}{\alpha}}\; J_{n+\frac{1}{2}}(\alpha)$$
$$[n = 0,\, 1,\, 2,\, \ldots,\quad a > 0] \qquad \text{GH2 24 (171.10)}$$
