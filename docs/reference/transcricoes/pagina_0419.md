# Exponential Functions
**370** ... **3.476**

**3.476**

1. $$\int_0^\infty \left[\exp\left(-\nu x^p\right) - \exp\left(-\mu x^p\right)\right] \frac{dx}{x} = \frac{1}{p} \ln \frac{\mu}{\nu}$$
$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0]$ BI (89)(3)

2. $$\int_0^\infty \left[\exp\left(-x^p\right) - \exp\left(-x^q\right)\right] \frac{dx}{x} = \frac{p-q}{pq} \boldsymbol{C}$$
$[p > 0, \quad q > 0]$ BI (89)(9)

**3.477**

1.$^{10}$ $$\int_{-\infty}^\infty \frac{e^{-a|x|}}{x-u}\, dx = e^{-au} \gamma(0, -au) - e^{au} \gamma(0, au)$$
$[\operatorname{Re} a > 0, \quad \operatorname{Im} u \neq 0, \quad \arg u \neq 0]$ MC

2.$^{8}$ $$\int_{-\infty}^\infty \frac{\operatorname{sign} x \exp\left(-a|x|\right)}{x-u}\, dx = -\left[\exp(a|u|) \operatorname{Ei}(-a|u|) - \exp(-a|u|) \operatorname{Ei}(a|u|)\right]$$
$[a > 0]$ ET II 251(36)

**3.478**

1. $$\int_0^\infty x^{\nu-1} \exp\left(-\mu x^p\right) dx = \frac{1}{p} \mu^{-\frac{\nu}{p}} \Gamma\left(\frac{\nu}{p}\right)$$
$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0, \quad p > 0]$ BI(81)(8)a, ET I 313(15, 16)

2. $$\int_0^\infty x^{\nu-1} \left[1 - \exp\left(-\mu x^p\right)\right] dx = -\frac{1}{|p|} \mu^{-\frac{\nu}{p}} \Gamma\left(\frac{\nu}{p}\right)$$
$[\operatorname{Re} \mu > 0 \text{ and } -p < \operatorname{Re} \nu < 0 \text{ for } p > 0, \quad 0 < \operatorname{Re} \nu < -p \text{ for } p < 0]$ ET I 313(18, 19)

3.$^{11}$ $$\begin{aligned} \int_0^u x^{\nu-1} (u-x)^{\mu-1} \exp\left(\beta x^n\right) dx = \mathrm{B}(\mu, \nu) u^{\mu+\nu-1} \, {}_n F_n \Bigg(& \frac{\nu}{n}, \frac{\nu+1}{n}, \ldots, \frac{\nu+n-1}{n}; \\ & \frac{\mu+\nu}{n}, \frac{\mu+\nu+1}{n}, \ldots, \frac{\mu+\nu+n-1}{n}; \beta u^n \Bigg) \end{aligned}$$
$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0, \quad n = 2, 3, \ldots]$ ET II 187(15)

4. $$\int_0^\infty x^{\nu-1} \exp\left(-\beta x^p - \gamma x^{-p}\right) dx = \frac{2}{p} \left(\frac{\gamma}{\beta}\right)^{\frac{\nu}{2p}} K_{\frac{\nu}{p}}\left(2\sqrt{\beta\gamma}\right)$$
$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0]$ ET I 313(17)

**3.479**

1. $$\int_0^\infty \frac{x^{\nu-1} \exp\left(-\beta\sqrt{1+x}\right)}{\sqrt{1+x}}\, dx = \frac{2}{\sqrt{\pi}} \left(\frac{\beta}{2}\right)^{\frac{1}{2}-\nu} \Gamma(\nu) K_{\frac{1}{2}-\nu}(\beta)$$
$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \nu > 0]$ ET I 313(14)

2.$^{11}$ $$\int_0^\infty \frac{x^{\nu-1} \exp\left(i\mu\sqrt{1+x^2}\right)}{\sqrt{1+x^2}}\, dx = i\frac{\sqrt{\pi}}{2} \left(\frac{\mu}{2}\right)^{\frac{1-\nu}{2}} \Gamma\left(\frac{\nu}{2}\right) H^{(1)}_{\frac{1-\nu}{2}}(\mu)$$
$[\operatorname{Im} \mu > 0, \quad \operatorname{Re} \nu > 0]$ EH II 83(30)

**3.481**

1. $$\int_{-\infty}^\infty x e^x \exp\left(-\mu e^x\right) dx = -\frac{1}{\mu} \left(\boldsymbol{C} + \ln \mu\right)$$
$[\operatorname{Re} \mu > 0]$ BI (100)(13)
