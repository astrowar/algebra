# Complete System of Orthogonal Step Functions
**810** ... **7.415**

9. $$\int_0^\infty e^{-x} x^{\alpha+\beta} L_m^\alpha(x)\, L_n^\beta(x)\, dx = (-1)^{m+n} (\alpha+\beta)! \binom{\alpha+m}{n} \binom{\beta+n}{m}$$
$$[\operatorname{Re}(\alpha+\beta) > -1]$$ ET II 293(4)

10.$^6$ $$\begin{aligned} \int_0^\infty e^{-bx} x^{2a} \left[L_n^a(x)\right]^2 dx &= \frac{2^{2a} \Gamma\left(a+\frac{1}{2}\right) \Gamma\left(n+\frac{1}{2}\right)}{\pi (n!)^2 b^{2a+1}} \\ &\quad \times F\left(-n, a+\frac{1}{2}; \frac{1}{2}-n; \left(1-\frac{2}{b}\right)^2\right) \Gamma(a+n+1) \end{aligned}$$
$$\left[\operatorname{Re} a > -\frac{1}{2}, \quad \operatorname{Re} b > 0\right]$$ ET I 174(30)

11. $$\int_0^\infty e^{-x} x^{\gamma-1} L_n^\mu(x)\, dx = \frac{\Gamma(\gamma)\Gamma(1+\mu+n-\gamma)}{n!\,\Gamma(1+\mu-\gamma)}$$
$$[\operatorname{Re}\gamma > 0]$$ BU 120(4b)

12. $$\begin{aligned} \int_0^\infty e^{-x\left(s+\frac{a_1+a_2}{2}\right)} x^{\mu+\beta} L_k^\mu(a_1 x)\, L_k^\mu(a_2 x)\, dx &= \frac{\Gamma(1+\mu+\beta)\,\Gamma(1+\mu+k)}{k!\,k!\,\Gamma(1+\mu)} \left\{ \frac{d^k}{dh^k} \left[ \frac{F\left(\frac{1+\mu+\beta}{2}, 1+\frac{\mu+\beta}{2}; 1+\mu; \frac{A^2}{B^2}\right)}{(1-h)^{1+\mu} B^{1+\mu+\beta}} \right] \right\}_{h=0} \\ A^2 &= \frac{4a_1 a_2 h}{(1-h)^2}; \quad B = s + \frac{a_1+a_2}{2}\,\frac{1+h}{1-h} \end{aligned}$$
$$\left[\operatorname{Re}\left(s+\frac{a_1+a_2}{2}\right) > 0, \quad a_1 > 0, \quad a_2 > 0, \quad \operatorname{Re}(\mu+\beta) > -1\right]$$ BU 142(19)

13. $$\begin{aligned} \int_0^\infty \exp\left[-x\left(s+\frac{a_1+a_2}{2}\right)\right] x^\mu L_k^\mu(a_1 x)\, L_k^\mu(a_2 x)\, dx &= \frac{\Gamma(1+\mu+k)}{b_0^{1+\mu+k}} \cdot \frac{b_0^k}{k!} \cdot P_k^{(\mu,0)}\left(\frac{b_1^2}{b_0 b_2}\right) \\ b_0 &= s+\frac{a_1+a_2}{2}, \quad b_1^2 = b_0 b_2 + 2a_1 a_2, \quad b_2 = s-\frac{a_1+a_2}{2} \end{aligned}$$
$$\left[\operatorname{Re}\mu > -1, \quad \operatorname{Re}\left(s+\frac{a_1+a_2}{2}\right) > 0\right]$$
BU 144(22)

**7.415** $$\int_0^1 (1-x)^{\mu-1} x^{\lambda-1} e^{-\beta x} L_n^\alpha(\beta x)\, dx = \frac{\Gamma(\alpha+n+1)}{n!\,\Gamma(\alpha+1)} \operatorname{B}(\lambda,\mu)\, {}_2F_2(\alpha+n+1, \lambda; \alpha+1, \lambda+\mu; -\beta)$$
$$[\operatorname{Re}\lambda > 0, \quad \operatorname{Re}\mu > 0]$$ ET II 193(51)a

**7.416** $$\int_{-\infty}^\infty x^{m-n} \exp\left[-\frac{1}{2}(x-y)^2\right] L_n^{m-n}(x^2)\, dx = \frac{(2\pi)^{1/2}}{n!} i^{n-m} 2^{-\frac{n+m}{2}} H_n\left(\frac{iy}{\sqrt{2}}\right) H_m\left(\frac{iy}{\sqrt{2}}\right)$$
BU 149(15b), ET II 293(8)a

**7.417**

1. $$\int_0^\infty x^{\nu-2n-1} e^{-ax} \sin(bx)\, L_{2n}^{\nu-2n-1}(ax)\, dx = (-1)^n i\, \Gamma(\nu) \frac{b^{2n}\left[(a-ib)^{-\nu} - (a+ib)^{-\nu}\right]}{2(2n)!}$$
$$[b > 0, \quad \operatorname{Re} a > 0, \quad \operatorname{Re}\nu > 2n]$$
ET I 95(12)

2. $$\int_0^\infty x^{\nu-2n-2} e^{-ax} \sin(bx)\, L_{2n+1}^{\nu-2n-2}(ax)\, dx = (-1)^{n+1} \Gamma(\nu) \frac{b^{2n+1}\left[(a+ib)^{-\nu} + (a-ib)^{-\nu}\right]}{2(2n+1)!}$$
$$[b > 0, \quad \operatorname{Re} a > 0, \quad \operatorname{Re}\nu > 2n+1]$$
ET I 95(13)
