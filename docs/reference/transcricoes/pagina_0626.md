# Logarithms, exponentials, and powers
**577** ... **4.364**

4.<sup>7</sup>
$$\begin{aligned} \int_0^\infty x^{\nu-1} e^{-\mu x} (\ln x)^4\, dx &= \frac{\Gamma(\nu)}{\nu} \Big\{ [\psi(\nu) - \ln\mu]^4 + 6\,\zeta(2,\nu)\,[\psi(\nu) - \ln\mu]^2 \\ &\qquad - 8\,\zeta(3,\nu)\,[\psi(\nu) - \ln\mu] + 3\,[\zeta(2,\nu)]^2 + 6\,\zeta(4,\nu) \Big\} \end{aligned}$$
$[\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > 0]$

5.<sup>3</sup>
$$\int_0^\infty x^{\nu-1} e^{-\mu x} (\ln x)^n\, dx = \frac{\partial^n}{\partial\nu^n} \{\mu^{-\nu} \Gamma(\nu)\}$$
$[n = 0, 1, 2, \ldots]$

**4.359**

1. $$\int_0^\infty e^{-\mu x} \frac{x^{p-1} - x^{q-1}}{\ln x}\, dx = \frac{1}{\mu} [\lambda(\mu, p-1) - \lambda(\mu, q-1)]$$
$[\operatorname{Re}\mu > 0,\quad p > 0,\quad q > 0]$ MI 27

2.<sup>11</sup> $$\int_0^1 e^{\mu x} \frac{x^{p-1} - x^{q-1}}{\ln x}\, dx = \sum_{k=0}^\infty \frac{\mu^k}{k!} \ln\frac{p+k}{q+k}$$
$[p > 0,\quad q > 0]$ BI (352)(9)

**4.361**

1. $$\int_0^\infty \frac{(x+1)e^{-\mu x}}{\pi^2 + (\ln x)^2}\, dx = \nu'(\mu) - \nu''(\mu)$$
$[\operatorname{Re}\mu > 0]$ MI 27

2. $$\int_0^\infty \frac{e^{-\mu x}\, dx}{x\left[\pi^2 + (\ln x)^2\right]} = e^\mu - \nu(\mu)$$
$[\operatorname{Re}\mu > 0]$ MI 27

**4.362**

1. $$\int_0^1 x e^x \ln(1-x)\, dx = 1 - e$$ BI (352)(5)a

2. $$\int_1^\infty e^{-\mu x} \ln(2x-1)\, \frac{dx}{x} = \frac{1}{2} \left[\operatorname{Ei}\left(-\frac{\mu}{2}\right)\right]^2$$
$[\operatorname{Re}\mu > 0]$ ET I 148(8)

**4.363**

1. $$\begin{aligned} \int_0^\infty e^{-\mu x} \ln(a+x) \frac{\mu(x+a)\ln(x+a) - 2}{x+a}\, dx &= \frac{1}{4} \int_0^\infty e^{-\mu x} \ln^2(a-x) \frac{\mu(x-a)\ln^2(x-a) - 4}{x-a}\, dx = (\ln a)^2 \end{aligned}$$
$[\operatorname{Re}\mu > 0,\quad a > 0]$ BI (354)(4, 5)

2. $$\int_0^1 x(1-x)(2-x) e^{-(1-x)^2} \ln(1-x)\, dx = \frac{1-e}{4e}$$ BI (352)(4)

**4.364**

1. $$\int_0^\infty e^{-\mu x} \ln[(x+a)(x+b)] \frac{dx}{x+a+b} = e^{(a+b)\mu} \{\operatorname{Ei}(-a\mu)\operatorname{Ei}(-b\mu) - \ln(ab)\operatorname{Ei}[-(a+b)\mu]\}$$
$[a > 0,\quad b > 0,\quad \operatorname{Re}\mu > 0]$ BI (354)(11)
