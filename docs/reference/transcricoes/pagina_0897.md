# Parabolic Cylinder Functions
**848** ... **7.755**

4. $$\begin{aligned}
\int_0^\infty x^{\nu+1} e^{-\frac{1}{4}x^2} \left\{ [1 \mp 2\cos(\nu\pi)] D_{2\nu+2}(x) + D_{2\nu+2}(-x) \right\} J_\nu(xy)\, dx \\
&= \pm y^\nu e^{-\frac{1}{4}y^2} \left\{ [1 \mp 2\cos(\nu\pi)] D_{2\nu+2}(y) + D_{2\nu+2}(-y) \right\} \\
&\quad [y>0, \quad \operatorname{Re}\nu > -1] \qquad \text{ET II 78(17, 18)}
\end{aligned}$$

**7.755**

1. $$\begin{aligned}
\int_0^\infty x^{-1/2} D_\nu\left(\sqrt{ax}\right) D_{-\nu-1}\left(\sqrt{ax}\right) J_0(xy)\, dx \\
&= 2^{-3/2}\pi a^{-1/2} P^{\frac{1}{2}\nu+\frac{1}{4}}_{-\frac{1}{4}} \left[ \left(1+\frac{4y^2}{a^2}\right)^{1/2} \right] P^{\frac{1}{2}\nu-\frac{1}{4}}_{\frac{1}{4}} \left[ \left(1+\frac{4y^2}{a^2}\right)^{1/2} \right] \\
&\quad [y>0, \operatorname{Re} a > 0] \qquad \text{ET II 17(43)}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty x^{1/2} D_{-\frac{1}{2}-\nu}\left(a e^{\frac{1}{4}\pi i} x^{1/2}\right) D_{-\frac{1}{2}-\nu}\left(a e^{-\frac{1}{4}\pi i} x^{1/2}\right) J_\nu(xy)\, dx \\
&= 2^{-\nu}\pi^{1/2} y^{-\nu-1} \left(a^2+2y\right)^{-1/2} \left[\Gamma\left(\nu+\frac{1}{2}\right)\right]^{-1} \left[ (a^2+2y)^{1/2} - a \right]^{2\nu} \\
&\quad \left[y>0, \quad \operatorname{Re} a > 0, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 80(27)}
\end{aligned}$$

3. $$\begin{aligned}
a\int_0^\infty D_{-\frac{1}{2}-\nu}\left(a e^{\frac{1}{4}\pi i} x^{-1/2}\right) D_{-\frac{1}{2}-\nu}\left(a e^{-\frac{1}{4}\pi i} x^{-1/2}\right) J_\nu(xy)\, dx \\
&= 2^{1/2}\pi^{1/2} y^{-1} \left[\Gamma\left(\nu+\frac{1}{2}\right)\right]^{-1} \exp\left[-a(2y)^{1/2}\right] \\
&\quad \left[y>0, \quad \operatorname{Re} a > 0, \quad e\operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 80(28)a}
\end{aligned}$$

4. $$\begin{aligned}
\int_0^\infty x^{1/2} D_{\nu-\frac{1}{2}}\left(a x^{-1/2}\right) D_{-\nu-\frac{1}{2}}\left(a x^{-1/2}\right) Y_\nu(xy)\, dx \\
&= y^{-3/2} \exp\left(-a y^{1/2}\right) \sin\left[a y^{1/2} - \frac{1}{2}\left(\nu-\frac{1}{2}\right)\pi\right] \\
&\quad \left[y>0, \quad |\arg a| < \frac{1}{4}\pi\right] \qquad \text{ET II 115(40)}
\end{aligned}$$

5. $$\begin{aligned}
\int_0^\infty x^{1/2} D_{\nu-\frac{1}{2}}\left(a x^{-1/2}\right) D_{-\nu-\frac{1}{2}}\left(a x^{-1/2}\right) K_\nu(xy)\, dx = 2^{-1} y^{-3/2}\pi \exp\left[-a(2y)^{1/2}\right] \\
&\quad \left[\operatorname{Re} y > 0, \quad |\arg a| < \frac{1}{4}\pi\right] \qquad \text{ET II 151(81)}
\end{aligned}$$

**Combinations of parabolic cylinder and Struve functions**

**7.756** $$\begin{aligned}
\int_0^\infty x^{-\nu} e^{-\frac{1}{4}x^2} \left[D_\mu(x) - D_\mu(-x)\right] \mathbf{H}_\nu(xy)\, dx \\
&= \frac{2^{3/2}\,\Gamma\left(\frac{1}{2}\mu+\frac{1}{2}\right)}{\Gamma\left(\frac{1}{2}\mu+\nu+1\right)} y^{\mu+\nu} \sin\left(\frac{1}{2}\mu\pi\right) {}_1F_1\left(\frac{1}{2}\mu+\frac{1}{2};\, \frac{1}{2}\mu+\nu+1;\, -\frac{1}{2}y^2\right) \\
&\quad \left[y>0, \quad \operatorname{Re}(\mu+\nu) > -\frac{3}{2}, \quad \operatorname{Re}\mu > -1\right] \qquad \text{ET II 171(41)}
\end{aligned}$$
