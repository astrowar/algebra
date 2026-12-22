# Trigonometric Functions
**420** ... **3.715**

2. $$\begin{aligned} \int_0^{\pi} \sin{(z \sin x)} \sin nx \, dx &= \frac{1}{2} \int_{-\pi}^{\pi} \sin{(z \sin x)} \sin nx \, dx \\ &= [1 - (-1)^n] \int_0^{\pi/2} \sin{(z \sin x)} \sin nx \, dx = [1 - (-1)^n] \, \frac{\pi}{2} \, J_n(z) \end{aligned}$$
$$[n = 0, \pm 1, \pm 2, \ldots] \quad \text{WA 30(6), GW(334)(153a)}$$

3. $$\int_0^{\pi/2} \sin{(z \sin x)} \sin 2x \, dx = \frac{2}{z^2} \, (\sin z - z \cos z) \quad \text{LI (43)(14)}$$

4. $$\begin{aligned} \int_0^{\pi} \sin{(z \sin x)} \cos ax \, dx &= (1 + \cos a\pi) \, s_{0,a}(z) \\ &= (1 + \cos a\pi) \sum_{k=1}^{\infty} \frac{(-1)^{k-1} z^{2k-1}}{(1^2 - a^2)(3^2 - a^2) \dots [(2k-1)^2 - a^2]} \end{aligned}$$
$$[a > 0] \quad \text{WA 338(14)}$$

5. $$\int_0^{\pi} \sin{(z \sin x)} \cos[(2n+1)x] \, dx = 0 \quad \text{GW (334)(53b)}$$

6. $$\begin{aligned} \int_0^{\pi} \cos{(z \sin x)} \sin ax \, dx &= -a \, (1 - \cos a\pi) \, s_{-1,a}(z) \\ &= -a \, (1 - \cos a\pi) \left\{ -\frac{1}{a^2} + \sum_{k=1}^{\infty} \frac{(-1)^{k-1} z^{2k}}{a^2 \, (2^2 - a^2)(4^2 - a^2) \dots [(2k)^2 - a^2]} \right\} \end{aligned}$$
$$[a > 0] \quad \text{WA 338(12)}$$

7. $$\int_0^{\pi} \cos{(z \sin x)} \sin 2nx \, dx = 0 \quad \text{GW (334)(54a)}$$

8. $$\begin{aligned} \int_0^{\pi} \cos{(z \sin x)} \cos ax \, dx &= -a \sin a\pi \, s_{-1,a}(z) \\ &= -a \sin a\pi \left\{ -\frac{1}{a^2} + \sum_{k=1}^{\infty} \frac{(-1)^{k-1} z^{2k}}{a^2 \, (2^2 - a^2)(4^2 - a^2) \dots [(2k)^2 - a^2]} \right\} \end{aligned}$$
$$[a > 0] \quad \text{WA 338(11)}$$

9. $$\begin{aligned} \int_0^{\pi} \cos{(z \sin x)} \cos nx \, dx &= \frac{1}{2} \int_{-\pi}^{\pi} \cos{(z \sin x)} \cos nx \, dx \\ &= [1 + (-1)^n] \int_0^{\pi/2} \cos{(z \sin x)} \cos nx \, dx = [1 + (-1)^n] \, \frac{\pi}{2} \, J_n(z) \end{aligned}$$
$$\text{GW (334)(54b)}$$

10.$^{8}$ $$\int_0^{\pi/2} \cos{(z \sin x)} \cos^{2n} x \, dx = \frac{\pi}{2} \, \frac{(2n-1)!!}{z^n} \, J_n(z) \quad [n = 0, 1, 2, \ldots] \quad \text{FI II 486, WA 35a}$$

11. $$\int_0^{\pi/2} \sin{(z \cos x)} \sin 2x \, dx = \frac{2}{z^2} \, (\sin z - z \cos z) \quad \text{LI (43)(15)}$$
