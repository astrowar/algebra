# Introduction
**250** ... **3.034**

$$\int_0^\infty f(x) \frac{\sin x}{x} dx = \int_0^{\frac{\pi}{2}} f(x) dx$$ LO V 277(3)

2. If $f(x+\pi) = -f(x)$ and $f(-x) = f(x)$, then

$$\int_0^\infty f(x) \frac{\sin x}{x} dx = \int_0^{\frac{\pi}{2}} f(x) \cos x dx$$ LO V 279(4)

In formulas **3.033**, it is assumed that the integrals in the left members of the formulas exist.

**3.034** $$\int_0^\infty \frac{f(px)-f(qx)}{x} dx = [f(0)-f(+\infty)] \ln \frac{q}{p},$$

if $f(x)$ is continuous for $x \ge 0$ and if there exists a finite limit $f(+\infty) = \lim_{x \to +\infty} f(x)$. FI II 633

**3.035**

1. $$\int_0^\pi \frac{f(\alpha+e^{xi})+f(\alpha+e^{-xi})}{1+2p\cos x+p^2} dx = \frac{2\pi}{1-p^2} f(\alpha+p) \quad [|p|<1]$$ LA 230(16)

2. $$\int_0^\pi \frac{1-p\cos x}{1-2p\cos x+p^2} \{f(\alpha+e^{xi})+f(\alpha+e^{-xi})\} dx = \pi \{f(\alpha+p)+f(\alpha)\} \quad [|p|<1]$$ BE 169

3. $$\int_0^\pi \frac{f(\alpha+e^{-xi})-f(\alpha+e^{xi})}{1-2p\cos x+p^2} \sin x dx = \frac{\pi}{\pi} \{f(\alpha+p)-f(\alpha)\} \quad [|p|<1]$$ BE 169

In formulas **3.035**, it is assumed that the function $f$ is analytic in the closed unit circle with its center at the point $\alpha$.

**3.036**

1.$^{11}$ $$\begin{aligned} \int_0^\pi f\left(\frac{\sin^2 x}{1+2p\cos x+p^2}\right) dx &= \int_0^\pi f(\sin^2 x) dx \quad [p^2<1] \\ &= \int_0^\pi f\left(\frac{\sin^2 x}{p^2}\right) dx \quad [p^2 \ge 1] \end{aligned}$$ LA 228(6)

2. $$\int_0^\pi F^{(n)}(\cos x) \sin^{2n} x dx = (2n-1)!! \int_0^\pi F(\cos x) \cos n x dx$$ B 174

**3.037** If $f$ is analytic in the circle of radius $r$ and if

$$f[r(\cos x+i\sin x)] = f_1(r,x)+i f_2(r,x),$$

then

1. $$\int_0^\infty \frac{f_1(r,x)}{p^2+x^2} dx = \frac{\pi}{2p} f(r e^{-p})$$ LA 230(19)

2. $$\int_0^\infty f_2(r,x) \frac{x dx}{p^2+x^2} = \frac{\pi}{2} [f(r e^{-p})-f(0)]$$ LA 230(20)

3. $$\int_0^\infty \frac{f_2(r,x)}{x} dx = \frac{\pi}{2} [f(r)-f(0)]$$ LA 230(21)
