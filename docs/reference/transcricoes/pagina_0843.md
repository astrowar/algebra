# Associated Legendre Functions
**794** ... **7.251**

2. $$P_n(x) = \frac{1}{t} \sum_{t=0}^{t-1} \left( x + \sqrt{x^2 - 1} \cos \frac{2\pi r}{t} \right)^n \qquad [t > n]$$

**7.25 Combinations of Legendre polynomials and Bessel functions**

**7.251**

1. $$\int_0^1 x\, P_n\left(1 - 2x^2\right) Y_\nu(xy)\, dx = \pi^{-1} y^{-1} [S_{2n+1}(y) + \pi\, Y_{2n+1}(y)]$$
$$[n = 0, 1, \ldots; \quad y > 0, \quad \nu > 0]$$
ET II 108(1)

2. $$\int_0^1 x\, P_n\left(1 - 2x^2\right) K_0(xy)\, dx = y^{-1} \left[ (-1)^{n+1} K_{2n+1}(y) + \frac{i}{2} S_{2n+1}(iy) \right]$$
$$[y > 0]$$
ET II 134(1)

3. $$\int_0^1 x\, P_n\left(1 - 2x^2\right) J_0(xy)\, dx = y^{-1} J_{2n+1}(y) \qquad [y > 0]$$
ET II 13(1)

4. $$\int_0^1 x\, P_n\left(1 - 2x^2\right) [J_0(ax)]^2\, dx = \frac{1}{2(2n+1)} \left\{ [J_n(a)]^2 + [J_{n+1}(a)]^2 \right\}$$
ET II 338(39)a

5. $$\int_0^1 x\, P_n\left(1 - 2x^2\right) J_0(ax)\, Y_0(ax)\, dx = \frac{1}{2(2n+1)} [J_n(a)\, Y_n(a) + J_{n+1}(a)\, Y_{n+1}(a)]$$
ET II 339(48)a

6. $$\int_0^1 x^2\, P_n\left(1 - 2x^2\right) J_1(xy)\, dx = y^{-1} (2n+1)^{-1} [(n+1) J_{2n+2}(y) - n\, J_{2n}(y)]$$
$$[y > 0]$$
ET II 20(23)

7. $$\begin{aligned} \int_0^1 x^{\mu-1} P_n\left(2x^2 - 1\right) J_\nu(ax)\, dx = \frac{2^{-\nu-1} a^\nu \left[ \Gamma\left( \frac{1}{2}\mu + \frac{1}{2}\nu \right) \right]^2}{\Gamma(\nu+1)\, \Gamma\left( \frac{1}{2}\mu + \frac{1}{2}\nu + n + 1 \right) \Gamma\left( \frac{1}{2} + \frac{1}{2}\nu - n \right)} \\ \times\, {}_2F_3\left( \frac{\mu+\nu}{2}, \frac{\mu+\nu}{2}; \nu+1, \frac{\mu+\nu}{2} + n + 1, \frac{\mu+\nu}{2} - n; -\frac{a^2}{4} \right) \end{aligned}$$
$$[a > 0, \quad \operatorname{Re}(\mu+\nu) > 0]$$
ET II 337(32)a

**7.252** $$\int_0^1 e^{-ax} P_n(1 - 2x)\, I_0(ax)\, dx = \frac{e^{-a}}{2n+1} [I_n(a) + I_{n+1}(a)]$$
$$[a > 0]$$
ET II 366(11)a

**7.253** $$\int_0^{\pi/2} \sin(2x)\, P_n(\cos 2x)\, J_0(a \sin x)\, dx = a^{-1} J_{2n+1}(a)$$
ET II 361(20)

**7.254** $$\int_0^1 x\, P_n\left(1 - 2x^2\right) [I_0(ax) - \mathbf{L}_0(ax)]\, dx = (-1)^n [I_{2n+1}(a) - \mathbf{L}_{2n+1}(a)]$$
$$[a > 0]$$
ET II 385(14)a
