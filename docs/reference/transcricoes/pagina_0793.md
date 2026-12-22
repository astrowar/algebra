# Bessel Functions
**744** ... **6.753**

4.$^{10}$
$$
\begin{aligned}
&\sqrt{\frac{\pi}{2}} \int_0^\infty e^{-zx} J_{\nu+1/2}(ax) J_\nu(\rho x) \frac{dx}{\sqrt{x}} \\
&\quad = a^{\nu+1/2} \rho^\nu \int_0^{1/\ell_2} \frac{1}{\ell_2^{2\nu}} \frac{1}{\sqrt{1 - a^2/\ell_2^2}} \, d\left(\frac{1}{\ell_2}\right) \\
&\quad = a^{-\nu-1/2} \rho^\nu \int_0^{a/\ell_2} x^{2\nu} \frac{dx}{\sqrt{1 - x^2}} \qquad \left[\nu > -\frac{1}{2}, \quad \operatorname{Re} z > |\operatorname{Im} a| + |\operatorname{Im} \rho|\right]
\end{aligned}
$$

5.$^{10}$
$$
\begin{aligned}
&\int_0^\infty e^{-zx} \sin(ax) J_1(\rho x) \frac{dx}{x^2} = \frac{\sqrt{\ell_2^2 - a^2} \left(a - \sqrt{a^2 - \ell_1^2}\right)^2}{2a\rho} + \frac{\rho}{2} \arcsin\left(\frac{a}{\ell_2}\right) \\
&\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad \left[\operatorname{Re} z > |\operatorname{Im} a| + |\operatorname{Im} \rho|\right]
\end{aligned}
$$

**6.753**

1.$^{8}$
$$
\begin{aligned}
&\int_0^\infty \frac{\sin(xa \sin \psi)}{x} e^{-xa \cos \varphi \cos \psi} J_\nu(xa \sin \varphi) \, dx = \nu^{-1} \left(\tan \frac{\varphi}{2}\right)^\nu \sin(\nu \psi) \\
&\quad\quad \left[\operatorname{Re} \nu > -1, \quad a > 0, \quad 0 < \varphi < \frac{\pi}{2}, \quad 0 < \psi < \frac{\pi}{2}\right] \quad \text{ET II 33(10)}
\end{aligned}
$$

2.
$$
\begin{aligned}
&\int_0^\infty \frac{\cos(xa \sin \psi)}{x} e^{-xa \cos \varphi \cos \psi} J_\nu(xa \sin \varphi) \, dx = \nu^{-1} \left(\tan \frac{\varphi}{2}\right)^\nu \cos(\nu \psi) \\
&\quad\quad \left[\operatorname{Re} \nu > 0, \quad a > 0, \quad 0 < \varphi, \quad \psi < \frac{\pi}{2}\right] \\
&\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad\quad \text{ET II 38(35)}
\end{aligned}
$$

3.$^{8}$
$$
\begin{aligned}
&\int_0^\infty x^{\nu+1} e^{-sx} \sin(bx) J_\nu(ax) \, dx = -\frac{2(2a)^\nu}{\sqrt{\pi}} \Gamma\left(\nu + \frac{3}{2}\right) R^{-2\nu-3} \left[b \cos\left(\nu + \frac{3}{2}\right)\varphi + s \sin\left(\nu + \frac{3}{2}\right)\varphi\right] \\
&\quad\quad \left[\operatorname{Re} \nu > -\frac{3}{2}, \quad \operatorname{Re} s > |\operatorname{Im} a| + |\operatorname{Im} b|,\right. \\
&\quad\quad \left. R^4 = \left(s^2 + a^2 - b^2\right)^2 + 4b^2 s^2, \quad \varphi = \arg\left(s^2 + a^2 - b^2 - 2ibs\right)\right]
\end{aligned}
$$

4.$^{8}$
$$
\begin{aligned}
&\int_0^\infty x^{\nu+1} e^{-sx} \cos(bx) J_\nu(ax) \, dx = \frac{2(2a)^\nu}{\sqrt{\pi}} \Gamma\left(\nu + \frac{3}{2}\right) R^{-2\nu-3} \left[s \cos\left(\nu + \frac{3}{2}\right)\varphi - b \sin\left(\nu + \frac{3}{2}\right)\varphi\right], \\
&\quad\quad \left[\operatorname{Re} \nu > -1, \quad \operatorname{Re} s > |\operatorname{Im} a| + |\operatorname{Im} b|,\right. \\
&\quad\quad \left. R^4 = \left(s^2 + a^2 - b^2\right)^2 + 4b^2 s^2, \quad \varphi = \arg\left(s^2 + a^2 - b^2 - 2ibs\right)\right]
\end{aligned}
$$

5.$^{10}$
$$
\begin{aligned}
&\int_0^\infty x^\nu e^{-ax \cos \varphi \cos \psi} \sin(ax \sin \psi) J_\nu(ax \sin \varphi) \, dx \\
&\quad\quad = 2^\nu \frac{\Gamma\left(\nu + \frac{1}{2}\right)}{\sqrt{\pi}} a^{-\nu-1} (\sin \varphi)^\nu \left(\cos^2 \psi + \sin^2 \psi \cos^2 \varphi\right)^{-\nu - \frac{1}{2}} \sin\left[\left(\nu + \frac{1}{2}\right) \beta\right] \\
&\tan \frac{\beta}{2} = \tan \psi \cos \varphi \qquad \left[a > 0, \quad 0 < \varphi < \frac{\pi}{2}, \quad 0 < \psi < \frac{\pi}{2}, \quad \operatorname{Re} \nu > -1\right] \quad \text{ET II 34(12)}
\end{aligned}
$$
