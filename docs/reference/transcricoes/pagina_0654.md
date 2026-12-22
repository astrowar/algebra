# Inverse and direct trigonometric functions
**605** ... **4.573**

**4.55 Combinations of inverse trigonometric functions and exponentials**

**4.551**

1.$^{9}$ $$\int_0^1 (\arcsin x)\, e^{-bx}\, dx = \frac{\pi}{2b}\left[ I_0(b) - \mathbf{L}_0(b) \right] - \frac{\pi e^{-b}}{2b}$$ ET I 160(1)

2. $$\int_0^1 x\, (\arcsin x)\, e^{-bx}\, dx = \frac{\pi}{2b^2}\left[ \mathbf{L}_0(b) - I_0(b) + b\mathbf{L}_1(b) - b I_1(b) \right] + \frac{1}{b}$$ ET I 161(2)

3.$^{9}$ $$\begin{aligned} \int_0^\infty \left( \arctan \frac{x}{a} \right) e^{-bx}\, dx &= \frac{1}{b}\left[ \operatorname{ci}(ab) \sin(ab) - \operatorname{si}(ab) \cos(ab) \right] \\ &\qquad [\operatorname{Re} b > 0] \end{aligned}$$ ET I 161(3)

4.$^{9}$ $$\begin{aligned} \int_0^\infty \left( \operatorname{arccot} \frac{x}{a} \right) e^{-bx}\, dx &= \frac{1}{b}\left[ \frac{\pi}{2} - \operatorname{ci}(ab) \sin(ab) + \operatorname{si}(ab) \cos(ab) \right] \\ &\qquad [\operatorname{Re} b > 0] \end{aligned}$$ ET I 161(4)

**4.552** $$\begin{aligned} \int_0^\infty \frac{\arctan \frac{x}{q}}{e^{2\pi x} - 1}\; dx &= \frac{1}{2}\left[ \ln \Gamma(q) - \left( q - \frac{1}{2} \right) \ln q + q - \frac{1}{2} \ln 2\pi \right] \\ &\qquad [q > 0] \end{aligned}$$ WH

**4.553** $$\int_0^\infty \left( \frac{2}{\pi} \operatorname{arccot} x - e^{-px} \right) \frac{dx}{x} = \boldsymbol{C} + \ln p \qquad [p > 0]$$ NT 66(12)

**4.56 A combination of the arctangent and a hyperbolic function**

**4.561** $$\begin{aligned} \int_{-\infty}^\infty \frac{\arctan e^{-x}}{\cosh^{2q} px}\; dx &= \frac{1}{2} \int_{-\infty}^\infty \frac{\Pi(x)}{\cosh^{2q} px}\; dx = \frac{\sqrt{\pi^3}}{4p}\, \frac{\Gamma(q)}{\Gamma\left( q + \frac{1}{2} \right)} \\ &\qquad [q > 0] \end{aligned}$$ LI (282)(10)

**4.57 Combinations of inverse and direct trigonometric functions**

**4.571** $$\int_0^{\pi/2} \arcsin (k \sin x)\, \frac{\sin x\; dx}{\sqrt{1 - k^2 \sin^2 x}} = -\frac{\pi}{2k} \ln k'$$ BI (344)(2)

**4.572** $$\int_0^\infty \left( \frac{2}{\pi} \operatorname{arccot} x - \cos px \right) dx = \boldsymbol{C} + \ln p \qquad [p > 0]$$ NT 66(12)

**4.573**

1. $$\int_0^\infty \operatorname{arccot} qx \sin px\; dx = \frac{\pi}{2p}\left( 1 - e^{-\frac{p}{q}} \right) \qquad [p > 0,\quad q > 0]$$ BI (347)(1)a

2. $$\begin{aligned} \int_0^\infty \operatorname{arccot} qx \cos px\; dx &= \frac{1}{2p}\left[ e^{-\frac{p}{q}} \operatorname{Ei}\left( \frac{p}{q} \right) - e^{\frac{p}{q}} \operatorname{Ei}\left( -\frac{p}{q} \right) \right] \\ &\qquad [p > 0,\quad q > 0] \end{aligned}$$ BI (347)(2)a

3. $$\begin{aligned} \int_0^\infty \operatorname{arccot} rx\, \frac{\sin px\; dx}{1 \pm 2q \cos px + q^2} &= \pm \frac{\pi}{2pq} \ln \frac{1 \pm q}{1 \pm q e^{-\frac{p}{r}}} \quad [p^2 < 1,\quad r > 0,\quad p > 0] \\ &= \pm \frac{\pi}{2pq} \ln \frac{q \pm 1}{q \pm e^{-\frac{p}{r}}} \quad [q^2 > 1,\quad r > 0,\quad p > 0] \end{aligned}$$ BI (347)(10)
