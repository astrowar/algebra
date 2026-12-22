# Exponentials of more complicated arguments
**339** ... **3.338**

**3.336**

1. $$\int_0^\infty \exp{(-\nu x - \beta \sinh x)}\, dx = \pi \operatorname{cosec} \nu\pi\, [\mathbf{J}_\nu(\beta) - J_\nu(\beta)]$$
$$\left[|\arg \beta| < \frac{\pi}{2} \text{ and } |\arg \beta| = \frac{\pi}{2} \text{ for } \operatorname{Re} \nu > 0;\ \ \nu \text{ is not an integer}\right] \qquad \text{WA 341(2)}$$

2. $$\int_0^\infty \exp{(n x - \beta \sinh x)}\, dx = \frac{1}{2}\left[S_n(\beta) - \pi \mathbf{E}_n(\beta) - \pi Y_n(\beta)\right]$$
$$[\operatorname{Re} \beta > 0;\ \ n = 0, 1, 2, \ldots] \qquad \text{WA 342(6)}$$

3. $$\int_0^\infty \exp{(-n x - \beta \sinh x)}\, dx = \frac{1}{2}(-1)^{n+1}\left[S_n(\beta) + \pi \mathbf{E}_n(\beta) + \pi Y_n(\beta)\right]$$
$$[\operatorname{Re} \beta > 0;\ \ n = 0, 1, 2, \ldots] \qquad \text{EH II 84(47)}$$

**3.337**

1. $$\int_{-\infty}^\infty \exp{(-\alpha x - \beta \cosh x)}\, dx = 2 K_\alpha(\beta) \qquad \left[|\arg \beta| < \frac{\pi}{2}\right] \qquad \text{WA 201(7)}$$

2. $$\int_{-\infty}^\infty \exp{(-\nu x + i\beta \cosh x)}\, dx = i\pi e^{\frac{i\nu\pi}{2}} H_\nu^{(1)}(\beta) \qquad [0 < \arg z < \pi] \qquad \text{EH II 21(27)}$$

3. $$\int_{-\infty}^\infty \exp{(-\nu x - i\beta \cosh x)}\, dx = -i\pi e^{-\frac{i\nu\pi}{2}} H_\nu^{(2)}(\beta) \qquad [-\pi < \arg z < 0] \qquad \text{EH II 21(30)}$$

**Exponentials of trigonometric functions and logarithms**

**3.338**

1. $$\int_0^\pi \{\exp i[(\nu - 1)x - \beta \sin x] - \exp i[(\nu + 1)x - \beta \sin x]\}\, dx = 2\pi\left[\mathbf{J}'_\nu(\beta) + i\mathbf{E}'_\nu(\beta)\right]$$
$$[\operatorname{Re} \beta > 0] \qquad \text{EH II 36}$$

2. $$\int_0^\pi \exp{[\pm i (\nu x - \beta \sin x)]}\, dx = \pi\left[\mathbf{J}_\nu(\beta) \pm i\mathbf{E}_\nu(\beta)\right] \qquad [\operatorname{Re} \beta > 0] \qquad \text{EH II 35(32)}$$

3.$^{10}$ $$\int_0^\infty \exp{[-\gamma (x - \beta \sin x)]}\, dx = \frac{1}{\gamma} + 2\sum_{k=1}^\infty \frac{\gamma J_k(k\beta)}{\gamma^2 + k^2} \qquad [\operatorname{Re} \gamma > 0] \qquad \text{WA 619(4)}$$

4.$^{6}$ $$\int_{-\pi}^\pi \frac{\exp\left[\frac{a + b \sin x + c \cos x}{1 + p \sin x + q \cos x}\right]}{1 + p \sin x + q \cos x}\, dx = \frac{2\pi}{\sqrt{1 - p^2 - q^2}} e^{-\alpha} I_0(\beta),$$
$$\text{with } \alpha = \frac{bp + cq - a}{1 - p^2 - q^2}; \quad \beta = \sqrt{\alpha^2 - \frac{a^2 - b^2 - c^2}{1 - p^2 - q^2}}; \qquad [p^2 + q^2 < 1]$$

5.$^{*}$ $$\int_0^{\pi/4} \exp\left[-\sum_{n=1}^\infty \frac{\tan^{2n} x}{n + \frac{1}{2}}\right] dx = \ln \sqrt{2}$$
