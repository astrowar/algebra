# Powers of $x$ and binomials and polynomials
**3.264** ... **329**

**3.259**

1.⁶ $$\int_{0}^{1} x^{p-1}(1-x)^{n-1} (1+bx^m)^l \, dx = (n-1)! \sum_{k=0}^{\infty} \binom{l}{k} \frac{b^k \Gamma(p+km)}{\Gamma(p+n+km)}$$
$$[|b| < 1 \text{ unless } l=0,1,2,\ldots; \quad p,n,p+ml > 0] \quad \text{BI (1)(14)}$$

2.¹¹ $$\begin{aligned} \int_{0}^{u} x^{\nu-1}(u-x)^{\mu-1} (x^m+\beta^m)^\lambda \, dx \\ = \beta^{m\lambda} u^{\mu+\nu-1} \operatorname{B}(\mu, \nu) \\ &\times {}_{m+1}F_m\left(-\lambda, \frac{\nu}{m}, \frac{\nu+1}{m}, \ldots, \frac{\nu+m-1}{m}; \frac{\mu+\nu}{m}, \frac{\mu+\nu+1}{m}, \ldots, \frac{\mu+\nu+m-1}{m}; \frac{-u^m}{\beta^m}\right) \end{aligned}$$
$$\left[ \operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0, \quad \left| \arg\left(\frac{u}{\beta}\right) \right| < \frac{\pi}{m} \right] \quad \text{ET II 186(11)}$$

3.¹¹ $$\int_{0}^{\infty} x^{\lambda-1} (1+\alpha x^p)^{-\mu} (1+\beta x^p)^{-\nu} \, dx = \frac{1}{p} \alpha^{-\lambda/p} \operatorname{B}\left(\frac{\lambda}{p}, \mu+\nu-\frac{\lambda}{p}\right) {}_2F_1\left(\nu, \frac{\lambda}{p}; \mu+\nu; 1-\frac{\beta}{\alpha}\right)$$
$$[|\arg \alpha| < \pi, \quad |\arg \beta| < \pi, \quad p > 0, \quad 0 < \operatorname{Re} \lambda < 2 \operatorname{Re}(\mu+\nu)] \quad \text{ET I 312(35)}$$

**3.261**

1.¹¹ $$\operatorname{PV} \int_{0}^{1} \frac{(1-x \cos t) x^{\mu-1} \, dx}{1-2x \cos t + x^2} = \sum_{k=0}^{\infty} \frac{\cos kt}{\mu+k}$$
$$[\operatorname{Re} \mu > 0, \quad t \neq 2n\pi] \quad \text{BI (6)(9)}$$

2. $$\int_{0}^{1} \frac{(x^\nu + x^{-\nu}) \, dx}{1+2x \cos t + x^2} = \frac{\pi \sin \nu t}{\sin t \sin \nu \pi}$$
$$[\nu^2 < 1, \quad t \neq (2n+1)\pi] \quad \text{BI (6)(8)}$$

3. $$\int_{0}^{1} \frac{(x^{1+p} + x^{1-p}) \, dx}{(1+2x \cos t + x^2)^2} = \frac{\pi (p \sin t \cos pt - \cos t \sin pt)}{2 \sin^3 t \sin p\pi}$$
$$[p^2 < 1, \quad t \neq (2n+1)\pi] \quad \text{BI (6)(18)}$$

4. $$\int_{0}^{1} \frac{x^{\mu-1}}{1+2ax \cos t + a^2x^2} \cdot \frac{dx}{(1-x)^\mu} = \frac{\pi \operatorname{cosec} t \operatorname{cosec} \mu\pi}{(1+2a \cos t + a^2)^{\frac{\mu}{2}}} \sin\left(t - \mu \arctan \frac{a \sin t}{1+a \cos t}\right)$$
$$[a > 0, \quad 0 < \operatorname{Re} \mu < 1] \quad \text{BI (6)(21)}$$

**3.262** $$\int_{0}^{\infty} \frac{x^{-p} \, dx}{1+x^3} = \frac{\pi}{3} \operatorname{cosec} \frac{(1-p)\pi}{3}$$
$$[-2 < p < 1] \quad \text{LI (18)(3)}$$

**3.263** $$\int_{0}^{\infty} \frac{x^\nu \, dx}{(x+\gamma)(x^2+\beta^2)} = \frac{\pi}{2(\beta^2+\gamma^2)} \left[ \gamma \beta^{\nu-1} \sec \frac{\nu\pi}{2} + \beta^\nu \operatorname{cosec} \frac{\nu\pi}{2} - 2\gamma^\nu \operatorname{cosec}(\nu\pi) \right]$$
$$[\operatorname{Re} \beta > 0, \quad |\arg \gamma| < \pi, \quad -1 < \operatorname{Re} \nu < 2, \quad \nu \neq 0] \quad \text{ET II 216(7)}$$

**3.264**

1. $$\int_{0}^{\infty} \frac{x^{p-1} \, dx}{(a^2+x^2)(b^2-x^2)} = \frac{\pi}{2} \frac{a^{p-2} + b^{p-2} \cos \frac{p\pi}{2}}{a^2+b^2} \operatorname{cosec} \frac{p\pi}{2}$$
$$[0 < p < 4, \quad a > 0, \quad b > 0] \quad \text{BI (19)(14)}$$
