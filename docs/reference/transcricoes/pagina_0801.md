# Bessel Functions
**752** ... **6.795**

**6.795**

1. $$\int_0^\infty \cos(bx)\, K_{ix}(a)\, dx = \frac{\pi}{2} e^{-a \cosh b} \qquad \left[|\operatorname{Im} b| < \frac{\pi}{2}, \quad a > 0\right]$$
EH II 55(46), ET II 175(2)

2. $$\int_0^\infty J_x(ax)\, J_{-x}(ax)\, \cos(\pi x)\, dx = \frac{1}{4}\left(1 - a^2\right)^{-1/2} \qquad [|a| < 1]$$
ET II 380(4)

3. $$\int_0^\infty x \sin(ax)\, K_{ix}(b)\, dx = \frac{\pi b}{2} \sinh a \exp(-b \cosh a) \qquad \left[|\operatorname{Im} a| < \frac{\pi}{2}, \quad b > 0\right]$$
ET II 175(1)

4. $$\begin{aligned} \int_{-\infty}^{-\infty} \frac{\sin[(\nu + ix)\pi]}{n + \nu + ix}\, K_{\nu+ix}(a)\, K_{\nu-ix}(b)\, dx &= \pi^2 I_n(a)\, K_{n+2\nu}(b) \qquad [0 < a < b;\quad n = 0, 1, \ldots] \\ &= \pi^2 K_{n+2\nu}(a)\, I_n(b) \qquad [0 < b < a;\quad n = 0, 1, \ldots] \end{aligned}$$
ET II 382(25)

5. $$\int_0^\infty x \sin\left(\frac{1}{2}\pi x\right) K_{\frac{1}{2}ix}(a)\, K_{ix}(b)\, dx = \frac{\pi^{3/2} b}{\sqrt{2a}} \exp\left(-a - \frac{b^2}{8a}\right)$$
$$\left[|\operatorname{arg} a| < \frac{\pi}{2}, \quad b > 0\right]$$
ET II 175(6)

**6.796**

1. $$\int_{-\infty}^\infty \frac{e^{\frac{1}{2}\pi x} \cos(bx)}{\sinh(\pi x)}\, J_{ix}(a)\, dx = -i \exp(ia \cosh b) \qquad [a > 0, \quad b > 0]$$
ET II 380(8)

2. $$\int_0^\infty \cos(bx) \cosh\left(\frac{1}{2}\pi x\right) K_{ix}(a)\, dx = \frac{\pi}{2} \cos(a \sinh b)$$
EH II 55(47)

3. $$\int_0^\infty \sin(bx) \sinh\left(\frac{1}{2}\pi x\right) K_{ix}(a)\, dx = \frac{\pi}{2} \sin(a \sinh b)$$
EH II 55(48)

4. $$\int_0^\infty \cos(bx) \cosh(\pi x)\left[K_{ix}(a)\right]^2 dx = -\frac{\pi^2}{4}\, Y_0\left[2a \sinh\left(\frac{b}{2}\right)\right]$$
$$[a > 0, \quad b > 0]$$
ET II 383(27)

5. $$\int_0^\infty \sin(bx) \sinh(\pi x)\left[K_{ix}(a)\right]^2 dx = \frac{\pi^2}{4}\, J_0\left[2a \sinh\left(\frac{b}{2}\right)\right]$$
$$[a > 0, \quad b > 0]$$
ET II 382(26)

**6.797**

1. $$\begin{aligned} \int_0^\infty x e^{\pi x} \sinh(\pi x)\, \Gamma(\nu + ix)\, \Gamma(\nu - ix)\, H_{ix}^{(2)}(a)\, H_{ix}^{(2)}(b)\, dx \\ = i 2^\nu \sqrt{\pi}\, \Gamma\left(\frac{1}{2} + \nu\right) (ab)^\nu (a+b)^{-\nu} K_\nu(a+b) \\ [a > 0, \quad b > 0, \quad \operatorname{Re} \nu > 0] \end{aligned}$$
ET II 381(14)

2. $$\int_0^\infty x e^{\pi x} \sinh(\pi x) \cosh(\pi x)\, \Gamma(\nu+ix)\, \Gamma(\nu-ix)\, H_{ix}^{(2)}(a)\, H_{ix}^{(2)}(b)\, dx = \frac{i\pi^{3/2} 2^\nu}{\Gamma\left(\frac{1}{2} - \nu\right)} (b-a)^{-\nu} H_\nu^{(2)}(b-a)$$
$$\left[0 < a < b, \quad 0 < \operatorname{Re} \nu < \frac{1}{2}\right]$$
ET II 381(15)
