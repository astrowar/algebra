# Exponential Functions
**346** ... **3.372**

**3.372** $$\int_0^\infty x^{n-\frac{1}{2}}(2+x)^{n-\frac{1}{2}} e^{-px}\, dx = \frac{(2n-1)!!}{p^n} e^p K_n(p) \qquad [p>0,\quad n=0,1,2,\ldots] \qquad \text{GW (312)(8)}$$

**3.373** $$\int_0^\infty \left[\left(x+\sqrt{x^2+\beta^2}\right)^n + \left(x-\sqrt{x^2+\beta^2}\right)^n\right] e^{-\mu x}\, dx = 2\beta^{n+1} O_n(\beta\mu)$$
$$[\operatorname{Re}\mu > 0] \qquad \text{WA 05(1)}$$

**3.374**

1. $$\int_0^\infty \frac{\left(x+\sqrt{1+x^2}\right)^n}{\sqrt{1+x^2}} e^{-\mu x}\, dx = \frac{1}{2}\left[S_n(\mu) - \pi \mathbf{E}_n(\mu) - \pi Y_n(\mu)\right]$$
$$[\operatorname{Re}\mu > 0] \qquad \text{ET I 37(35)}$$

2. $$\int_0^\infty \frac{\left(x-\sqrt{1+x^2}\right)^n}{\sqrt{1+x^2}} e^{-\mu x}\, dx = -\frac{1}{2}\left[S_n(\mu) + \pi \mathbf{E}_n(\mu) + \pi Y_n(\mu)\right]$$
$$[\operatorname{Re}\mu > 0] \qquad \text{ET I 137(36)}$$

**3.38–3.39 Combinations of exponentials and arbitrary powers**

**3.381**

1. $$\int_0^u x^{\nu-1} e^{-\mu x}\, dx = \mu^{-\nu} \gamma(\nu, \mu u) \qquad [\operatorname{Re}\nu > 0] \qquad \text{EH I 266(22), EH II 133(1)}$$

2. $$\begin{aligned} \int_0^u x^{p-1} e^{-x}\, dx &= \sum_{k=0}^\infty (-1)^k \frac{u^{p+k}}{k!(p+k)} \\ &= e^{-u} \sum_{k=0}^\infty \frac{u^{p+k}}{p(p+1)\ldots(p+k)} \end{aligned}$$
$$\text{AD 6.705}$$

3.$^8$ $$\int_u^\infty x^{\nu-1} e^{-\mu x}\, dx = \mu^{-\nu} \Gamma(\nu, \mu u) \qquad [u>0,\quad \operatorname{Re}\mu > 0]$$
$$\text{EH I 256(21), EH II 133(2)}$$

4. $$\int_0^\infty x^{\nu-1} e^{-\mu x}\, dx = \frac{1}{\mu^\nu} \Gamma(\nu) \qquad [\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > 0] \qquad \text{FI II 779}$$

5. $$\int_0^\infty x^{\nu-1} e^{-(p+iq)x}\, dx = \Gamma(\nu)\, (p^2+q^2)^{-\frac{\nu}{2}} \exp\left(-i\nu \arctan \frac{q}{p}\right)$$
$$[p>0,\quad \operatorname{Re}\nu > 0 \text{ and } p=0,\quad 0 < \operatorname{Re}\nu < 1] \qquad \text{EH I 12(32)}$$

6. $$\int_u^\infty \frac{e^{-x}}{x^\nu}\, dx = u^{-\frac{\nu}{2}} e^{-\frac{u}{2}}\, W_{-\frac{\nu}{2},\, \frac{(1-\nu)}{2}}(u) \qquad [u>0] \qquad \text{WH}$$

7. $$\int_0^\infty x^{k-1} e^{i\mu x}\, dx = \frac{\Gamma(k)}{(-i\mu)^k} \qquad [0 < \operatorname{Re}(k) < 1,\quad \mu \neq 0]$$
$$\text{GH2 62 (313.14)}$$

8.* $$\int_0^u x^m e^{-\beta x^n}\, dx = \frac{\gamma(\nu, \beta u^n)}{n\beta^\nu} \quad \nu = \frac{m+1}{n} \qquad [u>0,\quad \operatorname{Re}\nu > 0,\quad \operatorname{Re} n > 0,\quad \operatorname{Re}\beta > 0]$$

9.* $$\int_u^\infty x^m e^{-\beta x^n}\, dx = \frac{\Gamma(\nu, \beta u^n)}{n\beta^\nu} \quad \nu = \frac{m+1}{n} \qquad [u>0,\quad \operatorname{Re}\nu > 0,\quad \operatorname{Re} n > 0,\quad \operatorname{Re}\beta > 0]$$
