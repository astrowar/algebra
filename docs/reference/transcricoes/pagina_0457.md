# Trigonometric Functions
**408** ... **3.668**

6. $$\int_0^{\pi/4} \frac{\sin^\mu x \, dx}{(\cos x - \sin x)^{\mu-1} \cos^3 x} = \frac{1-\mu}{2}\, \mu\pi\, \operatorname{cosec}\mu\pi \qquad [|\operatorname{Re}\mu| < 1] \qquad \text{BI(35)(24), BI(37)(18)}$$

7. $$\int_0^{\pi/2} \frac{\sin^{\mu-1} x \cos^{\nu-1} x}{(\sin x + \cos x)^{\mu+\nu}} \, dx = \operatorname{B}(\mu,\nu) \qquad [\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > 0] \qquad \text{BI (48)(8)}$$

**3.668**

1. $$\int_{-\pi/4}^{\pi/4} \left(\frac{\cos x + \sin x}{\cos x - \sin x}\right)^{\cos 2t} dx = \frac{\pi}{2 \sin(\pi \cos^2 t)} \qquad \text{FI II 788}$$

2. $$\begin{aligned} \int_u^v \frac{(\cos u - \cos x)^{\mu-1}}{(\cos x - \cos v)^\mu} \cdot \frac{\sin x \, dx}{1 - 2a \cos x + a^2} &= \frac{(1 - 2a \cos u + a^2)^{\mu-1}}{(1 - 2a \cos v + a^2)^\mu} \cdot \frac{\pi}{\sin \mu\pi} \\ &\qquad [0 < \operatorname{Re}\mu < 1,\quad a^2 < 1] \qquad \text{BI (73)(2)} \end{aligned}$$

**3.669**

$$\int_0^{\pi/2} \frac{\sin^{p-1} x \cos^{q-p-1} x \, dx}{(a \cos x + b \sin x)^q} = \int_0^{\pi/2} \frac{\sin^{q-p-1} x \cos^{p-1} x}{(a \sin x + b \cos x)^q} \, dx = \frac{\operatorname{B}(p, q-p)}{a^{q-p} b^p}$$
$$[q > p > 0,\quad ab > 0] \qquad \text{BI (331)(9)}$$

**3.670**

1. $$\int_0^{\pi} \sqrt{a \pm b \cos x} \, dx = \int_{-\pi/2}^{\pi/2} \sqrt{a \pm b \cos x} \, dx = 2\sqrt{a+b}\, \boldsymbol{K}\left(\sqrt{\frac{2b}{a+b}}\right)$$
$$[a > b > 0]$$

2.* $$\int_0^{\pi} \frac{dx}{\sqrt{a \pm b \cos x}} = \int_{-\pi/2}^{\pi/2} \frac{dx}{\sqrt{a \pm b \sin x}} = \frac{2}{\sqrt{a+b}}\, \boldsymbol{E}\left(\sqrt{\frac{2b}{a+b}}\right)$$
$$[a > b > 0]$$

**3.67 Square roots of expressions containing trigonometric functions**

**3.671**

1. $$\int_0^{\pi/2} \sin^\alpha x \cos^\beta x \sqrt{1 - k^2 \sin^2 x} \, dx = \frac{1}{2} \operatorname{B}\left(\frac{\alpha+1}{2}, \frac{\beta+1}{2}\right) F\left(\frac{\alpha+1}{2}, -\frac{1}{2}; \frac{\alpha+\beta+2}{2}; k^2\right)$$
$$[\alpha > -1,\quad \beta > -1,\quad |k| < 1] \qquad \text{GW (331)(93)}$$

2. $$\int_0^{\pi/2} \frac{\sin^\alpha x \cos^\beta x}{\sqrt{1 - k^2 \sin^2 x}} \, dx = \frac{1}{2} \operatorname{B}\left(\frac{\alpha+1}{2}, \frac{\beta+1}{2}\right) F\left(\frac{\alpha+1}{2}, \frac{1}{2}; \frac{\alpha+\beta+2}{2}; k^2\right)$$
$$[\alpha > -1,\quad \beta > -1,\quad |k| < 1] \qquad \text{GW (331)(92)}$$

3. $$\begin{aligned} \int_0^{\pi} \frac{\sin^{2n} x \, dx}{\sqrt{1 - k^2 \sin^2 x}} &= \frac{\pi}{2^n} \sum_{j=0}^{\infty} \frac{(2j-1)!!\, (2n+2j-1)!!}{2^{2j} j!\, (n+j)!} k^{2j} \qquad [k^2 < 1] \\ &= \frac{(2n-1)!!\, \pi}{2^n \sqrt{1-k^2}} \sum_{j=0}^{\infty} \frac{[(2j-1)!!]^2}{2^{2j} j!\, (n+j)!} \left(\frac{k^2}{k^2-1}\right)^j \qquad \left[k^2 < \frac{1}{2}\right] \end{aligned}$$
$$\text{LI (67)(2)}$$
