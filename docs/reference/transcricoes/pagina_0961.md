# Bessel Functions and Functions Associated with Them
**912** ... **8.411**

**8.41 Integral representations of the functions $J_\nu(z)$ and $N_\nu(z)$**

8.411

1.$^{11}$ $$\begin{aligned} J_n(z) &= \frac{1}{2\pi}\int_{-\pi}^{\pi} e^{-ni\theta+iz\sin\theta}\,d\theta \\ &= \frac{1}{\pi}\int_{0}^{\pi} \cos\left(n\theta - z\sin\theta\right)\,d\theta \qquad [n=0,1,2,\ldots] \end{aligned}$$ WH

2. $$J_{2n}(z) = \frac{1}{\pi}\int_{0}^{\pi} \cos 2n\theta \cos\left(z\sin\theta\right)\,d\theta = \frac{2}{\pi}\int_{0}^{\pi/2} \cos 2n\theta \cos\left(z\sin\theta\right)\,d\theta$$
$$[n \text{ an integer}]$$ WA 30(7)

3.$^{11}$ $$\begin{aligned} J_{2n+1}(z) &= \frac{1}{\pi}\int_{0}^{\pi} \sin(2n+1)\theta \sin\left(z\sin\theta\right)\,d\theta \\ &= \frac{2}{\pi}\int_{0}^{\pi/2} \sin(2n+1)\theta \sin\left(z\sin\theta\right)\,d\theta \qquad [n \text{ an integer}] \end{aligned}$$ WA 30(6)

4. $$J_\nu(z) = 2\frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{0}^{\pi/2} \sin^{2\nu}\theta \cos\left(z\cos\theta\right)\,d\theta$$
$$\left[\operatorname{Re}\nu > -\frac{1}{2}\right]$$ WH

5. $$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{0}^{\pi} \sin^{2\nu}\theta \cos\left(z\cos\theta\right)\,d\theta \qquad \left[\operatorname{Re}\nu > -\frac{1}{2}\right]$$

6. $$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{-\pi/2}^{\pi/2} \cos\left(z\sin\theta\right)\cos^{2\nu}\theta\,d\theta$$
$$\left[\operatorname{Re}\nu > -\frac{1}{2}\right]$$ KU 65(5), WA 35(4)a

7. $$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{0}^{\pi} e^{\pm iz\cos\varphi}\sin^{2\nu}\varphi\,d\varphi \qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right]$$ WH

8. $$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{-1}^{1} \left(1-t^2\right)^{\nu-\frac{1}{2}} \cos zt\,dt \qquad \left[\operatorname{Re}\nu > -\frac{1}{2}\right]$$ KU 65(6), WH

9. $$J_\nu(x) = 2\frac{\left(\frac{x}{2}\right)^{-\nu}}{\Gamma\left(\frac{1}{2}-\nu\right)\Gamma\left(\frac{1}{2}\right)}\int_{1}^{\infty} \frac{\sin xt}{\left(t^2-1\right)^{\nu+\frac{1}{2}}}\,dt \qquad \left[-\frac{1}{2} < \operatorname{Re}\nu < \frac{1}{2}, \quad x>0\right]$$ MO 37

10. $$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{-1}^{1} e^{izt}\left(1-t^2\right)^{\nu-\frac{1}{2}}\,dt \qquad \left[\operatorname{Re}\nu > -\frac{1}{2}\right]$$ WA 34(3)

11. $$J_\nu(x) = \frac{2}{\pi}\int_{0}^{\infty} \sin\left(x\cosh t - \frac{\nu\pi}{2}\right) \cosh\nu t\,dt$$ WA 199(12)

12. $$J_\nu(z) = \frac{2^{\nu+1}z^\nu}{\Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)}\int_{0}^{\pi/2} \frac{\left(\cos^{\nu-\frac{1}{2}}\theta\right)\sin\left(z-\nu\theta+\frac{1}{2}\theta\right)}{\sin^{2\nu+1}\theta} e^{-2z\cot\theta}\,d\theta$$
$$\left[|\arg z| < \frac{\pi}{2}, \quad \operatorname{Re}\left(\nu+\frac{1}{2}\right) > 0\right]$$ WH
