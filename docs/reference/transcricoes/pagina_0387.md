# Exponential Functions
**338** ... **3.327**

**Exponentials of exponentials**

**3.327** $$\int_0^\infty \exp\left(-a e^{nx}\right) dx = -\frac{1}{n}\operatorname{Ei}(-a) \qquad [n \ge 1,\quad \operatorname{Re} a \ge 0,\quad a \ne 0] \qquad \text{LI (26)(5)}$$

**3.328** $$\int_{-\infty}^\infty \exp\left(-e^x\right) e^{\mu x}\, dx = \Gamma(\mu) \qquad [\operatorname{Re} \mu > 0] \qquad \text{NH 145(14)}$$

**3.329** $$\int_0^\infty \left[\frac{a \exp\left(-c e^{ax}\right)}{1 - e^{-ax}} - \frac{b \exp\left(-c e^{bx}\right)}{1 - e^{-bx}}\right] dx = e^{-c} \ln \frac{b}{a} \qquad [a > 0,\quad b > 0,\quad c > 0] \qquad \text{BI (27)(12)}$$

**3.331**

1. $$\int_0^\infty \exp\left(-\beta e^{-x} - \mu x\right) dx = \beta^{-\mu}\, \gamma(\mu, \beta) \qquad [\operatorname{Re} \mu > 0] \qquad \text{ET I 147(36)}$$

2. $$\int_0^\infty \exp\left(-\beta e^x - \mu x\right) dx = \beta^\mu\, \Gamma(-\mu, \beta) \qquad [\operatorname{Re} \beta > 0] \qquad \text{ET I 147(37)}$$

3.$^{11}$ $$\int_0^\infty \left(1 - e^{-x}\right)^{\nu-1} \exp\left(\beta e^{-x} - \mu x\right) dx = \operatorname{B}(\mu, \nu)\beta^{-\frac{\mu+\nu}{2}} e^{\frac{\beta}{2}}\, M_{\frac{\nu-\mu}{2}, \frac{\nu+\mu-1}{2}}(\beta)$$
$$[\operatorname{Re} \mu > 0,\quad \operatorname{Re} \nu > 0] \qquad \text{ET I 147(38)}$$

4. $$\int_0^\infty \left(1 - e^{-x}\right)^{\nu-1} \exp\left(-\beta e^x - \mu x\right) dx = \Gamma(\nu)\beta^{\frac{\mu-1}{2}} e^{-\frac{\beta}{2}}\, W_{\frac{1-\mu-2\nu}{2}, -\frac{\mu}{2}}(\beta)$$
$$[\operatorname{Re} \beta > 0,\quad \operatorname{Re} \nu > 0] \qquad \text{ET I 147(39)}$$

**3.332** $$\int_0^\infty \left(1 - e^{-x}\right)^{\nu-1} \left(1 - \lambda e^{-x}\right)^{-q} \exp\left(\beta e^{-x} - \mu x\right) dx = \operatorname{B}(\mu, \nu)\Phi_1(\mu, q, \nu, \lambda, \beta)$$
$$[\operatorname{Re} \mu > 0,\quad \operatorname{Re} \nu > 0,\quad |\arg(1 - \lambda)| < \pi] \qquad \text{ET I 147(40)}$$

**3.333**

1.$^{3}$ $$\int_{-\infty}^\infty \frac{e^{-\mu x}\, dx}{\exp\left(e^{-x}\right) - 1} = \Gamma(\mu)\, \zeta(\mu) \qquad [\operatorname{Re} \mu > 1] \qquad \text{ET I 121(24)}$$

2.$^{3}$ $$\int_{-\infty}^\infty \frac{e^{-\mu x}\, dx}{\exp\left(e^{-x}\right) + 1} = \left(1 - 2^{1-\mu}\right)\Gamma(\mu)\, \zeta(\mu) \qquad [\operatorname{Re} \mu > 0,\quad \mu \ne 1]$$
$$= \ln 2 \qquad [\mu = 1]$$
$$\text{ET I 121(25)}$$

3.$^{*}$ $$\int_0^\infty \left(\frac{\tanh(x)}{x^3} - \frac{1}{x^2 \cosh^2(x)}\right) dx = \frac{7\, \zeta(3)}{\pi^2}$$

**3.334**$^{11}$ $$\int_0^\infty \left(e^x - 1\right)^{\nu-1} \exp\left[-\frac{\beta}{e^x - 1} - \mu x\right] dx = \Gamma(\mu - \nu + 1) e^{\frac{\beta}{2}} \beta^{\frac{\nu-1}{2}}\, W_{\frac{\nu-2\mu-1}{2}, -\frac{\nu}{2}}(\beta)$$
$$[\operatorname{Re} \beta > 0,\quad \operatorname{Re} \mu > \operatorname{Re} \nu - 1] \qquad \text{ET I 137(41)}$$

**Exponentials of hyperbolic functions**

**3.335** $$\int_0^\infty \left(e^{\nu x} + e^{-\nu x} \cos \nu \pi\right) \exp\left(-\beta \sinh x\right) dx = -\pi\left[\mathbf{E}_\nu(\beta) + Y_\nu(\beta)\right]$$
$$[\operatorname{Re} \beta > 0] \qquad \text{EH II 35(34)}$$
