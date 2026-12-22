# Bessel functions and the logarithm, or arctangent
**747** ... **6.775**

**6.76 Combinations of Bessel, trigonometric, and hyperbolic functions**

**6.761** $$\int_0^\infty \cosh x \cos{(2a \sinh x)}\, J_\nu\left(be^x\right) J_\nu\left(be^{-x}\right)\, dx = \frac{J_{2\nu}\left(2\sqrt{b^2-a^2}\right)}{2\sqrt{b^2-a^2}} \quad [0<a<b,\quad \operatorname{Re}\nu>-1]$$
$$\begin{aligned} &= 0 \qquad [0<b<a,\quad \operatorname{Re}\nu>-1] \end{aligned}$$
ET II 359(10)

**6.762** $$\begin{aligned} \int_0^\infty \cosh x \sin{(2a \sinh x)}\left[J_\nu\left(be^x\right) Y_\nu\left(be^{-x}\right) - Y_\nu\left(be^x\right) J_\nu\left(be^{-x}\right)\right] dx &= 0 \quad [0<a<b,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \\ &= -\frac{2}{\pi}\cos{(\nu\pi)}\left(a^2-b^2\right)^{-1/2} K_{2\nu}\left[2\left(a^2-b^2\right)^{1/2}\right] \quad [0<b<a,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \end{aligned}$$
ET II 360(12)

**6.763** $$\begin{aligned} \int_0^\infty \cosh x \cos{(2a \sinh x)}\, Y_\nu\left(be^x\right) Y_\nu\left(be^{-x}\right)\, dx &= -\frac{1}{2}\left(b^2-a^2\right)^{-1/2} J_{2\nu}\left[2\left(b^2-a^2\right)^{1/2}\right] \quad [0<a<b,\quad |\operatorname{Re}\nu|<1] \\ &= \frac{2}{\pi}\cos{(\nu\pi)}\left(a^2-b^2\right)^{-1/2} K_{2\nu}\left[2\left(a^2-b^2\right)^{1/2}\right] \quad [0<b<a,\quad |\operatorname{Re}\nu|<1] \end{aligned}$$
ET II 360(11)

**6.77 Combinations of Bessel functions and the logarithm, or arctangent**

**6.771** $$\int_0^\infty x^{\mu+\frac{1}{2}} \ln x\, J_\nu(ax)\, dx = \frac{2^{\mu-\frac{1}{2}}\, \Gamma\left(\frac{\mu+\nu}{2}+\frac{3}{4}\right)}{\Gamma\left(\frac{\nu-\mu}{2}+\frac{1}{4}\right) a^{\mu+\frac{3}{2}}}\left[\psi\left(\frac{\mu+\nu}{2}+\frac{3}{4}\right) + \psi\left(\frac{\nu-\mu}{2}+\frac{1}{4}\right) - \ln\frac{a^2}{4}\right]$$
$$[a>0,\quad -\operatorname{Re}\nu-\tfrac{3}{2}<\operatorname{Re}\mu<0]$$
ET II 32(25)

**6.772**
1. $$\int_0^\infty \ln x\, J_0(ax)\, dx = -\frac{1}{a}\left[\ln(2a)+\boldsymbol{C}\right]$$ WA 430(4)a, ET II 10(27)
2. $$\int_0^\infty \ln x\, J_1(ax)\, dx = -\frac{1}{a}\left[\ln\left(\frac{a}{2}\right)+\boldsymbol{C}\right]$$ ET II 19(11)
3. $$\int_0^\infty \ln\left(a^2+x^2\right) J_1(bx)\, dx = \frac{2}{b}\left[K_0(ab)+\ln a\right]$$ ET II 19(12)
4. $$\int_0^\infty J_1(tx)\ln\sqrt{1+t^4}\, dt = \frac{2}{x}\operatorname{ker} x$$ MO 46

**6.773** $$\int_0^\infty \frac{\ln\left(x+\sqrt{x^2+a^2}\right)}{\sqrt{x^2+a^2}}\, J_0(bx)\, dx = \left[\frac{1}{2}K_0^2\left(\frac{ab}{2}\right) + \ln a\, I_0\left(\frac{ab}{2}\right) K_0\left(\frac{ab}{2}\right)\right]$$
$$[a>0,\quad b>0]$$
ET II 10(28)

**6.774** $$\int_0^\infty \ln\frac{\sqrt{x^2+a^2}+x}{\sqrt{x^2+a^2}-x}\, J_0(bx)\, \frac{dx}{\sqrt{x^2+a^2}} = K_0^2\left(\frac{ab}{2}\right) \quad [\operatorname{Re}a>0,\quad b>0]$$
ET II 10(29)

**6.775** $$\begin{aligned} \int_0^\infty x\left[\ln\left(1+\sqrt{a^2+x^2}\right)-\ln x\right] J_0(bx)\, dx &= \frac{1}{b^2}\left(1-e^{-ab}\right) \\ &\quad [\operatorname{Re}a>0,\quad b>0] \end{aligned}$$
ET II 12(55)
