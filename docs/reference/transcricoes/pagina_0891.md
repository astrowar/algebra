# Parabolic Cylinder Functions
**842** ... **7.721**

2. $$\int_0^\infty D_\mu(\pm t)\, D_\nu(t)\, dt = \frac{\pi 2^{\frac{1}{2}(\mu+\nu+1)}}{\mu-\nu}\left[\frac{1}{\Gamma\left(\frac{1}{2}-\frac{1}{2}\mu\right)\Gamma\left(-\frac{1}{2}\nu\right)} \mp \frac{1}{\Gamma\left(\frac{1}{2}-\frac{1}{2}\nu\right)\Gamma\left(-\frac{1}{2}\mu\right)}\right]$$
[when the lower sign is taken, $\operatorname{Re}\mu > \operatorname{Re}\nu$] BU 11 117(13a), EH II 122(21)

3. $$\int_0^\infty [D_\nu(t)]^2\, dt = \pi^{1/2} 2^{-3/2}\frac{\psi\left(\frac{1}{2}-\frac{1}{2}\nu\right)-\psi\left(-\frac{1}{2}\nu\right)}{\Gamma(-\nu)}$$ BU 117(13b)a, EH II 122(22)a

**7.72 Combinations of parabolic cylinder functions, powers, and exponentials**

**7.721**

1. $$\int_{-\infty}^\infty e^{-\frac{1}{4}x^2}(x-z)^{-1} D_n(x)\, dx = \pm i e^{\mp n\pi i}(2\pi)^{1/2} n! e^{-\frac{1}{4}z^2} D_{-n-1}(\mp iz)$$
[The upper or lower sign is taken accordingly as the imaginary part of $z$ is positive or negative.]
WH

2. $$\int_1^\infty x^\nu (x-1)^{\frac{1}{2}\mu-\frac{1}{2}\nu-1} \exp\left[-\frac{(x-1)^2 a^2}{4}\right] D_\mu(ax)\, dx = 2^{\mu-\nu-2} a^{\frac{\mu}{2}-\frac{\nu}{2}-1} \Gamma\left(\frac{\mu-\nu}{2}\right) D_\nu(a)$$
$[\operatorname{Re}(\mu-\nu) > 0]$ ET II 395(4)a

**7.722**

1. $$\int_0^\infty e^{-\frac{3}{4}x^2} x^\nu D_{\nu+1}(x)\, dx = 2^{-\frac{1}{2}-\frac{1}{2}\nu}\Gamma(\nu+1)\sin\frac{1}{4}(1-\nu)\pi$$
$[\operatorname{Re}\nu > -1]$ WH

2. $$\int_0^\infty e^{-\frac{1}{4}x^2} x^{\mu-1} D_{-\nu}(x)\, dx = \frac{\pi^{1/2} 2^{-\frac{1}{2}\mu-\frac{1}{2}\nu}\Gamma(\mu)}{\Gamma\left(\frac{1}{2}\mu+\frac{1}{2}\nu+\frac{1}{2}\right)}$$ $[\operatorname{Re}\mu > 0]$ EH II 122(20)

3.$^{11}$ $$\int_0^\infty e^{-\frac{3}{4}x^2} x^\nu D_{\nu-1}(x)\, dx = 2^{-\frac{1}{2}\nu}\Gamma(\nu)\sin\left(\frac{1}{4}\pi\nu\right)$$ $[\operatorname{Re}\nu > -1]$ ET II 395(2)

**7.723**

1. $$\int_0^\infty e^{-\frac{1}{4}x^2} x^\nu (x^2+y^2)^{-1} D_\nu(x)\, dx = \left(\frac{\pi}{2}\right)^{1/2}\Gamma(\nu+1) y^{\nu-1} e^{\frac{1}{4}y^2} D_{-\nu-1}(y)$$
$[\operatorname{Re} y > 0,\quad \operatorname{Re}\nu > -1]$
EH II 121(18)a, ET II 396(6)a

2. $$\int_0^\infty e^{-\frac{1}{4}x^2} x^{\nu-1} (x^2+y^2)^{-1/2} D_\nu(x)\, dx = y^{\nu-1}\Gamma(\nu) e^{\frac{1}{4}y^2} D_{-\nu}(y)$$
$[\operatorname{Re} y > 0,\quad \operatorname{Re}\nu > 0]$ ET II 396(7)

3. $$\int_0^1 x^{2\nu-1} (1-x^2)^{\lambda-1} e^{\frac{a^2 x^2}{4}} D_{-2\lambda-2\nu}(ax)\, dx = \frac{\Gamma(\lambda)\Gamma(2\nu)}{\Gamma(2\lambda+2\nu)} 2^{\lambda-1} e^{\frac{a^2}{4}} D_{-2\nu}(a)$$
$[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}\nu > 0]$ ET II 395(3)a

**7.724** $$\int_{-\infty}^\infty e^{-\frac{(x-y)^2}{2\mu}} e^{\frac{1}{4}x^2} D_\nu(x)\, dx = (2\pi\mu)^{1/2}(1-\mu)^{\frac{1}{2}\nu} e^{\frac{y^2}{4-4\mu}} D_\nu\left[y(1-\mu)^{-1/2}\right]$$ $[0 < \operatorname{Re}\mu < 1]$
EH II 121(15)
