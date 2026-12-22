# Bessel and trigonometric functions
**721** ... **6.676**

4. $$\int_0^a \cos(a-x)\, J_{2n}(x)\, dx = a J_{2n}(a) - (-1)^n 2n \left[ \sin a - 2 \sum_{m=0}^{n-1} (-1)^m J_{2m+1}(a) \right]$$
$$[n = 0, 1, 2, \ldots] \qquad \text{ET II 335(21)}$$

5. $$\int_0^a \sin(a-x)\, J_{2n+1}(x)\, dx = a J_{2n+2}(a) + (-1)^n (2n+1) \left[ \sin a - 2 \sum_{m=0}^{n} (-1)^m J_{2m+1}(a) \right]$$
$$[n = 0, 1, 2, \ldots] \qquad \text{ET II 334(11)}$$

6. $$\int_0^a \cos(a-x)\, J_{2n+1}(x)\, dx = a J_{2n+1}(a) + (-1)^n (2n+1) \left[ \cos a - J_0(a) - 2 \sum_{m=1}^{n} (-1)^m J_{2m}(a) \right]$$
$$[n = 0, 1, 2, \ldots] \qquad \text{ET II 336(22)}$$

7. $$\int_0^z \sin(z-x)\, J_0(x)\, dx = z J_1(z) \qquad \text{WA 415(2)}$$

8. $$\int_0^z \cos(z-x)\, J_0(x)\, dx = z J_0(z) \qquad \text{WA 415(1)}$$

**6.675**

1. $$\int_0^\infty J_\nu\left(a\sqrt{x}\right) \sin(bx)\, dx = \frac{a\sqrt{\pi}}{4b^{\frac{3}{2}}} \left[ \cos\left( \frac{a^2}{8b} - \frac{\nu\pi}{4} \right) J_{\frac{1}{2}\nu - \frac{1}{2}}\left( \frac{a^2}{8b} \right) - \sin\left( \frac{a^2}{8b} - \frac{\nu\pi}{4} \right) J_{\frac{1}{2}\nu + \frac{1}{2}}\left( \frac{a^2}{8b} \right) \right]$$
$$[a > 0, \quad b > 0, \quad \operatorname{Re}\nu > -4] \qquad \text{ET I 110(23)}$$

2. $$\begin{aligned} \int_0^\infty J_\nu\left(a\sqrt{x}\right) \cos(bx)\, dx \\ = -\frac{a\sqrt{\pi}}{4b^{\frac{3}{2}}} \left[ \sin\left( \frac{a^2}{8b} - \frac{\nu\pi}{4} \right) J_{\frac{1}{2}\nu - \frac{1}{2}}\left( \frac{a^2}{8b} \right) + \cos\left( \frac{a^2}{8b} - \frac{\nu\pi}{4} \right) J_{\frac{1}{2}\nu + \frac{1}{2}}\left( \frac{a^2}{8b} \right) \right] \end{aligned}$$
$$[a > 0, \quad b > 0, \quad \operatorname{Re}\nu > -2] \qquad \text{ET I 53(22)a}$$

3. $$\int_0^\infty J_0\left(a\sqrt{x}\right) \sin(bx)\, dx = \frac{1}{b} \cos\left( \frac{a^2}{4b} \right) \qquad [a > 0, \quad b > 0] \qquad \text{ET I 110(22)}$$

4. $$\int_0^\infty J_0\left(a\sqrt{x}\right) \cos(bx)\, dx = \frac{1}{b} \sin\left( \frac{a^2}{4b} \right) \qquad [a > 0, \quad b > 0] \qquad \text{ET I 53(21)}$$

**6.676**

1. $$\int_0^\infty J_\nu\left(a\sqrt{x}\right) J_\nu\left(b\sqrt{x}\right) \sin(cx)\, dx = \frac{1}{c} J_\nu\left( \frac{ab}{2c} \right) \cos\left( \frac{a^2 + b^2}{4c} - \frac{\nu\pi}{2} \right)$$
$$[a > 0, \quad b > 0, \quad c > 0, \quad \operatorname{Re}\nu > -2] \qquad \text{ET I 111(29)a}$$

2. $$\int_0^\infty J_\nu\left(a\sqrt{x}\right) J_\nu\left(b\sqrt{x}\right) \cos(cx)\, dx = \frac{1}{c} J_\nu\left( \frac{ab}{2c} \right) \sin\left( \frac{a^2 + b^2}{4c} - \frac{\nu\pi}{2} \right)$$
$$[a > 0, \quad b > 0, \quad c > 0, \quad \operatorname{Re}\nu > -1] \qquad \text{ET I 54(27)}$$

3. $$\int_0^\infty J_0\left(a\sqrt{x}\right) K_0\left(a\sqrt{x}\right) \sin(bx)\, dx = \frac{1}{2b} K_0\left( \frac{a^2}{2b} \right) \qquad [\operatorname{Re} a > 0, \quad b > 0] \qquad \text{ET I 111(31)}$$
