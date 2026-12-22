# Trigonometric Functions
**444** ... **3.773**

**3.773**

1.$^8$
$$\begin{aligned} \int_0^\infty \frac{x^{2\nu}}{(x^2+\beta^2)^{\mu+1}} \sin(ax)\, dx \\ &= \frac{1}{2}\beta^{2\nu-2\mu} a\, \mathbf{B}\left(1+\nu, \mu-\nu\right)\, {}_1F_2\left(\nu+1; \nu+1-\mu, \frac{3}{2}; \frac{\beta^2 a^2}{4}\right) \\ &\quad + \frac{\sqrt{\pi}\, a^{2\mu-2\nu+1}}{4^{\mu-\nu+1}} \frac{\Gamma(\nu-\mu)}{\Gamma\left(\mu-\nu+\frac{3}{2}\right)}\, {}_1F_2\left(\mu+1; \mu-\nu+\frac{3}{2}, \mu-\nu+1; \frac{\beta^2 a^2}{4}\right) \\ &= \frac{\sqrt{\pi}}{2\Gamma(\mu+1)} \beta^{2\nu-2\mu-1} G_{13}^{21}\left(\frac{a^2\beta^2}{4} \;\middle|\; \begin{matrix} -\nu+\frac{1}{2} \\ \mu-\nu+\frac{1}{2}, \frac{1}{2}, 0 \end{matrix}\right) \\ &\quad [a>0, \quad \operatorname{Re}\beta>0, \quad -1<\operatorname{Re}\nu<\operatorname{Re}\mu+1] \quad \text{ET I 71(28)a, ET II 234(17)} \end{aligned}$$

2.$^8$
$$\int_0^\infty \frac{x^{2m+1}\sin(ax)}{(z+x^2)^{n+1}}\, dx = \frac{(-1)^{n+m}}{n!} \cdot \frac{\pi}{2} \frac{d^n}{dz^n}\left(z^m e^{-a\sqrt{z}}\right)$$
$$[a>0, \quad 0\le m\le n, \quad |\arg z|<\pi]$$
ET I 68(39)

3.
$$\int_0^\infty \frac{x^{2m+1}\sin(ax)\, dx}{(\beta^2+x^2)^{n+\frac{1}{2}}} = \frac{(-1)^{m+1}\sqrt{\pi}}{2^n \beta^n \Gamma\left(n+\frac{1}{2}\right)} \frac{d^{2m+1}}{da^{2m+1}}\left[a^n K_n(a\beta)\right]$$
$$[a>0, \quad \operatorname{Re}\beta>0, \quad -1\le m\le n]$$
ET I 67(37)

4.
$$\begin{aligned} \int_0^\infty \frac{x^{2\nu}\cos(ax)\, dx}{(x^2+\beta^2)^{\mu+1}} &= \frac{1}{2}\beta^{2\nu-2\mu-1} \mathbf{B}\left(\nu+\frac{1}{2}, \mu-\nu+\frac{1}{2}\right)\, {}_1F_2\left(\nu+\frac{1}{2}; \nu-\mu+\frac{1}{2}, \frac{1}{2}; \frac{\beta^2 a^2}{4}\right) \\ &\quad + \frac{\sqrt{\pi}\, a^{2\mu-2\nu+1}}{4^{\mu-\nu+1}} \frac{\Gamma\left(\nu-\mu-\frac{1}{2}\right)}{\Gamma(\mu-\nu+1)}\, {}_1F_2\left(\mu+1; \mu-\nu+1, \mu-\nu+\frac{3}{2}; \frac{\beta^2 a^2}{4}\right) \\ &= \frac{\sqrt{\pi}}{2\Gamma(\mu+1)} \beta^{2\nu-2\mu-1} G_{13}^{21}\left(\frac{a^2\beta^2}{4} \;\middle|\; \begin{matrix} -\nu+\frac{1}{2} \\ \mu-\nu+\frac{1}{2}, 0, \frac{1}{2} \end{matrix}\right) \\ &\quad [a>0, \quad \operatorname{Re}\beta>0, \quad -\frac{1}{2}<\operatorname{Re}\nu<\operatorname{Re}\mu+1] \quad \text{ET I 14(29)a, ET II 235(19)} \end{aligned}$$

5.
$$\int_0^\infty \frac{x^{2m}\cos(ax)\, dx}{(z+x^2)^{n+1}} = (-1)^{m+n} \frac{\pi}{2\cdot n!} \cdot \frac{d^n}{dz^n}\left(z^{m-\frac{1}{2}} e^{-a\sqrt{z}}\right)$$
$$[a>0, \quad n+1>m\ge 0, \quad |\arg z|<\pi]$$
ET I 10(28)

6.$^7$
$$\int_0^\infty \frac{x^{2m}\cos(ax)\, dx}{(\beta^2+x^2)^{n+\frac{1}{2}}} = \frac{(-1)^m \sqrt{\pi}}{2^n \beta^n \Gamma\left(n+\frac{1}{2}\right)} \cdot \frac{d^{2m}}{da^{2m}}\left\{a^n K_n(a\beta)\right\}$$
$$[a>0, \quad \operatorname{Re}\beta>0, \quad 0\le m<n+\frac{1}{2}]$$
ET I 14(28)

**3.774**

1.
$$\int_0^\infty \frac{\sin(ax)\, dx}{\sqrt{x^2+b^2}\left(x+\sqrt{x^2+b^2}\right)^\nu} = \frac{\pi}{b^\nu \sin(\nu\pi)}\left[\sin\frac{\nu\pi}{2}\, I_\nu(ab) + \frac{i}{2}\mathbf{J}_\nu(iab) - \frac{i}{2}\mathbf{J}_\nu(-iab)\right]$$
$$[a>0, \quad b>0, \quad \operatorname{Re}\nu>-1]$$
ET I 70(19)
