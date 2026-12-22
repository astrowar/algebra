# Struve and trigonometric functions
**755** ... **6.831**

2.$^{6}$
$$\int_0^\infty e^{-\alpha x} \mathbf{L}_{-n-\frac{1}{2}}(\beta x)\, dx = \beta^{n+\frac{1}{2}} \left(\alpha + \sqrt{\alpha^2-\beta^2}\right)^{-n-\frac{1}{2}} \frac{1}{\sqrt{\alpha^2-\beta^2}}$$
$[\operatorname{Re} \alpha > |\operatorname{Re} \beta|]$ ET I 208(26)

3.
$$\int_0^\infty e^{-\alpha x} \mathbf{H}_0(\beta x)\, dx = \frac{2}{\pi} \frac{\ln\left(\frac{\sqrt{\alpha^2+\beta^2}+\beta}{\alpha}\right)}{\sqrt{\alpha^2+\beta^2}}$$
$[\operatorname{Re} \alpha > |\operatorname{Im} \beta|]$ ET II 205(1)

4.
$$\int_0^\infty e^{-\alpha x} \mathbf{L}_0(\beta x)\, dx = \frac{2}{\pi} \frac{\arcsin\left(\frac{\beta}{\alpha}\right)}{\sqrt{\alpha^2+\beta^2}}$$
$[\operatorname{Re} \alpha > |\operatorname{Re} \beta|]$ ET II 207(18)

**6.822**
$$\int_0^\infty e^{(\nu+1)x} \mathbf{H}_\nu(a \sinh x)\, dx = \sqrt{\frac{\pi}{a}} \operatorname{cosec}(\nu\pi) \left[\sinh\left(\frac{a}{2}\right) I_{\nu+\frac{1}{2}}\left(\frac{a}{2}\right) - \cosh\left(\frac{a}{2}\right) I_{-\nu-\frac{1}{2}}\left(\frac{a}{2}\right)\right]$$
$[\operatorname{Re} a > 0, \quad -2 < \operatorname{Re} \nu < 0]$ ET II 385(11)

**6.823**

1.
$$\int_0^\infty x^\lambda e^{-\alpha x} \mathbf{H}_\nu(bx)\, dx = \frac{b^{\nu+1} \Gamma(\lambda+\nu+2)}{2^\nu a^{\lambda+\nu+2} \sqrt{\pi}\, \Gamma\left(\nu+\frac{3}{2}\right)}\, {}_3F_2\left(1, \frac{\lambda+\nu}{2}+1, \frac{\lambda+\nu+3}{2}; \frac{3}{2}, \nu+\frac{3}{2}; -\frac{b^2}{a^2}\right)$$
$[\operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re}(\lambda+\nu) > -2]$ ET II 161(19)

2.
$$\int_0^\infty x^\nu e^{-\alpha x} \mathbf{L}_\nu(\beta x)\, dx = \frac{(2\beta)^\nu \Gamma\left(\nu+\frac{1}{2}\right)}{\sqrt{\pi}\left(\sqrt{\alpha^2-\beta^2}\right)^{2\nu+1}} - \frac{\Gamma(2\nu+1)\left(\frac{\beta}{\alpha}\right)^\nu}{\sqrt{\frac{\pi}{2}}\, \alpha \left(\beta^2-\alpha^2\right)^{\frac{1}{2}\nu+\frac{1}{4}}} P_{-\nu-\frac{1}{2}}^{-\nu-\frac{1}{2}}\left(\frac{\beta}{\alpha}\right)$$
$[\operatorname{Re} \alpha > |\operatorname{Re} \beta|, \quad \operatorname{Re} \nu > -\frac{1}{2}]$ ET I 209(35)a

**6.824**

1.
$$\int_0^\infty t^\nu e^{-at} \mathbf{L}_{2\nu}\left(2\sqrt{t}\right)\, dt = \frac{1}{a^{2\nu+1}} e^{\frac{1}{a}} \Phi\left(\frac{1}{\sqrt{a}}\right)$$ MI 51

2.
$$\int_0^\infty t^\nu e^{-at} \mathbf{L}_{-2\nu}\left(\sqrt{t}\right)\, dt = \frac{1}{\Gamma\left(\frac{1}{2}-2\nu\right) a^{2\nu+1}} e^{\frac{1}{a}} \gamma\left(\frac{1}{2}-2\nu, \frac{1}{a}\right)$$ MI 51

**6.825**
$$\int_0^\infty x^{s-1} e^{-\alpha^2 x^2} \mathbf{H}_\nu(\beta x)\, dx = \frac{\beta^{\nu+1} \Gamma\left(\frac{1}{2}+\frac{s}{2}+\frac{\nu}{2}\right)}{2^{\nu+1} \sqrt{\pi}\, \alpha^{\nu+s+1} \Gamma\left(\nu+\frac{3}{2}\right)}\, {}_2F_2\left(1, \frac{\nu+s+1}{2}; \frac{3}{2}, \nu+\frac{3}{2}; -\frac{\beta^2}{4\alpha^2}\right)$$
$$\left[\operatorname{Re} s > -\operatorname{Re} \nu - 1, \quad |\arg \alpha| < \frac{\pi}{4}\right]$$
ET I 335(51)a, ET II 162(20)

**6.83 Combinations of Struve and trigonometric functions**

**6.831**
$$\begin{aligned} \int_0^\infty x^{-\nu} \sin(ax) \mathbf{H}_\nu(bx)\, dx &= 0 \\ &= \sqrt{\pi} 2^{-\nu} b^{-\nu} \frac{(b^2-a^2)^{\nu-\frac{1}{2}}}{\Gamma\left(\nu+\frac{1}{2}\right)} \end{aligned}$$
$[0 < b < a, \quad \operatorname{Re} \nu > -\frac{1}{2}]$
$[0 < a < b, \quad \operatorname{Re} \nu > -\frac{1}{2}]$
ET II 162(21)
