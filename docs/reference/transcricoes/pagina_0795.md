# Bessel Functions
**746** ... **6.756**

8. $$\int_0^\infty x^{-1/2} e^x \cos\left(4a\sqrt{x}\right) K_0(x)\, dx = \sqrt{\frac{\pi}{2}} e^{a^2} K_0\left(a^2\right) \quad [a > 0]$$ ET II 369(40)

9. $$\int_0^\infty x^{-1/2} e^{-x} \cos\left(4a\sqrt{x}\right) K_0(x)\, dx = \frac{1}{\sqrt{2}} \pi^{3/2} e^{-a^2} I_0\left(a^2\right)$$ ET II 369(41)

**6.756**

1. $$\begin{aligned} \int_0^\infty x^{-\frac{1}{2}} e^{-a\sqrt{x}} \sin\left(a\sqrt{x}\right) J_\nu(bx)\, dx \\ = \frac{i}{\sqrt{2\pi b}} \Gamma\left(\nu + \frac{1}{2}\right) D_{-\nu-\frac{1}{2}}\left(\frac{a}{\sqrt{b}}\right) \left[ D_{-\nu-\frac{1}{2}}\left(\frac{ia}{\sqrt{b}}\right) - D_{-\nu-\frac{1}{2}}\left(-\frac{ia}{\sqrt{b}}\right) \right] \\ [a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -1] \end{aligned}$$ ET II 34(17)

2. $$\begin{aligned} \int_0^\infty x^{-\frac{1}{2}} e^{-a\sqrt{x}} \cos\left(a\sqrt{x}\right) J_\nu(bx)\, dx \\ = \frac{1}{\sqrt{2\pi b}} \Gamma\left(\nu + \frac{1}{2}\right) D_{-\nu-\frac{1}{2}}\left(\frac{a}{\sqrt{b}}\right) \left[ D_{-\nu-\frac{1}{2}}\left(\frac{ia}{\sqrt{b}}\right) + D_{-\nu-\frac{1}{2}}\left(-\frac{ia}{\sqrt{b}}\right) \right] \\ [a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}] \end{aligned}$$ ET II 39(42)

3. $$\int_0^\infty x^{-1/2} e^{-a\sqrt{x}} \sin\left(a\sqrt{x}\right) J_0(bx)\, dx = \frac{1}{2b} a I_{\frac{1}{4}}\left(\frac{a^2}{4b}\right) K_{\frac{1}{4}}\left(\frac{a^2}{4b}\right)$$
$$\left[|\arg a| < \frac{\pi}{4}, \quad b > 0\right]$$ ET II 11(40)

4. $$\int_0^\infty x^{-1/2} e^{-a\sqrt{x}} \cos\left(a\sqrt{x}\right) J_0(bx)\, dx = \frac{a}{2b} I_{-\frac{1}{4}}\left(\frac{a^2}{4b}\right) K_{\frac{1}{4}}\left(\frac{a^2}{4b}\right)$$
$$\left[|\arg a| < \frac{\pi}{4}, \quad b > 0\right]$$ ET II 12(49)

**6.757**

1. $$\begin{aligned} \int_0^\infty e^{-bx} \sin\left[a\left(1 - e^{-x}\right)\right] J_\nu\left(ae^{-x}\right)\, dx \\ = 2 \sum_{n=0}^\infty \frac{(-1)^n \Gamma(\nu - b + 2n + 1) \Gamma(\nu + b)}{\Gamma(\nu - b + 1) \Gamma(\nu + b + 2n + 2)} (\nu + 2n - 1) J_{\nu+2n+1}(a) \\ [\operatorname{Re} b > -\operatorname{Re} \nu] \end{aligned}$$ ET I 193(26)

2. $$\begin{aligned} \int_0^\infty e^{-bx} \cos\left[a\left(1 - e^{-x}\right)\right] J_\nu\left(ae^{-x}\right)\, dx \\ = \frac{J_\nu(a)}{\nu + b} + \sum_{n=0}^\infty 2(-1)^n \frac{\Gamma(\nu - b + 2n) \Gamma(\nu + b)}{\Gamma(\nu - b + 1) \Gamma(\nu + b + 2n + 1)} (\nu + 2n) J_{\nu+2n}(a) \\ [\operatorname{Re} b > -\operatorname{Re} \nu] \end{aligned}$$ ET I 193(27)

**6.758** $$\int_{-\frac{\pi}{2}}^{\frac{\pi}{2}} e^{i(\mu-\nu)\theta} (\cos\theta)^{\nu+\mu} (\lambda z)^{-\nu-\mu} J_{\nu+\mu}(\lambda z)\, d\theta$$
$$\begin{aligned} = \pi (2az)^{-\mu} (2bz)^{-\nu} J_\mu(az) J_\nu(bz); \lambda = \sqrt{2\cos\theta\left(a^2 e^{i\theta} + b^2 e^{-i\theta}\right)} \\ \lambda = \sqrt{2\cos\theta\left(a^2 e^{i\theta} + b^2 e^{-i\theta}\right)} \quad [\operatorname{Re}(\nu + \mu) > -1] \end{aligned}$$ EH II 48(12)
