# Trigonometric Functions
**184** ... **2.580**

**2.58–2.62 Integrals reducible to elliptic and pseudo-elliptic integrals**

**2.580**

1. $$\int \frac{d\varphi}{\sqrt{a + b\cos\varphi + c\sin\varphi}} = 2\int \frac{d\psi}{\sqrt{a - p + 2p\cos^2\psi}} \qquad \left[\varphi = 2\psi + \alpha,\ \tan\alpha = \frac{c}{b},\ p = \sqrt{b^2 + c^2}\right]$$

2. $$\begin{aligned}\int \frac{d\varphi}{\sqrt{a + b\cos\varphi + c\sin\varphi + d\cos^2\varphi + e\sin\varphi\cos\varphi + f\sin^2\varphi}} = 2\int \frac{dx}{\sqrt{A + Bx + Cx^2 - Dx^3 + Ex^4}} \\ \left[\tan\frac{\varphi}{2} = x,\ A = a + b + d,\ B = 2c + 2e,\ C = 2a - 2d + 4f,\ D = 2c - 2e,\ E = a - b + d\right]\end{aligned}$$

**Forms containing $\sqrt{1 - k^2\sin^2 x}$**

**Notation:** $\Delta = \sqrt{1 - k^2\sin^2 x}$, $k' = \sqrt{1 - k^2}$

**2.581**

1. $$\begin{aligned}\int \sin^m x \cos^n x\, \Delta^r\, dx &= \frac{1}{(m+n+r)k^2}\Bigg\{ \sin^{m-3} x \cos^{n+1} x\, \Delta^{r+2} + \left[(m+n-2) + (m+r-1)k^2\right] \\ &\quad \times \int \sin^{m-2} x \cos^n x\, \Delta^r\, dx - (m-3)\int \sin^{m-4} x \cos^n x\, \Delta^r\, dx \Bigg\} \\ &= \frac{1}{(m+n+r)k^2}\Bigg\{ \sin^{m+1} x \cos^{n-3} x\, \Delta^{r+2} + \left[(n+r-1)k^2 - (m+n-2)k'^2\right] \\ &\quad \times \int \sin^m x \cos^{n-2} x\, \Delta^r\, dx + (n-3)k'^2 \int \sin^m x \cos^{n-4} x\, \Delta^r\, dx \Bigg\} \\ &\qquad [m+n+r \neq 0]\end{aligned}$$

For $r = -3$ and $r = -5$:

2. $$\begin{aligned}\int \frac{\sin^m x \cos^n x}{\Delta^3}\, dx &= \frac{\sin^{m-1} x \cos^{n-1} x}{k^2\Delta} \\ &\quad - \frac{m-1}{k^2}\int \frac{\sin^{m-2} x \cos^n x}{\Delta}\, dx + \frac{n-1}{k^2}\int \frac{\sin^m x \cos^{n-2} x}{\Delta}\, dx\end{aligned}$$

3. $$\begin{aligned}\int \frac{\sin^m x \cos^n x}{\Delta^5}\, dx &= \frac{\sin^{m-1} x \cos^{n-1} x}{3k^2\Delta^3} \\ &\quad - \frac{m-1}{3k^2}\int \frac{\sin^{m-2} x \cos^n x}{\Delta^3}\, dx + \frac{n-1}{3k^2}\int \frac{\sin^m x \cos^{n-2} x}{\Delta^3}\, dx\end{aligned}$$

For $m = 1$ or $n = 1$:

4. $$\int \sin x \cos^n x\, \Delta^r\, dx = -\frac{\cos^{n-1} x\, \Delta^{r+2}}{(n+r+1)k^2} - \frac{(n-1)k'^2}{(n+r+1)k^2}\int \cos^{n-2} x \sin x\, \Delta^r\, dx$$

5. $$\int \sin^m x \cos x\, \Delta^r\, dx = -\frac{\sin^{m-1} x\, \Delta^{r+2}}{(m+r+1)k^2} + \frac{m-1}{(m+r+1)k^2}\int \sin^{m-2} x \cos x\, \Delta^r\, dx$$

For $m = 3$ or $n = 3$:
