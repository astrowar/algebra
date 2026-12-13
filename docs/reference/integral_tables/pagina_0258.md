# Elliptic and pseudo-elliptic integrals
**209** ... **2.616**

**2.616**$^{11}$ Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1-p^2 \sin^2 x}, \sqrt{1-q^2 \sin^2 x}\right)\, dx$.

**Notation:** $\alpha = \arcsin\left(\frac{\sqrt{1-p^2}\,\sin x}{\sqrt{1-p^2 \sin^2 x}}\right)$.

1. $$\begin{aligned} \int \frac{dx}{\sqrt{(1-p^2 \sin^2 x)\,(1-q^2 \sin^2 x)}} &= \frac{1}{\sqrt{1-p^2}}\, F\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) \\ &\qquad \left[0 < p^2 < q^2 < 1,\quad 0 < x \le \frac{\pi}{2}\right] \end{aligned}$$ BY (284.00)

2. $$\begin{aligned} \int \frac{\tan^2 x\, dx}{\sqrt{(1-p^2 \sin^2 x)\,(1-q^2 \sin^2 x)}} &= \frac{\tan x \sqrt{1-q^2 \sin^2 x}}{(1-q^2)\sqrt{1-p^2 \sin^2 x}} \\ &\quad - \frac{1}{(1-q^2)\sqrt{1-p^2}}\, E\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) \\ &\qquad \left[0 < p^2 < q^2 < 1,\quad 0 < x \le \frac{\pi}{2}\right] \end{aligned}$$ BY (284.07)

3. $$\begin{aligned} \int \frac{\tan^4 x\, dx}{\sqrt{(1-p^2 \sin^2 x)\,(1-q^2 \sin^2 x)}} &= \frac{1}{3\,(1-q^2)^2\,(1-p^2)^{3/2}} \times \left[2\,(2-p^2-q^2)\, E\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) - (1-q^2)\, F\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right)\right] \\ &\quad + \frac{2p^2+q^2-3+\sin^2 x\,(4-3p^2-2q^2+p^2 q^2)}{3\,(1-p^2)\,(1-q^2)^2}\, \frac{\sin x}{\cos^2 x}\, \sqrt{\frac{1-q^2 \sin^2 x}{1-p^2 \sin^2 x}} \\ &\qquad \left[0 < p^2 < q^2 < 1,\quad 0 < x \le \frac{\pi}{2}\right] \end{aligned}$$ BY (284.07)

4. $$\begin{aligned} \int \frac{\sin^2 x\, dx}{\sqrt{(1-p^2 \sin^2 x)\,(1-q^2 \sin^2 x)^3}} &= \frac{\sqrt{1-p^2}}{(1-q^2)\,(q^2-p^2)}\, E\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) - \frac{1}{(q^2-p^2)\sqrt{1-p^2}}\, F\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) \\ &\quad - \frac{\sin x \cos x}{(1-q^2)\sqrt{(1-p^2 \sin^2 x)\,(1-q^2 \sin^2 x)}} \\ &\qquad \left[0 < p^2 < q^2 < 1,\quad 0 < x \le \frac{\pi}{2}\right] \end{aligned}$$ BY (284.06)

5. $$\begin{aligned} \int \frac{\cos^2 x\, dx}{\sqrt{(1-p^2 \sin^2 x)^3\,(1-q^2 \sin^2 x)}} &= \frac{\sqrt{1-p^2}}{q^2-p^2}\, E\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) - \frac{1-q^2}{(q^2-p^2)\sqrt{1-p^2}}\, F\left(\alpha, \sqrt{\frac{q^2-p^2}{1-p^2}}\right) \\ &\qquad \left[0 < p^2 < q^2 < 1,\quad 0 < x \le \frac{\pi}{2}\right] \end{aligned}$$ BY (284.05)
