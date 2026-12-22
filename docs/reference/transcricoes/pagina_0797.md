# Bessel Functions
**748** ... **6.776**

**6.776** $$\int_0^\infty x \ln \left(1 + \frac{a^2}{x^2}\right) J_0(bx) \, dx = \frac{2}{b} \left[\frac{1}{b} - a K_1(ab)\right] \qquad [\operatorname{Re} a > 0, \quad b > 0]$$ ET II 10(30)

**6.777** $$\int_0^\infty J_1(tx) \arctan t^2 \, dt = -\frac{2}{x} \operatorname{kei} x$$ MO 46

**6.78 Combinations of Bessel and other special functions**

**6.781** $$\begin{aligned}
\int_0^\infty \operatorname{si}(ax) J_0(bx) \, dx &= -\frac{1}{b} \arcsin \left(\frac{b}{a}\right) \qquad [0 < b < a] \\
&= 0 \qquad [0 < a < b]
\end{aligned}$$

ET II 13(6)

**6.782**

1. $$\int_0^\infty \operatorname{Ei}(-x) J_0(2\sqrt{zx}) \, dx = \frac{e^{-z} - 1}{z}$$ NT 60(4)

2. $$\int_0^\infty \operatorname{si}(x) J_0(2\sqrt{zx}) \, dx = -\frac{\sin z}{z}$$ NT 60(6)

3. $$\int_0^\infty \operatorname{ci}(x) J_0(2\sqrt{zx}) \, dx = \frac{\cos z - 1}{z}$$ NT 60(5)

4. $$\int_0^\infty \operatorname{Ei}(-x) J_1(2\sqrt{zx}) \frac{dx}{\sqrt{x}} = \frac{\operatorname{Ei}(-z) - \boldsymbol{C} - \ln z}{\sqrt{z}}$$ NT 60(7)

5. $$\int_0^\infty \operatorname{si}(x) J_1(2\sqrt{zx}) \frac{dx}{\sqrt{x}} = -\frac{\frac{\pi}{2} - \operatorname{si}(z)}{\sqrt{z}}$$ NT 60(9)

6. $$\int_0^\infty \operatorname{ci}(z) J_1(2\sqrt{zx}) \frac{dx}{\sqrt{x}} = \frac{\operatorname{ci}(z) - \boldsymbol{C} - \ln z}{\sqrt{z}}$$ NT 60(8)

7. $$\int_0^\infty \operatorname{Ei}(-x) Y_0(2\sqrt{zx}) \, dx = \frac{\boldsymbol{C} + \ln z - e^2 \operatorname{Ei}(-z)}{\pi z}$$ NT 63(5)

**6.783**

1. $$\int_0^\infty x \operatorname{si}(a^2 x^2) J_0(bx) \, dx = -\frac{2}{b^2} \sin \left(\frac{b^2}{4a^2}\right) \qquad [a > 0]$$ ET II 13(7)a

2. $$\int_0^\infty x \operatorname{ci}(a^2 x^2) J_0(bx) \, dx = \frac{2}{b^2} \left[1 - \cos \left(\frac{b^2}{4a^2}\right)\right] \qquad [a > 0]$$ ET II 13(8)a

3. $$\int_0^\infty \operatorname{ci}(a^2 x^2) J_0(bx) \, dx = \frac{1}{b} \left[\operatorname{ci} \left(\frac{b^2}{4a^2}\right) + \ln \left(\frac{b^2}{4a^2}\right) + 2\boldsymbol{C}\right] \qquad [a > 0]$$ ET II 13(8)a

4. $$\int_0^\infty \operatorname{si}(a^2 x^2) J_1(bx) \, dx = \frac{1}{b} \left[-\operatorname{si} \left(\frac{b^2}{4a^2}\right) - \frac{\pi}{2}\right] \qquad [a > 0]$$ ET II 20(25)a

**6.784**

1. $$\begin{aligned}
\int_0^\infty x^{\nu+1} [1 - \Phi(ax)] J_\nu(bx) \, dx &= a^{-\nu} \frac{\Gamma\left(\nu + \frac{3}{2}\right)}{b^2 \Gamma(\nu + 2)} \exp \left(-\frac{b^2}{8a^2}\right) M_{\frac{1}{2}\nu + \frac{1}{2}, \frac{1}{2}\nu + \frac{1}{2}} \left(\frac{b^2}{4a^2}\right) \\
&\qquad \left[|\arg a| < \frac{\pi}{4}, \quad b > 0, \quad \operatorname{Re} \nu > -1\right]
\end{aligned}$$ ET II 92(22)
