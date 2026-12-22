# Trigonometric Functions
**478** ... **3.857**

6. $$\int_0^\infty \frac{\sqrt{\sqrt{\beta^4+x^4}+x^2}}{\sqrt{\beta^4+x^4}} \sin\left(a^2x^2\right)\, dx = \frac{\pi}{2\sqrt{2}} e^{-\frac{a^2\beta^2}{2}} I_0\left(\frac{a^2\beta^2}{2}\right)$$
$$\left[|\arg\beta| < \frac{\pi}{4}\right]$$ ET I 67(33)

**3.857**

1. $$\int_0^\infty \frac{x^2}{R_1R_2} \sqrt{\frac{R_2-R_1}{R_2+R_1}} \sin\left(ax^2\right)\, dx = \frac{1}{2\sqrt{b}}\, K_0(ac) \sin ab$$
$$\left[R_1 = \sqrt{c^2+(b-x^2)^2}, \quad R_2 = \sqrt{c^2+(b+x^2)^2}, \quad a>0, \quad c>0\right]$$ ET I 67(34)

2. $$\int_0^\infty \frac{x^2}{R_1R_2} \sqrt{\frac{R_2+R_1}{R_2-R_1}} \cos\left(ax^2\right)\, dx = \frac{1}{2\sqrt{b}}\, K_0(ac) \cos ab$$
$$\left[R_1 = \sqrt{c^2+(b-x^2)^2}, \quad R_2 = \sqrt{c^2+(b+x^2)^2}, \quad a>0, \quad c>0\right]$$ ET I 10(26)

**3.858**

1. $$\begin{aligned} \int_u^\infty \frac{\left(x^2+\sqrt{x^4-u^4}\right)^\nu + \left(x^2-\sqrt{x^4-u^4}\right)^\nu}{\sqrt{x^4-u^4}} \sin\left(a^2x^2\right)\, dx \\ &= -\frac{a}{4} \sqrt{\frac{\pi^3}{a}}\, u^{2\nu} \left[ J_{\frac14+\frac\nu2}\left(\frac{a^2u^2}{2}\right) Y_{\frac14-\frac\nu2}\left(\frac{a^2u^2}{2}\right) + J_{\frac14-\frac\nu2}\left(\frac{a^2u^2}{2}\right) Y_{\frac14+\frac\nu2}\left(\frac{a^2u^2}{2}\right) \right] \\ &\qquad \left[\operatorname{Re}\nu < \frac32\right] \end{aligned}$$ ET I 71(25)

2. $$\begin{aligned} \int_u^\infty \frac{\left(x^2+\sqrt{x^4-u^4}\right)^\nu + \left(x^2-\sqrt{x^4-u^4}\right)^\nu}{\sqrt{x^4-u^4}} \cos\left(a^2x^2\right)\, dx \\ &= -\frac{a}{4} \sqrt{\frac{\pi^3}{a}}\, u^{2\nu} \left[ J_{-\frac14+\frac\nu2}\left(\frac{a^2u^2}{2}\right) Y_{-\frac14-\frac\nu2}\left(\frac{a^2u^2}{2}\right) + J_{-\frac14-\frac\nu2}\left(\frac{a^2u^2}{2}\right) Y_{-\frac14+\frac\nu2}\left(\frac{a^2u^2}{2}\right) \right] \\ &\qquad \left[\operatorname{Re}\nu < \frac32\right] \end{aligned}$$ ET I 13(26)

**3.859** $$\int_0^\infty \left[\cos\left(x^{2^n}\right) - \frac{1}{1+x^{2^{n+1}}}\right] \frac{dx}{x} = -\frac{1}{2^n} C$$ BI (173)(24)

**3.861**

1. $$\int_0^\infty \sin^{2n+1}\left(ax^2\right) \frac{dx}{x^{2m}} = \pm \frac{\sqrt{\pi}\, a^{m-\frac12}}{2^{2n-m+\frac12} (2m-1)!!} \sum_{k=1}^{n+1} (-1)^{k-1} \binom{2n+1}{n+k} (2k-1)^{m-\frac12}$$
$$\left[\begin{aligned} &\text{the } + \text{ sign is taken when } m \equiv 0 \pmod 4 \text{ or } m \equiv 1 \pmod 4, \\ &\text{the } - \text{ sign is taken when } m \equiv 2 \pmod 4 \text{ or } m \equiv 3 \pmod 4 \end{aligned}\right]$$ BI (177)(19)a

2. $$\int_0^\infty \sin^{2n}\left(ax^2\right) \frac{dx}{x^{2m}} = \pm \frac{\sqrt{\pi}\, a^{m-\frac12}}{2^{2n-2m+1} (2m-1)!!} \sum_{k=1}^{n} (-1)^k \binom{2n}{n+k} k^{m-\frac12}$$
$$\left[\begin{aligned} &\text{the } + \text{ sign is taken when } m \equiv 0 \pmod 4 \text{ or } m \equiv 3 \pmod 4, \\ &\text{the } - \text{ sign is taken when } m \equiv 2 \pmod 4 \text{ or } m \equiv 1 \pmod 4 \end{aligned}\right]$$ BI (177)(18)a, LI (177)(18)

**3.862** $$\begin{aligned} \int_0^\infty \left[\cos\left(ax^2\sqrt{n}\right) + \sin\left(ax^2\sqrt{n}\right)\right] \left(\frac{\sin^2 x}{x^2}\right)^n dx \\ &= \frac{\sqrt{\pi}}{(2n-1)!!\sqrt{2}} \sum_{k=0}^{n} (-1)^k \binom{n}{k} \left(n-2k+a\sqrt{n}\right)^{n-\frac12} \\ &\qquad \left[a > \sqrt{n} > 0\right] \end{aligned}$$ BI (178)(9)
