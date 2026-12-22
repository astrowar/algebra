# Trigonometric and hyperbolic functions and exponentials
**523** ... **4.133**

2. $$\int_0^\infty \cos ax \sinh^\nu \gamma x e^{-\beta x}\, dx = \frac{\Gamma(\nu+1)}{2^{\nu+2}\gamma} \left\{ \frac{\Gamma\left(\frac{\beta-\nu\gamma-ai}{2\gamma}\right)}{\Gamma\left(\frac{\beta+\gamma\nu-ai}{2\gamma}+1\right)} - \frac{\Gamma\left(\frac{\beta-\nu\gamma+ai}{2\gamma}\right)}{\Gamma\left(\frac{\beta+\nu\gamma+ai}{2\gamma}+1\right)} \right\}$$
$$[\operatorname{Re}\nu > -1,\quad \operatorname{Re}\gamma > 0,\quad |\operatorname{Re}(\gamma\nu)| < \operatorname{Re}\beta] \qquad \text{ET I 34(40)a}$$

3. $$\begin{aligned}\int_0^\infty e^{-\beta x} \frac{\sin ax}{\sinh \gamma x}\, dx &= \sum_{k=1}^\infty \frac{2a}{a^2 + [\beta + (2k-1)\gamma]^2 \\ &= \frac{1}{2\gamma i}\left[ \psi\left(\frac{\beta+\gamma+ia}{2\gamma}\right) - \psi\left(\frac{\beta+\gamma-ia}{2\gamma}\right) \right] \end{aligned} \qquad \begin{aligned}\text{BI (264)(9)a} \\ [\operatorname{Re}\beta > |\operatorname{Re}\gamma|] \quad \text{ET I 91(28)}\end{aligned}$$

4. $$\int_0^\infty e^{-x} \frac{\sin ax}{\sinh x}\, dx = \frac{\pi}{2} \coth \frac{a\pi}{2} - \frac{1}{a} \qquad \text{ET I 91(29)}$$

**4.132**

1. $$\begin{aligned}\int_0^\infty \frac{\sin ax \sinh \beta x}{e^{\gamma x} - 1}\, dx &= -\frac{a}{2(a^2+\beta^2)} + \frac{\pi}{2\gamma} \cdot \frac{\sinh \frac{2\pi a}{\gamma}}{\cosh \frac{2\pi a}{\gamma} - \cos \frac{2\pi \beta}{\gamma}} \\ &\quad + \frac{i}{2\gamma}\left[ \psi\left(\frac{\beta}{\gamma} + i\frac{a}{\gamma} + 1\right) - \psi\left(\frac{\beta}{\gamma} - i\frac{a}{\gamma} + 1\right) \right] \end{aligned}$$
$$[\operatorname{Re}\gamma > |\operatorname{Re}\beta|,\ a > 0] \qquad \text{ET I 92(33)}$$

2. $$\int_0^\infty \frac{\sin ax \cosh \beta x}{e^{\gamma x} - 1}\, dx = -\frac{a}{2(a^2+\beta^2)} + \frac{\pi}{2\gamma} \cdot \frac{\sinh \frac{2\pi a}{\gamma}}{\cosh \frac{2\pi a}{\gamma} - \cos \frac{2\pi \beta}{\gamma}}$$
$$[\operatorname{Re}\gamma > |\operatorname{Re}\beta|] \qquad \text{BI (265)(5)a, ET I 92(34)}$$

3. $$\int_0^\infty \frac{\sin ax \cosh \beta x}{e^{\gamma x} + 1}\, dx = \frac{a}{2(a^2+\beta^2)} - \frac{\pi}{\gamma} \cdot \frac{\sinh \frac{a\pi}{\gamma} \cos \frac{\beta\pi}{\gamma}}{\cosh \frac{2a\pi}{\gamma} - \cos \frac{2\beta\pi}{\gamma}}$$
$$[\operatorname{Re}\gamma > |\operatorname{Re}\beta|] \qquad \text{ET I 92(35)}$$

4. $$\int_0^\infty \frac{\cos ax \sinh \beta x}{e^{\gamma x} - 1}\, dx = \frac{\beta}{2(a^2+\beta^2)} - \frac{\pi}{2\gamma} \cdot \frac{\sin \frac{2\pi\beta}{\gamma}}{\cosh \frac{2a\pi}{\gamma} - \cos \frac{2\beta\pi}{\gamma}}$$
$$[\operatorname{Re}\gamma > |\operatorname{Re}\beta|] \qquad \text{LI (265)(8)}$$

5. $$\int_0^\infty \frac{\cos ax \sinh \beta x}{e^{\gamma x} + 1}\, dx = -\frac{\beta}{2(a^2+\beta^2)} + \frac{\pi}{\gamma} \frac{\sin \frac{\pi\beta}{\gamma} \cosh \frac{\pi a}{\gamma}}{\cosh \frac{2a\pi}{\gamma} - \cos \frac{2\beta\pi}{\gamma}}$$
$$[\operatorname{Re}\gamma > |\operatorname{Re}\beta|] \qquad \text{ET I 34(39)}$$

**4.133**

1.$^{11}$ $$\int_0^\infty \sin ax \sinh \beta x \exp\left(-\frac{x^2}{4\gamma}\right)\, dx = \sqrt{\pi\gamma} \exp\left[\gamma\left(\beta^2 - a^2\right)\right] \sin(2a\beta\gamma)$$
$$[\operatorname{Re}\gamma > 0] \qquad \text{ET I 92(37)}$$

2.$^{11}$ $$\int_0^\infty \cos ax \cosh \beta x \exp\left(-\frac{x^2}{4\gamma}\right)\, dx = \sqrt{\pi\gamma} \exp\left[\gamma\left(\beta^2 - a^2\right)\right] \cos(2a\beta\gamma)$$
$$[\operatorname{Re}\gamma > 0] \qquad \text{ET I 35(41)}$$
