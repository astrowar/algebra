# Bessel and trigonometric functions and powers
**739** ... **6.731**

**6.728**

1. $$\begin{aligned}
\int_0^\infty x \sin\left(ax^2\right) J_\nu(bx)\, dx
&= \frac{\sqrt{\pi} b}{8 a^{3/2}} \left[ \cos\left(\frac{b^2}{8a} - \frac{\nu\pi}{4}\right) J_{\frac{1}{2}\nu-\frac{1}{2}}\left(\frac{b^2}{8a}\right) - \sin\left(\frac{b^2}{8a} - \frac{\nu\pi}{4}\right) J_{\frac{1}{2}\nu+\frac{1}{2}}\left(\frac{b^2}{8a}\right) \right] \\
&\qquad [a > 0,\quad b > 0,\quad \operatorname{Re}\nu > -4]
\end{aligned}$$ ET II 34(14)

2. $$\begin{aligned}
\int_0^\infty x \cos\left(ax^2\right) J_\nu(bx)\, dx
&= \frac{\sqrt{\pi} b}{8 a^{3/2}} \left[ \cos\left(\frac{b^2}{8a} - \frac{\nu\pi}{4}\right) J_{\frac{1}{2}\nu+\frac{1}{2}}\left(\frac{b^2}{8a}\right) + \sin\left(\frac{b^2}{8a} - \frac{\nu\pi}{4}\right) J_{\frac{1}{2}\nu-\frac{1}{2}}\left(\frac{b^2}{8a}\right) \right] \\
&\qquad [a > 0,\quad b > 0,\quad \operatorname{Re}\nu > -2]
\end{aligned}$$ ET II 38(39)

3. $$\int_0^\infty J_0(\beta x) \sin\left(\alpha x^2\right) x\, dx = \frac{1}{2\alpha} \cos\frac{\beta^2}{4\alpha} \qquad [\alpha > 0,\quad \beta > 0]$$ MO 47

4. $$\int_0^\infty J_0(\beta x) \cos\left(\alpha x^2\right) x\, dx = \frac{1}{2\alpha} \sin\frac{\beta^2}{4\alpha} \qquad [\alpha > 0,\quad \beta > 0]$$ MO 47

5. $$\begin{aligned}
\int_0^\infty x^{\nu+1} \sin\left(ax^2\right) J_\nu(bx)\, dx &= \frac{b^\nu}{2^{\nu+1} a^{\nu+1}} \cos\left(\frac{b^2}{4a} - \frac{\nu\pi}{2}\right) \\
&\qquad [a > 0,\quad b > 0,\quad -2 < \operatorname{Re}\nu < \tfrac{1}{2}]
\end{aligned}$$ ET II 34(15)

6. $$\begin{aligned}
\int_0^\infty x^{\nu+1} \cos\left(ax^2\right) J_\nu(bx)\, dx &= \frac{b^\nu}{2^{\nu+1} a^{\nu+1}} \sin\left(\frac{b^2}{4a} - \frac{\nu\pi}{2}\right) \\
&\qquad [a > 0,\quad b > 0,\quad -1 < \operatorname{Re}\nu < \tfrac{1}{2}]
\end{aligned}$$ ET II 38(40)

**6.729**

1. $$\begin{aligned}
\int_0^\infty x \sin\left(ax^2\right) J_\nu(bx) J_\nu(cx)\, dx &= \frac{1}{2a} \cos\left(\frac{b^2 + c^2}{4a} - \frac{\nu\pi}{2}\right) J_\nu\left(\frac{bc}{2a}\right) \\
&\qquad [a > 0,\quad b > 0,\quad c > 0,\quad \operatorname{Re}\nu > -2]
\end{aligned}$$ ET II 51(26)

2. $$\begin{aligned}
\int_0^\infty x \cos\left(ax^2\right) J_\nu(bx) J_\nu(cx)\, dx &= \frac{1}{2a} \sin\left(\frac{b^2 + c^2}{4a} - \frac{\nu\pi}{2}\right) J_\nu\left(\frac{bc}{2a}\right) \\
&\qquad [a > 0,\quad b > 0,\quad c > 0,\quad \operatorname{Re}\nu > -1]
\end{aligned}$$ ET II 51(27)

**6.731**

1.$^{11}$ $$\begin{aligned}
\int_0^\infty x \sin\left(ax^2\right) J_\nu\left(bx^2\right) J_{2\nu}(2cx)\, dx
&= \frac{1}{2\sqrt{b^2 - a^2}} \sin\left(\frac{ac^2}{b^2 - a^2}\right) J_\nu\left(\frac{bc^2}{b^2 - a^2}\right) \qquad [0 < a < b,\quad \operatorname{Re}\nu > -1] \\
&= \frac{1}{2\sqrt{a^2 - b^2}} \cos\left(\frac{ac^2}{a^2 - b^2}\right) J_\nu\left(\frac{bc^2}{a^2 - b^2}\right) \qquad [0 < b < a,\quad \operatorname{Re}\nu > -1]
\end{aligned}$$ ET II 356(41)a
