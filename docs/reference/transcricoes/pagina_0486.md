# Trigonometric functions and powers
**437** ... **3.763**

8. $$\int_1^\infty \frac{\cos(ax)}{x^{2n+1}}\,dx = \frac{a^{2n}}{(2n)!} \left[ \sum_{k=1}^{2n} \frac{(2n-k)!}{a^{2n-k+1}} \cos\left(a + (k-1)\frac{\pi}{2}\right) + (-1)^{n+1} \operatorname{ci}(a) \right]$$
$[a > 0]$
LI (203)(16)

9.$^8$ $$\int_0^\infty x^{\mu-1} \cos(ax)\,dx = \frac{\Gamma(\mu)}{a^\mu} \cos\frac{\mu\pi}{2} = \frac{\pi \operatorname{cosec}\frac{\mu\pi}{2}}{2a^\mu \Gamma(1-\mu)}$$
$[a > 0, \quad 0 < \operatorname{Re}\mu < 1]$
FI II 809a, BI(150)(2)

10. $$\begin{aligned}
\int_0^\pi x^m \cos(nx)\,dx &= \frac{(-1)^n}{n^{m+1}} \sum_{k=0}^{\lfloor(m-1)/2\rfloor} (-1)^k \frac{m!}{(m-2k-1)!} (n\pi)^{m-2k-1} \\
&\quad + (-1)^{\lfloor(m+1)/2\rfloor} \frac{2\lfloor(m+1)/2\rfloor - m}{n^{m+1}} \cdot m!
\end{aligned}$$
GW (333)(7)

11. $$\int_0^{\pi/2} x^m \cos x\,dx = \sum_{k=0}^{\lfloor m/2 \rfloor} (-1)^k \frac{m!}{(m-2k)!} \left(\frac{\pi}{2}\right)^{m-2k} + (-1)^{\lfloor m/2 \rfloor} \left(2\left\lfloor\frac{m}{2}\right\rfloor - m\right) m!$$
GW (333)(9c)

12. $$\int_0^{2n\pi} x^m \cos kx\,dx = -\sum_{j=0}^{m-1} \frac{j!}{k^{j+1}} \binom{m}{j} (2n\pi)^{m-j} \cos\frac{j+1}{2}\pi$$
BI (226)(2)

**3.762**

1. $$\int_0^\infty x^{\mu-1} \sin(ax) \sin(bx)\,dx = \frac{1}{2} \cos\frac{\mu\pi}{2} \Gamma(\mu) \left[|b-a|^{-\mu} - (b+a)^{-\mu}\right]$$
$[a > 0, \quad b > 0, \quad a \neq b, \quad -2 < \operatorname{Re}\mu < 1]$
(for $\mu = 0$, see **3.741** 1, for $\mu = -1$, see **3.741** 3)
BI(149)(7), ET I 321(40)

2. $$\int_0^\infty x^{\mu-1} \sin(ax) \cos(bx)\,dx = \frac{1}{2} \sin\frac{\mu\pi}{2} \Gamma(\mu) \left[(a+b)^{-\mu} + |a-b|^{-\mu} \operatorname{sign}(a-b)\right]$$
$[a > 0, \quad b > 0, \quad |\operatorname{Re}\mu| < 1]$ (for $\mu = 0$ see **3.741** 2) BI(159)(8)a, ET I 321(41)

3. $$\int_0^\infty x^{\mu-1} \cos(ax) \cos(bx)\,dx = \frac{1}{2} \cos\frac{\mu\pi}{2} \Gamma(\mu) \left[(a+b)^{-\mu} + |a-b|^{-\mu}\right]$$
$[a > 0, \quad b > 0, \quad 0 < \operatorname{Re}\mu < 1]$
ET I 20(17)

**3.763**

1. $$\begin{aligned}
\int_0^\infty \frac{\sin(ax)\sin(bx)\sin(cx)}{x^\nu}\,dx &= \frac{1}{4} \cos\frac{\nu\pi}{2} \Gamma(1-\nu) \left\{(c+a-b)^{\nu-1} - (c+a+b)^{\nu-1} \right. \\
&\quad \left. - |c-a+b|^{\nu-1} \operatorname{sign}(a-b-c) + |c-a-b|^{\nu-1} \operatorname{sign}(a+b-c)\right\}
\end{aligned}$$
$[c > 0, \quad 0 < \operatorname{Re}\nu < 4, \quad \nu \neq 1,2,3, \quad a \geq b > 0]$ GW(333)(26a)a, ET I 79(13)
