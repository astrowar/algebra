# Trigonometric functions: various powers
**411** ... **3.683**

**3.68 Various forms of powers of trigonometric functions**

**3.681**

1. $$\int_0^{\pi/2} \frac{\sin^{2\mu-1} x \cos^{2\nu-1} x \, dx}{\left(1 - k^2 \sin^2 x\right)^\rho} = \frac{1}{2} \, \mathrm{B}(\mu, \nu) \, F\left(\rho, \mu; \mu + \nu; k^2\right)$$

   $[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0]$ \qquad EH I 115(7)

2. $$\int_0^{\pi/2} \frac{\sin^{2\mu-1} x \cos^{2\nu-1} x \, dx}{\left(1 - k^2 \sin^2 x\right)^{\mu+\nu}} = \frac{\mathrm{B}(\mu, \nu)}{2 \left(1 - k^2\right)^\mu}$$

   $[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0]$ \qquad EH I 10(20)

3. $$\begin{aligned} \int_0^{\pi/2} \frac{\sin^\mu x \, dx}{\cos^{\mu-3} x \left(1 - k^2 \sin^2 x\right)^{\frac{\mu}{2}-1}} &= \frac{\Gamma\left(\frac{\mu+1}{2}\right) \Gamma\left(2 - \frac{\mu}{2}\right)}{k^3 \sqrt{\pi} (\mu-1)(\mu-3)(\mu-5)} \left\{ \frac{1 + (\mu-3)k + k^2}{(1+k)^{\mu-3}} - \frac{1 - (\mu-3)k + k^2}{(1-k)^{\mu-3}} \right\} \end{aligned}$$

   $[-1 < \operatorname{Re} \mu < 4]$ \qquad BI (54)(10)

4.$^{8}$ $$\int_0^{\pi/2} \frac{\sin^{\mu+1} x \, dx}{\cos^\mu x \left(1 - k^2 \sin^2 x\right)^{\frac{\mu+1}{2}}} = \frac{(1-k)^{-\mu} - (1+k)^{-\mu}}{2 k \mu \sqrt{\pi}} \, \Gamma\left(1 + \frac{\mu}{2}\right) \Gamma\left(\frac{1-\mu}{2}\right)$$

   $[-2 < \operatorname{Re} \mu < 1]$ \qquad BI (61)(5)

**3.682** $$\int_0^{\pi/2} \frac{\sin^\mu x \cos^\nu x}{\left(a - b \cos^2 x\right)^\rho} \, dx = \frac{1}{2 a^\rho} \, \mathrm{B}\left(\frac{\mu+1}{2}, \frac{\nu+1}{2}\right) F\left(\frac{\nu+1}{2}, \rho; \frac{\mu+\nu}{2} + 1; \frac{b}{a}\right)$$

$[\operatorname{Re} \mu > -1, \quad \operatorname{Re} \nu > -1, \quad a > |b| \geq 0]$ \qquad GW (331)(64)

**3.683**

1. $$\begin{aligned} \int_0^{\pi/4} \left(\sin^n 2x - 1\right) \tan\left(\frac{\pi}{4} + x\right) dx &= \int_0^{\pi/4} \left(\cos^n 2x - 1\right) \cot x \, dx = -\frac{1}{2} \sum_{k=1}^n \frac{1}{k} \\ &= -\frac{1}{2} \left[\boldsymbol{C} + \psi(n+1)\right] \end{aligned}$$

   $[n \geq 0]$ \qquad BI(34)(8), BI(35)(11)

2. $$\begin{aligned} \int_0^{\pi/4} \left(\sin^\mu 2x - 1\right) \operatorname{cosec}^\mu 2x \tan\left(\frac{\pi}{4} + x\right) dx &= \int_0^{\pi/4} \left(\cos^\mu 2x - 1\right) \sec^\mu 2x \cot x \, dx \\ &= \frac{1}{2} \left[\boldsymbol{C} + \psi(1-\mu)\right] \end{aligned}$$

   $[\operatorname{Re} \mu < 1]$ \qquad BI (35)(20)

3. $$\begin{aligned} \int_0^{\pi/4} \left(\sin^{2\mu} 2x - 1\right) \operatorname{cosec}^\mu 2x \tan\left(\frac{\pi}{4} + x\right) dx &= \int_0^{\pi/4} \left(\cos^{2\mu} 2x - 1\right) \sec^\mu 2x \cot x \, dx \\ &= -\frac{1}{2\mu} + \frac{\pi}{2} \cot \mu\pi \end{aligned}$$

   BI (35)(21)

4. $$\int_0^{\pi/4} \left(1 - \sec^\mu 2x\right) \cot x \, dx = \int_0^{\pi/4} \left(1 - \operatorname{cosec}^\mu 2x\right) \tan\left(\frac{\pi}{4} + x\right) dx = \frac{1}{2} \left[\boldsymbol{C} + \psi(1-\mu)\right]$$

   $[\operatorname{Re} \mu < 1]$ \qquad BI (35)(13)
