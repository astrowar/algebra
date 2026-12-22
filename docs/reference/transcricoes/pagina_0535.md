# Trigonometric Functions
**486** ... **3.893**

3.$^{6}$
$$\begin{aligned} \int_0^{\pi/2} e^{i2\beta x} \sin^{2\mu} x \cos^{2\nu} x \, dx &= \frac{1}{2^{2\mu+2\nu+1}} \left\{ \exp\left[i\pi\left(\beta - \nu - \frac{1}{2}\right)\right] B(\beta - \mu - \nu, 2\nu + 1) \right. \\ &\quad \left. \times F(-2\mu, \beta - \mu - \nu; 1 + \beta - \mu + \nu; -1) + \exp\left[i\pi\left(\mu + \frac{1}{2}\right)\right] \right. \\ &\quad \left. \times B(\beta - \mu - \nu, 2\mu + 1) F(-2\nu, \beta - \mu - \nu; 1 + \beta + \mu - \nu; -1) \right\} \end{aligned}$$
$$\left[\operatorname{Re} \mu > -\frac{1}{2}, \quad \operatorname{Re} \nu > -\frac{1}{2}\right] \quad \text{EH I 80(6)}$$

4.
$$\int_0^{\pi} e^{i2\beta x} \sin^{2\mu} x \cos^{2\nu} x \, dx = \frac{\pi \exp[i\pi(\beta - \nu)] F(-2\nu, \beta - \mu - \nu; 1 + \beta + \mu - \nu; -1)}{4^{\mu+\nu}(2\mu + 1) B(1 - \beta + \mu + \nu, 1 + \beta + \mu - \nu)}$$
$$\text{EH I 80(8)}$$

5.
$$\begin{aligned} \int_0^{\pi/2} e^{i(\mu+\nu)x} \sin^{\mu-1} x \cos^{\nu-1} x \, dx &= e^{i\mu\frac{\pi}{2}} B(\mu, \nu) \\ &= \frac{1}{2^{\mu+\nu-1}} e^{i\mu\frac{\pi}{2}} \left\{ \frac{1}{\mu} F(1 - \nu, 1; \mu + 1; -1) + \frac{1}{\nu} F(1 - \mu, 1; \nu + 1; -1) \right\} \end{aligned}$$
$$\left[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0\right] \quad \text{EH I 80(7)}$$

**3.893**

1.$^{8}$
$$\int_0^{\infty} e^{-px} \sin(qx + \lambda) \, dx = \frac{1}{p^2 + q^2} (q \cos \lambda + p \sin \lambda) \quad [\operatorname{Re} p > 0] \quad \text{BI (261)(3)}$$

2.$^{8}$
$$\int_0^{\infty} e^{-px} \cos(qx + \lambda) \, dx = \frac{1}{p^2 + q^2} (p \cos \lambda - q \sin \lambda) \quad [\operatorname{Re} p > 0] \quad \text{BI (261)(4)}$$

3.
$$\int_0^{\infty} e^{-x \cos t} \cos(t - x \sin t) \, dx = 1 \quad \text{BI (261)(7)}$$

4.$^{8}$
$$\int_0^{\infty} \frac{e^{-\beta x} \sin ax}{\sin bx} \, dx = \operatorname{Re} \left\{ \frac{1}{2bi} \left[ \psi\left(\frac{a+b}{2b} - i\frac{\beta}{2b}\right) - \psi\left(\frac{b-a}{2b} - i\frac{\beta}{2b}\right) \right] \right\}$$
$$[\operatorname{Re} \beta > 0, \quad b \neq 0] \quad \text{GW (335)(15)}$$

5.$^{8}$
$$\int_0^{\infty} \frac{e^{-2px} \sin[(2n+1)x]}{\sin x} \, dx = \frac{1}{2p} + \sum_{k=1}^{n} \frac{p}{p^2 + k^2} \quad [\operatorname{Re} p > 0] \quad \text{BI (267)(15)}$$

6.$^{8}$
$$\int_0^{\infty} \frac{e^{-px} \sin 2nx}{\sin x} \, dx = 2p \sum_{k=0}^{n-1} \frac{1}{p^2 + (2k+1)^2} \quad [\operatorname{Re} p > 0] \quad \text{GW (335)(15c)}$$

7.
$$\int_0^{\infty} e^{-px} \cos[(2n+1)x] \tan x \, dx = \frac{2n+1}{p^2 + (2n+1)^2} + (-1)^n 2 \sum_{k=0}^{n-1} \frac{(-1)^k (2k+1)}{p^2 + (2k+1)^2}$$
$$[p > 0] \quad \text{LI (267)(16)}$$

**3.894**
$$\int_{-\pi}^{\pi} \left[\beta + \sqrt{\beta^2 - 1} \cos x\right]^{\nu} e^{inx} \, dx = \frac{2\pi \, \Gamma(\nu+1) \, P_\nu^m(\beta)}{\Gamma(\nu + m + 1)}$$
$$[\operatorname{Re} \beta > 0] \quad \text{ET I 157(15)}$$

**3.895**

1.
$$\int_0^{\infty} e^{-\beta x} \sin^{2m} x \, dx = \frac{(2m)!}{\beta(\beta^2 + 2^2)(\beta^2 + 4^2) \cdots [\beta^2 + (2m)^2]}$$
$$[\operatorname{Re} \beta > 0] \quad \text{FI II 615, WA 620a}$$
