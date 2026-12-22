# Bessel Functions
**688** ... **6.582**

4. $$\int_0^a x^{\mu}(a-x)^{\nu+1} J_{\mu}(x) J_{\nu}(a-x)\, dx = \frac{\Gamma\left(\mu+\frac{1}{2}\right)\Gamma\left(\nu+\frac{3}{2}\right)}{\sqrt{2\pi}\,\Gamma(\mu+\nu+2)} a^{\mu+\nu+\frac{3}{2}} J_{\mu+\nu+\frac{1}{2}}(a)$$
$$\left[\operatorname{Re}\nu > -1,\quad \operatorname{Re}\mu > -\frac{1}{2}\right]$$
ET II 354(29)

5. $$\int_0^a x^{\mu}(a-x)^{-\mu-1} J_{\mu}(x) J_{\nu}(a-x)\, dx = \frac{2^{\mu}\Gamma\left(\mu+\frac{1}{2}\right)\Gamma(\nu-\mu)}{\sqrt{\pi}\,\Gamma(\mu+\nu+1)} a^{\mu} J_{\nu}(a)$$
$$\left[\operatorname{Re}\nu > \operatorname{Re}\mu > -\frac{1}{2}\right]$$
ET II 355(30)

**6.582** $$\int_0^{\infty} x^{\mu-1}|x-b|^{-\mu} K_{\mu}(|x-b|) K_{\nu}(x)\, dx = \frac{1}{\sqrt{\pi}}(2b)^{-\mu}\Gamma\left(\frac{1}{2}-\mu\right)\Gamma(\mu+\nu)\Gamma(\mu-\nu) K_{\nu}(b)$$
$$\left[b > 0,\quad \operatorname{Re}\mu < \frac{1}{2},\quad \operatorname{Re}\mu > |\operatorname{Re}\nu|\right]$$
ET II 374(14)

**6.583** $$\int_0^{\infty} x^{\mu-1}(x+b)^{-\mu} K_{\mu}(x+b) K_{\nu}(x)\, dx = \frac{\sqrt{\pi}\,\Gamma(\mu+\nu)\Gamma(\mu-\nu)}{2^{\mu}b^{\mu}\Gamma\left(\mu+\frac{1}{2}\right)} K_{\nu}(b)$$
$$\left[|\arg b| < \pi,\quad \operatorname{Re}\mu > |\operatorname{Re}\nu|\right]$$
ET II 374(15)

**6.584**

1.$^8$ $$\int_0^{\infty} \frac{x^{\varrho-1}\left[H_{\nu}^{(1)}(ax) - e^{\varrho\pi i} H_{\nu}^{(1)}(axe^{\pi i})\right]}{(x^2-r^2)^{m+1}}\, dx = \frac{\pi i}{2^m m!} \left(\frac{d}{r\, dr}\right)^m \left[r^{\varrho-2} H_{\nu}^{(1)}(ar)\right]$$
$$\left[m = 0,1,2,\ldots,\quad \operatorname{Im} r > 0,\quad a > 0,\quad |\operatorname{Re}\nu| < \operatorname{Re}\varrho < 2m + \frac{7}{2}\right]$$
WA 465

2.$^8$ $$\begin{aligned} \int_0^{\infty} &\left[\cos\frac{1}{2}(\varrho-\nu)\pi\, J_{\nu}(ax) + \sin\frac{1}{2}(\varrho-\nu)\pi\, Y_{\nu}(ax)\right] \frac{x^{\varrho-1}}{(x^2+k^2)^{m+1}}\, dx \\ &= \frac{(-1)^{m+1}}{2^m \cdot m!} \left(\frac{d}{k\, dk}\right)^m \left[k^{\varrho-2} K_{\nu}(ak)\right] \end{aligned}$$
$$\left[m = 0,1,2,\ldots,\quad \operatorname{Re} k > 0,\quad a > 0,\quad |\operatorname{Re}\nu| < \operatorname{Re}\varrho < 2m + \frac{7}{2}\right]$$
WA 466(2)

3. $$\int_0^{\infty} \{\cos\nu\pi\, J_{\nu}(ax) - \sin\nu\pi\, Y_{\nu}(ax)\} \frac{x^{1-\nu}\, dx}{(x^2+k^2)^{m+1}} = \frac{a^m K_{\nu+m}(ak)}{2^m \cdot m!\, k^{\nu+m}}$$
$$\left[m = 0,1,2,\ldots,\quad \operatorname{Re} k > 0,\quad a > 0,\quad -2m - \frac{3}{2} < \operatorname{Re}\nu < 1\right]$$
WA 466(3)

4. $$\begin{aligned} \int_0^{\infty} &\left\{\cos\left[\left(\frac{1}{2}\varrho - \frac{1}{2}\nu - \mu\right)\pi\right] J_{\nu}(ax) + \sin\left[\left(\frac{1}{2}\varrho - \frac{1}{2}\nu - \mu\right)\pi\right] Y_{\nu}(ax)\right\} \frac{x^{\varrho-1}}{(x^2+k^2)^{\mu+1}}\, dx \\ &= \frac{\pi k^{\varrho-2\mu-2}}{2\sin\nu\pi \cdot \Gamma(\mu+1)} \left[\frac{\left(\frac{1}{2}ak\right)^{\nu}\Gamma\left(\frac{1}{2}\varrho+\frac{1}{2}\nu\right)}{\Gamma(\nu+1)\Gamma\left(\frac{1}{2}\varrho+\frac{1}{2}\nu-\mu\right)}\, {}_1F_2\left(\frac{\varrho+\nu}{2};\ \frac{\varrho+\nu}{2}-\mu,\ \nu+1;\ \frac{a^2k^2}{4}\right)\right. \\ &\qquad \left. - \frac{\left(\frac{1}{2}ak\right)^{-\nu}\Gamma\left(\frac{1}{2}\varrho-\frac{1}{2}\nu\right)}{\Gamma(1-\nu)\Gamma\left(\frac{1}{2}\varrho-\frac{1}{2}\nu-\mu\right)}\, {}_1F_2\left(\frac{\varrho-\nu}{2};\ \frac{\varrho-\nu}{2}-\mu,\ 1-\nu;\ \frac{a^2k^2}{4}\right)\right] \end{aligned}$$
$$\left[a > 0,\quad \operatorname{Re} k > 0,\quad |\operatorname{Re}\nu| < \operatorname{Re}\varrho < 2\operatorname{Re}\mu + \frac{7}{2}\right]$$
WA 407(1)
