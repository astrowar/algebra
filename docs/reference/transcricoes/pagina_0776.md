# Bessel and trigonometric functions and powers
**727** ... **6.693**

6. $$\int_0^\infty \cos\left(ax^2\right) J_1(bx)\, dx = \frac{2}{b}\sin^2\left(\frac{b^2}{8a}\right) \qquad [a>0,\quad b>0] \qquad \text{ET II 20(20)}$$

7. $$\int_0^\infty \sin^2\left(ax^2\right) J_1(bx)\, dx = \frac{1}{2b}\cos\left(\frac{b^2}{8a}\right) \qquad [a>0,\quad b>0] \qquad \text{ET II 19(17)}$$

**6.687** $$\begin{aligned} \int_0^\infty \cos\left(\frac{x^2}{2a}\right) K_{2\nu}\left(xe^{i\frac{\pi}{4}}\right) K_{2\nu}\left(xe^{-i\frac{\pi}{4}}\right) dx &= \frac{\Gamma\left(\frac{1}{4}+\nu\right)\Gamma\left(\frac{1}{4}-\nu\right)\sqrt{\pi}}{8\sqrt{a}}\, W_{\frac{1}{4},\nu}\left(ae^{i\frac{\pi}{2}}\right) W_{\frac{1}{4},\nu}\left(ae^{-i\frac{\pi}{2}}\right) \\ &\quad [a>0,\quad |\operatorname{Re}\nu|<\frac{1}{4}] \qquad \text{ET II 372(1)} \end{aligned}$$

**6.688**

1. $$\begin{aligned} \int_0^{\frac{\pi}{2}} J_\nu(\mu z\sin t)\cos(\mu x\cos t)\, dt &= \frac{\pi}{2} J_{\frac{\nu}{2}}\left(\mu\frac{\sqrt{x^2+z^2}+x}{2}\right) J_{\frac{\nu}{2}}\left(\mu\frac{\sqrt{x^2+z^2}-x}{2}\right) \\ &\quad [\operatorname{Re}\nu>-1,\quad \operatorname{Re}z>0] \qquad \text{MO 46} \end{aligned}$$

2. $$\int_0^{\frac{\pi}{2}} (\sin x)^{\nu+1}\cos(\beta\cos x)\, J_\nu(\alpha\sin x)\, dx = 2^{-\frac{1}{2}}\sqrt{\pi}\,\alpha^\nu\left(\alpha^2+\beta^2\right)^{-\frac{1}{2}\nu-\frac{1}{4}} J_{\nu+\frac{1}{2}}\left[\left(\alpha^2+\beta^2\right)^{\frac{1}{2}}\right]$$
$$[\operatorname{Re}\nu>-1] \qquad \text{ET II 361(19)}$$

3. $$\int_0^{\frac{\pi}{2}} \cos\left[(z-\zeta)\cos\theta\right] J_{2\nu}\left[2\sqrt{z\zeta}\sin\theta\right] d\theta = \frac{\pi}{2} J_\nu(z) J_\nu(\zeta)$$
$$[\operatorname{Re}\nu>-\frac{1}{2}] \qquad \text{EH II 47(8)}$$

**6.69–6.74 Combinations of Bessel and trigonometric functions and powers**

**6.691** $$\int_0^\infty x\sin(bx)\, K_0(ax)\, dx = \frac{\pi b}{2}\left(a^2+b^2\right)^{-\frac{3}{2}} \qquad [\operatorname{Re}a>0,\quad b>0] \qquad \text{ET I 105(47)}$$

**6.692**

1. $$\begin{aligned} \int_0^\infty x\, K_\nu(ax)\, I_\nu(bx)\sin(cx)\, dx &= -\frac{1}{2}(ab)^{-\frac{3}{2}}c\left(u^2-1\right)^{-\frac{1}{2}} Q_{\nu-\frac{1}{2}}^1(u), \qquad u=(2ab)^{-1}\left(a^2+b^2+c^2\right) \\ &\quad [\operatorname{Re}a>|\operatorname{Re}b|,\quad c>0,\quad \operatorname{Re}\nu>-\frac{3}{2}] \qquad \text{ET I 106(54)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x\, K_\nu(ax)\, K_\nu(bx)\sin(cx)\, dx &= \frac{\pi}{4}(ab)^{-\frac{3}{2}}c\left(u^2-1\right)^{-\frac{1}{2}} \Gamma\left(\frac{3}{2}+\nu\right)\Gamma\left(\frac{3}{2}-\nu\right) P_{\nu-\frac{1}{2}}^{-1}(u) \\ &\quad u=(2ab)^{-1}\left(a^2+b^2+c^2\right) \qquad [\operatorname{Re}(a+b)>0,\quad c>0,\quad |\operatorname{Re}\nu|<\frac{3}{2}] \qquad \text{ET I 107(61)} \end{aligned}$$

**6.693**

1. $$\begin{aligned} \int_0^\infty J_\nu(\alpha x)\sin\beta x\,\frac{dx}{x} &= \frac{1}{\nu}\sin\left(\nu\arcsin\frac{\beta}{\alpha}\right) \qquad [\beta\le\alpha] \\ &= \frac{\alpha^\nu\sin\frac{\nu\pi}{2}}{\nu\left(\beta+\sqrt{\beta^2-\alpha^2}\right)^\nu} \qquad [\beta\ge\alpha] \\ &\quad [\operatorname{Re}\nu>-1] \qquad \text{WA 443(2)} \end{aligned}$$
