# Trigonometric functions: powers of linear functions
**405** ... **3.662**

**3.656**

1. $$\begin{aligned} \int_0^{\pi/4} \frac{\tan^\mu x \, dx}{1 - \sin^2 x \cos^2 x} &= \frac{1}{12} \left\{ -\psi\left(\frac{\mu+1}{6}\right) - \psi\left(\frac{\mu+2}{6}\right) \right. \\ &\qquad\quad \left. + \psi\left(\frac{\mu+4}{6}\right) + \psi\left(\frac{\mu+5}{6}\right) + 2\psi\left(\frac{\mu+2}{3}\right) - 2\psi\left(\frac{\mu+1}{3}\right) \right\} \\ &\qquad [\operatorname{Re} \mu > -1] \qquad (\text{cf. } \mathbf{3.651}\ 1 \text{ and } 2) \qquad \operatorname{LI}(36)(10) \end{aligned}$$

2. $$\begin{aligned} \int_0^{\pi/2} \frac{\tan^{\mu-1} x \cos^2 x \, dx}{1 - \sin^2 x \cos^2 x} &= \int_0^{\pi/2} \frac{\cot^{\mu-1} x \sin^2 x \, dx}{1 - \sin^2 x \cos^2 x} = \frac{\pi}{4\sqrt{3}} \operatorname{cosec} \frac{\mu\pi}{6} \operatorname{cosec}\left(\frac{2+\mu}{6}\pi\right) \\ &\qquad [0 < \operatorname{Re} \mu < 4] \qquad \operatorname{LI}(47)(26) \end{aligned}$$

**3.66 Forms containing powers of linear functions of trigonometric functions**

**3.661**

1. $$\int_0^{2\pi} (a \sin x + b \cos x)^{2n+1} \, dx = 0 \qquad \operatorname{BI}(68)(9)$$

2. $$\int_0^{2\pi} (a \sin x + b \cos x)^{2n} \, dx = \frac{(2n-1)!!}{(2n)!!} \cdot 2\pi \left(a^2 + b^2\right)^n \qquad \operatorname{BI}(68)(8)$$

3. $$\begin{aligned} \int_0^{\pi} (a + b \cos x)^n \, dx &= \frac{1}{2} \int_0^{2\pi} (a + b \cos x)^n \, dx = \pi \left(a^2 - b^2\right)^{\frac{n}{2}} P_n\left(\frac{a}{\sqrt{a^2 - b^2}}\right) \\ &= \frac{\pi}{2^n} \sum_{k=0}^{\lfloor n/2 \rfloor} \frac{(-1)^k (2n-2k)!}{k!(n-k)!(n-2k)!} a^{n-2k} \left(a^2 - b^2\right)^k \\ &\qquad [a^2 > b^2] \qquad \operatorname{GW}(332)(37a) \end{aligned}$$

4. $$\begin{aligned} \int_0^{\pi} \frac{dx}{(a + b \cos x)^{n+1}} &= \frac{1}{2} \int_0^{2\pi} \frac{dx}{(a + b \cos x)^{n+1}} = \frac{\pi}{(a^2 - b^2)^{\frac{n+1}{2}}} P_n\left(\frac{a}{\sqrt{a^2 - b^2}}\right) \\ &= \frac{\pi}{2^n (a+b)^n \sqrt{a^2 - b^2}} \sum_{k=0}^{n} \frac{(2n-2k-1)!!(2k-1)!!}{(n-k)!k!} \cdot \left(\frac{a+b}{a-b}\right)^k \\ &\qquad [a > |b|] \qquad \operatorname{GW}(332)(38),\ \operatorname{LI}(64)(14) \end{aligned}$$

**3.662**

1. $$\begin{aligned} \int_0^{\pi/2} (\sec x - 1)^\mu \sin x \, dx &= \int_0^{\pi/2} (\operatorname{cosec} x - 1)^\mu \cos x \, dx = \mu\pi \operatorname{cosec} \mu\pi \\ &\qquad [|\operatorname{Re} \mu| < 1] \qquad \operatorname{BI}(55)(13) \end{aligned}$$

2. $$\int_0^{\pi/2} (\operatorname{cosec} x - 1)^\mu \sin 2x \, dx = (1-\mu)\mu\pi \operatorname{cosec} \mu\pi \qquad [-1 < \operatorname{Re} \mu < 2] \qquad \operatorname{BI}(48)(7)$$

3. $$\begin{aligned} \int_0^{\pi/2} (\sec x - 1)^\mu \tan x \, dx &= \int_0^{\pi/2} (\operatorname{cosec} x - 1)^\mu \cot x \, dx = -\pi \operatorname{cosec} \mu\pi \\ &\qquad [-1 < \operatorname{Re} \mu < 0] \qquad \operatorname{BI}(46)(4,6) \end{aligned}$$

4. $$\int_0^{\pi/4} (\cot x - 1)^\mu \frac{dx}{\sin 2x} = -\frac{\pi}{2} \operatorname{cosec} \mu\pi \qquad [-1 < \operatorname{Re} \mu < 0] \qquad \operatorname{BI}(38)(22)\mathrm{a}$$
