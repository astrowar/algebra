# Trigonometric and exponential functions
**495** ... **3.932**

**3.926** **Notation:**

$$u=\sqrt{\frac{\sqrt{a^2+\beta^2}+\beta}{2}},\qquad v=\sqrt{\frac{\sqrt{a^2+\beta^2}-\beta}{2}}$$

1. $$\int_0^\infty e^{-\left(\beta x^2+\frac{\gamma}{x^2}\right)}\sin ax^2\,dx=\frac{1}{2}\sqrt{\frac{\pi}{a^2+\beta^2}}\,e^{-2u\sqrt{\gamma}}\,[\,v\cos\left(2v\sqrt{\gamma}\right)+u\sin\left(2v\sqrt{\gamma}\right)]$$

$$[\operatorname{Re}\beta>0,\quad \operatorname{Re}\gamma>0]$$ BI (268)(14)

2. $$\int_0^\infty e^{-\left(\beta x^2+\frac{\gamma}{x^2}\right)}\cos ax^2\,dx=\frac{1}{2}\sqrt{\frac{\pi}{a^2+\beta^2}}\,e^{-2u\sqrt{\gamma}}\,[\,u\cos\left(2v\sqrt{\gamma}\right)-v\sin\left(2v\sqrt{\gamma}\right)]$$

$$[\operatorname{Re}\beta>0,\quad \operatorname{Re}\gamma>0]$$ BI (268)(15)

**3.927** $$\int_0^\infty e^{-\frac{p}{x}}\sin^2\frac{a}{x}\,dx=a\arctan\frac{2a}{p}+\frac{p}{4}\ln\frac{p^2}{p^2+4a^2}$$

$$[a>0,\quad p>0]$$ LI (268)(4)

**3.928**

1. $$\int_0^\infty \exp\left[-\left(p^2x^2+\frac{q^2}{x^2}\right)\right]\sin\left(a^2x^2+\frac{b^2}{x^2}\right)dx=\frac{\sqrt{\pi}}{2r}e^{-2rs\cos(A+B)}\sin\left\{A+2rs\sin(A+B)\right\}$$

BI (268)(22)

2. $$\int_0^\infty \exp\left[-\left(p^2x^2+\frac{q^2}{x^2}\right)\right]\cos\left(a^2x^2+\frac{b^2}{x^2}\right)dx=\frac{\sqrt{\pi}}{2r}e^{-2rs\cos(A+B)}\cos\left\{A+2rs\sin(A+B)\right\}$$

BI (268)(23)

**3.929** $$\int_0^\infty\left[e^{-x}\cos\left(p\sqrt{x}\right)+pe^{-x^2}\sin px\right]dx=1$$ LI (268)(3)

**Notation:** For the formulas in **3.928**: $a^2+p^2>0$, $r=\sqrt[4]{a^4+p^4}$, $s=\sqrt[4]{b^4+q^4}$, $A=\frac{1}{2}\arctan\frac{a^2}{p^2}$, and $B=\frac{1}{2}\arctan\frac{b^2}{q^2}$.

**3.93 Trigonometric and exponential functions of trigonometric functions**

**3.931**

1. $$\int_0^{\pi/2}e^{-p\cos x}\sin\left(p\sin x\right)dx=\operatorname{Ei}(-p)-\operatorname{ci}(p)$$ NT 13(27)

2. $$\int_0^\pi e^{-p\cos x}\sin\left(p\sin x\right)dx=-\int_{-\pi}^0 e^{-p\cos x}\sin\left(p\sin x\right)dx=-2\operatorname{shi}(p)$$ GW (337)(11b)

3. $$\int_0^{\pi/2}e^{-p\cos x}\cos\left(p\sin x\right)dx=-\operatorname{si}(p)$$ NT 13(26)

4. $$\int_0^{\pi/2}e^{-p\cos x}\cos\left(p\sin x\right)dx=\frac{1}{2}\int_0^{2\pi}e^{-p\cos x}\cos\left(p\sin x\right)dx=\pi$$ GW (337)(11a)

**3.932**

1. $$\int_0^\pi e^{p\cos x}\sin\left(p\sin x\right)\sin mx\,dx=\frac{1}{2}\int_0^{2\pi}e^{p\cos x}\sin\left(p\sin x\right)\sin mx\,dx=\frac{\pi}{2}\cdot\frac{p^m}{m!}$$

BI (277)(7), GW (337)(13a)
