# Bessel Functions and Functions Associated with Them
**916** ... **8.423**

**8.423**

1. $$H_\nu^{(1)}(z) = -\frac{1}{\pi} \int_{-\infty i}^{-\pi+\infty i} e^{-iz\sin\theta + i\nu\theta}\, d\theta \qquad [\operatorname{Re} z > 0] \qquad \text{WA 197(2)a}$$

2. $$H_\nu^{(2)}(z) = -\frac{1}{\pi} \int_{\pi+\infty i}^{-\infty i} e^{-iz\sin\theta + i\nu\theta}\, d\theta \qquad [\operatorname{Re} z > 0] \qquad \text{WA 197(3)a}$$

The path of integration for **8.423** 1 is shown in the left-hand drawing and for **8.423** 2 in the right-hand drawing.

$$
\begin{array}{c}
-\pi + i\infty \\
y \\
0 \quad x \\
-i\infty
\end{array}
\qquad
\begin{array}{c}
y \quad \pi + i\infty \\
0 \quad x \\
-i\infty
\end{array}
$$

**8.424**

1. $$H_\nu^{(1)}(z)\, J_\nu(\zeta) = \frac{1}{\pi i} \int_0^{\gamma+i\infty} \exp\left[\frac{1}{2}\left(t - \frac{z^2+\zeta^2}{t}\right)\right] I_\nu\left(\frac{z\zeta}{t}\right) \frac{dt}{t}$$
$$[\gamma > 0,\quad \operatorname{Re}\nu > -1,\quad |\zeta| < |z|] \qquad \text{MO 45}$$

2. $$H_\nu^{(2)}(z)\, J_\nu(\zeta) = \frac{i}{\pi} \int_0^{\gamma-i\infty} \exp\left[\frac{1}{2}\left(t - \frac{z^2+\zeta^2}{t}\right)\right] I_\nu\left(\frac{z\zeta}{t}\right) \frac{dt}{t}$$
$$[\gamma > 0,\quad \operatorname{Re}\nu > -1,\quad |\zeta| < |z|] \qquad \text{MO 45}$$

**8.43 Integral representations of the functions $I_\nu(z)$ and $K_\nu(z)$**

**The function $I_\nu(z)$**

**8.431**

1. $$I_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)} \int_{-1}^{1} (1-t^2)^{\nu-\frac{1}{2}}\, e^{\pm zt}\, dt \qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right] \qquad \text{WA 94(9)}$$

2. $$I_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)} \int_{-1}^{1} (1-t^2)^{\nu-\frac{1}{2}} \cosh zt\, dt \qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right] \qquad \text{WA 94(9)}$$

3. $$I_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)} \int_0^{\pi} e^{\pm z\cos\theta} \sin^{2\nu}\theta\, d\theta \qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right] \qquad \text{WA 94(9)}$$

4. $$I_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)} \int_0^{\pi} \cosh(z\cos\theta) \sin^{2\nu}\theta\, d\theta \qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right] \qquad \text{WA 94(9)}$$
