# Trigonometric Functions
**436** ... **3.756**

**3.756**

1. $$\int_0^\infty \frac{\sin(ax)}{x^{\frac{n}{2}-1}} \prod_{k=2}^{n} \sin(a_k x)\, dx = 0 \qquad \left[ a_k > 0, \quad a > \sum_{k=2}^{n} a_k \right] \qquad \text{ET I 80(22)}$$

2. $$\int_0^\infty x^{\frac{n}{2}-1} \cos(ax) \prod_{k=1}^{n} \cos(a_k x)\, dx = 0 \qquad \left[ a_k > 0, \quad a > \sum_{k=1}^{n} a_k \right] \qquad \text{ET I 22(26)}$$

**3.757**

1.$^{11}$ $$\int_0^\infty \frac{\sin(ax)}{\sqrt{x}}\, dx = \sqrt{\frac{\pi}{2a}} \qquad [a > 0] \qquad \text{BI (177)(1)}$$

2.$^{11}$ $$\int_0^\infty \frac{\cos(ax)}{\sqrt{x}}\, dx = \sqrt{\frac{\pi}{2a}} \qquad [a > 0] \qquad \text{BI (177)(2)}$$

**3.76–3.77 Combinations of trigonometric functions and powers**

**3.761**

1. $$\begin{aligned} \int_0^1 x^{\mu-1} \sin(ax)\, dx &= \frac{-i}{2\mu} \left[ {}_1F_1(\mu;\, \mu+1;\, ia) - {}_1F_1(\mu;\, \mu+1;\, -ia) \right] \\ &\qquad [a > 0, \quad \operatorname{Re} \mu > -1, \quad \mu \neq 0] \qquad \text{ET I 68(2)a} \end{aligned}$$

2.$^{8}$ $$\begin{aligned} \int_u^\infty x^{\mu-1} \sin x\, dx &= \frac{i}{2} \left[ e^{-\frac{\pi}{2} i \mu} \Gamma(\mu, iu) - e^{\frac{\pi}{2} i \mu} \Gamma(\mu, -iu) \right] \\ &\qquad [\operatorname{Re} \mu < 1] \qquad \text{EH II 149(2)} \end{aligned}$$

3. $$\begin{aligned} \int_1^\infty \frac{\sin(ax)}{x^{2n}}\, dx &= \frac{a^{2n-1}}{(2n-1)!} \left[ \sum_{k=1}^{2n-1} \frac{(2n-k-1)!}{a^{2n-k}} \sin\left(a + (k-1)\frac{\pi}{2}\right) + (-1)^n \operatorname{ci}(a) \right] \\ &\qquad [a > 0] \qquad \text{LI (203)(15)} \end{aligned}$$

4. $$\int_0^\infty x^{\mu-1} \sin(ax)\, dx = \frac{\Gamma(\mu)}{a^\mu} \sin \frac{\mu \pi}{2} = \frac{\pi \sec \frac{\mu \pi}{2}}{2 a^\mu \Gamma(1-\mu)} \qquad [a > 0; \quad 0 < |\operatorname{Re} \mu| < 1] \qquad \text{FI II 809a, BI(150)(1)}$$

5.$^{10}$ $$\begin{aligned} \int_0^\pi x^m \sin(nx)\, dx &= \frac{(-1)^{n+1}}{n^{m+1}} \sum_{k=0}^{\lfloor m/2 \rfloor} (-1)^k \frac{m!}{(m-2k)!} (n\pi)^{m-2k} \\ &\quad - (-1)^{\lfloor m/2 \rfloor} \frac{m! \left[ m - 2\left\lfloor \frac{m}{2} \right\rfloor - 1 \right]}{n^{m+1}} \qquad \text{GW(333)(6)} \end{aligned}$$

6.$^{8}$ $$\begin{aligned} \int_0^1 x^{\mu-1} \cos(ax)\, dx &= \frac{1}{2\mu} \left[ {}_1F_1(\mu;\, \mu+1;\, ia) + {}_1F_1(\mu;\, \mu+1;\, -ia) \right] \\ &\qquad [a > 0, \quad \operatorname{Re} \mu > 0] \qquad \text{ET I 11(2)} \end{aligned}$$

7. $$\begin{aligned} \int_u^\infty x^{\mu-1} \cos x\, dx &= \frac{1}{2} \left[ e^{-\frac{\pi}{2} i \mu} \Gamma(\mu, iu) s + e^{\frac{\pi}{2} i \mu} \Gamma(\mu, -iu) \right] \\ &\qquad [\operatorname{Re} \mu < 1] \qquad \text{EH II 149(1)} \end{aligned}$$
