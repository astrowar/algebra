# Euler's Integrals of the First and Second Kinds
**908** ... **8.380**

**8.38 The beta function (Euler's integral of the first kind): $\mathrm{B}(x,y)$**

**Integral representation**

**8.380**

1. $$\begin{aligned}
\mathrm{B}\left(x,y\right) &= \int_0^1 t^{x-1}(1-t)^{y-1}\, dt^* \\
&= 2\int_0^1 t^{2x-1}\left(1-t^2\right)^{y-1} dt \qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]
\end{aligned}$$ FI II 774(1)

2. $$\mathrm{B}(x,y) = 2\int_0^{\pi/2} \sin^{2x-1}\varphi \cos^{2y-1}\varphi\, d\varphi \qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]$$ KU 10

3. $$\mathrm{B}(x,y) = \int_0^\infty \frac{t^{x-1}}{(1+t)^{x+y}}\, dt = 2\int_0^\infty \frac{t^{2x-1}}{(1+t^2)^{x+y}}\, dt \qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]$$ FI II 775

4. $$\mathrm{B}(x,y) = 2^{2-y-x}\int_{-1}^1 \frac{(1+t)^{2x-1}(1-t)^{2y-1}}{(1+t^2)^{x+y}}\, dt \qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]$$ MO 7

5. $$\mathrm{B}(x,y) = \int_0^1 \frac{t^{x-1}+t^{y-1}}{(1+t)^{x+y}}\, dt = \int_1^\infty \frac{t^{x-1}+t^{y-1}}{(1+t)^{x+y}}\, dt \qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]$$ BI (1)(15)

6. $$\begin{aligned}
\mathrm{B}(x,y) &= \frac{1}{2^{x+y-1}}\int_0^1 \left[(1+t)^{x-1}(1-t)^{y-1} + (1+t)^{y-1}(1-t)^{x-1}\right] dt \\
&\qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0]
\end{aligned}$$ BI (1)(15)

7. $$\begin{aligned}
\mathrm{B}\left(x,y\right) &= z^y (1+z)^x \int_0^1 \frac{t^{x-1}(1-t)^{y-1}}{(t+z)^{x+y}}\, dt \\
&\qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0,\quad 0 > z > -1,\quad \operatorname{Re}(x+y) < 1]
\end{aligned}$$ NH 163(8)

8. $$\begin{aligned}
\mathrm{B}(x,y) &= z^y (1+z)^x \int_0^{\pi/2} \frac{\cos^{2x-1}\varphi \sin^{2y-1}\varphi}{(z+\cos^2\varphi)^{x+y}}\, d\varphi \\
&\qquad [\operatorname{Re} x > 0,\quad \operatorname{Re} y > 0,\quad 0 > z > -1,\quad \operatorname{Re}(x+y) < 1]
\end{aligned}$$ NH 163(8)

See also **3.196** 3, **3.198**, **3.199**, **3.215**, **3.238** 3, **3.251** 1–3, 11, **3.253**, **3.312** 1, **3.512** 1 and 2, **3.541** 1, **3.542** 1, **3.621** 5, **3.623** 1, **3.631** 1, 8, 9, **3.632** 2, **3.633** 1, 4, **3.634** 1, 2, **3.637**, **3.642** 1, **3.667** 8, **3.681** 2.

9. $$\mathrm{B}(x,x) = \frac{1}{2^{2x-2}}\int_0^1 \left(1-t^2\right)^{x-1} dt = \frac{1}{2^{2x-1}}\int_0^1 \frac{(1-t)^{x-1}}{\sqrt{t}}\, dt$$
See **8.384** 4, **8.382** 3, and also **3.621** 1, **3.642** 2, **3.665** 1, **3.821** 6, **3.839** 6.

10. $$\mathrm{B}(x+y, x-y) = 4^{1-x}\int_0^\infty \frac{\cosh 2yt}{\cosh^{2x} t}\, dt \qquad [\operatorname{Re} x > |\operatorname{Re} y|,\quad \operatorname{Re} x > 0]$$ MO 9

11. $$\begin{aligned}
\mathrm{B}\left(x, \frac{y}{z}\right) &= z\int_0^1 (1-t^z)^{x-1} t^{y-1}\, dt \\
&\qquad \left[\operatorname{Re} z > 0,\quad \operatorname{Re} \frac{y}{z} > 0,\quad \operatorname{Re} x > 0\right]
\end{aligned}$$ FI II 787a

---

\*This equation is used as the definition of the function $\mathrm{B}(x,y)$.
