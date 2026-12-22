# Bessel Functions
**740** ... **6.732**

2.$^{10}$
$$\begin{aligned}
\int_0^\infty x \cos\left(ax^2\right) J_\nu\left(bx^2\right) J_{2\nu}(2cx)\, dx \\
&= \frac{1}{2\sqrt{b^2 - a^2}} \cos\left(\frac{ac^2}{b^2 - a^2}\right) J_\nu\left(\frac{bc^2}{b^2 - a^2}\right) \qquad \left[0 < a < b, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \\
&= \frac{1}{2\sqrt{a^2 - b^2}} \sin\left(\frac{ac^2}{a^2 - b^2}\right) J_\nu\left(\frac{bc^2}{a^2 - b^2}\right) \qquad \left[0 < b < a, \quad \operatorname{Re}\nu > -\frac{1}{2}\right]
\end{aligned}$$
ET II 356(42)a

**6.732** $$\int_0^\infty x^2 \cos\left(\frac{x^2}{2a}\right) Y_1(x) K_1(x)\, dx = -a^3 K_0(a) \qquad [a > 0]$$ ET II 371(52)

**6.733**

1. $$\int_0^\infty \sin\left(\frac{a}{2x}\right) [\sin x\, J_0(x) + \cos x\, Y_0(x)]\, \frac{dx}{x} = \pi J_0\left(\sqrt{a}\right) Y_0\left(\sqrt{a}\right)$$
$$[a > 0]$$ ET II 346(51)

2. $$\int_0^\infty \cos\left(\frac{a}{2x}\right) [\sin x\, Y_0(x) - \cos x\, J_0(x)]\, \frac{dx}{x} = \pi J_0\left(\sqrt{a}\right) Y_0\left(\sqrt{a}\right)$$
$$[a > 0]$$ ET II 347(52)

3. $$\int_0^\infty x \sin\left(\frac{a}{2x}\right) K_0(x)\, dx = \frac{\pi a}{2} J_1\left(\sqrt{a}\right) K_1\left(\sqrt{a}\right) \qquad [a > 0]$$ ET II 368(34)

4. $$\int_0^\infty x \cos\left(\frac{a}{2x}\right) K_0(x)\, dx = -\frac{\pi a}{2} Y_1\left(\sqrt{a}\right) K_1\left(\sqrt{a}\right) \qquad [a > 0]$$ ET II 369(35)

**6.734**
$$\begin{aligned}
\int_0^\infty \cos\left(a\sqrt{x}\right) K_\nu(bx)\, \frac{dx}{\sqrt{x}} \\
&= \frac{\pi}{2\sqrt{b}} \sec(\nu\pi) \left[ D_{\nu - \frac{1}{2}}\left(\frac{a}{\sqrt{2b}}\right) D_{-\nu - \frac{1}{2}}\left(-\frac{a}{\sqrt{2b}}\right) + D_{\nu - \frac{1}{2}}\left(-\frac{a}{\sqrt{2b}}\right) D_{-\nu - \frac{1}{2}}\left(\frac{a}{\sqrt{2b}}\right) \right] \\
&\qquad \left[\operatorname{Re} b > 0, \quad |\operatorname{Re} \nu| < \frac{1}{2}\right]
\end{aligned}$$
ET II 132(27)

**6.735**

1. $$\int_0^\infty x^{1/4} \sin\left(2a\sqrt{x}\right) J_{-\frac{1}{4}}(x)\, dx = \sqrt{\pi} a^{3/2} J_{\frac{3}{4}}\left(a^2\right) \qquad [a > 0]$$ ET II 341(10)

2. $$\int_0^\infty x^{1/4} \cos\left(2a\sqrt{x}\right) J_{\frac{1}{4}}(x)\, dx = \sqrt{\pi} a^{3/2} J_{-\frac{3}{4}}\left(a^2\right) \qquad [a > 0]$$ ET II 341(12)

3. $$\int_0^\infty x^{1/4} \sin\left(2a\sqrt{x}\right) J_{\frac{3}{4}}(x)\, dx = \sqrt{\pi} a^{3/2} J_{-\frac{1}{4}}\left(a^2\right) \qquad [a > 0]$$ ET II 341(11)

4. $$\int_0^\infty x^{1/4} \cos\left(2a\sqrt{x}\right) J_{-\frac{3}{4}}(x)\, dx = \sqrt{\pi} a^{3/2} J_{\frac{1}{4}}\left(a^2\right) \qquad [a > 0]$$ ET II 341(13)

**6.736**

1.$^{11}$ $$\int_0^\infty x^{-1/2} \sin x \cos\left(4a\sqrt{x}\right) J_0(x)\, dx = -2^{-3/2}\sqrt{\pi} \left[ \cos\left(a^2 - \frac{\pi}{4}\right) J_0\left(a^2\right) - \sin\left(a^2 - \frac{\pi}{4}\right) Y_0\left(a^2\right) \right]$$
$$[a > 0]$$ ET II 341(18)

2. $$\int_0^\infty x^{-1/2} \cos x \cos\left(4a\sqrt{x}\right) J_0(x)\, dx = -2^{-3/2}\sqrt{\pi} \left[ \sin\left(a^2 - \frac{\pi}{4}\right) J_0\left(a^2\right) + \cos\left(a^2 - \frac{\pi}{4}\right) Y_0\left(a^2\right) \right]$$
$$[a > 0]$$ ET II 342(22)
