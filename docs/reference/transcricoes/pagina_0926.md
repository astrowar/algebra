# Theta functions
**877** ... **8.181**

2. $$\zeta(u + 2\omega_2) = \zeta(u) + 2\zeta(\omega_2)$$
SI 184(57)

3. $$\sigma(u + 2\omega_1) = -\sigma(u)\exp\left\{2(u + \omega_1)\zeta(\omega_1)\right\}.$$
SI 185(60)

4. $$\sigma(u + 2\omega_2) = -\sigma(u)\exp\left\{2(u + \omega_2)\zeta(\omega_2)\right\}.$$
SI 185(60)

5. $$\omega_2\zeta(\omega_1) - \omega_1\zeta(\omega_2) = \frac{\pi}{2}i$$
SI 186(62)

**8.177**

1. $$\zeta(u+v) - \zeta(u) - \zeta(v) = \frac{1}{2}\,\frac{\wp'(u) - \wp'(v)}{\wp(u) - \wp(v)}$$
SI 182(53)

2. $$\wp(u) - \wp(v) = -\frac{\sigma(u-v)\,\sigma(u+v)}{\sigma^2(u)\,\sigma^2(v)}$$
SI 183(54)

3. $$\zeta(u-v) + \zeta(u+v) - 2\zeta(u) = \frac{\wp'(u)}{\wp(u) - \wp(v)}$$
SI 182(51)

**8.178**

1. $$\zeta(u; \omega_1, \omega_2) = t\,\zeta(tu; t\omega_1, t\omega_2)$$
MO 154

2.$^8$ $$\sigma(u; \omega_1, \omega_2) = t^{-1}\sigma(tu; t\omega_1, t\omega_2)$$
MO 156

For the indefinite integrals of Weierstrass elliptic functions, see **5.14**.

## 8.18–8.19 Theta functions

**8.180** *Theta functions* are defined as the sums (for $|q| < 1$) of the following series:

1. $$\vartheta_4(u) = \sum_{n=-\infty}^{\infty} (-1)^n q^{n^2} e^{2nui} = 1 + 2\sum_{n=1}^{\infty} (-1)^n q^{n^2} \cos 2nu$$
WH

2. $$\vartheta_1(u) = \frac{1}{i}\sum_{n=-\infty}^{\infty} (-1)^n q^{(n+\frac{1}{2})^2} e^{(2n+1)ui} = 2\sum_{n=1}^{\infty} (-1)^{n+1} q^{(n-\frac{1}{2})^2} \sin(2n-1)u$$
WH

3.$^{11}$ $$\vartheta_2(u) = \sum_{n=-\infty}^{\infty} q^{(n+\frac{1}{2})^2} e^{(2n+1)ui} = 2\sum_{n=1}^{\infty} q^{(n-\frac{1}{2})^2} \cos(2n-1)u$$
WH

4. $$\vartheta_3(u) = \sum_{n=-\infty}^{\infty} q^{n^2} e^{2nui} = 1 + 2\sum_{n=1}^{\infty} q^{n^2} \cos 2nu$$
WH

The notations $\vartheta(u, q)$ and $\vartheta(u \mid \tau)$, where $\tau$ and $q$ are related by $q = e^{i\pi\tau}$, are also used. Here, $q$ is called the *nome* of the theta function and $\tau$ its *parameter*.

**8.181** Representation of theta functions in terms of infinite products

1. $$\vartheta_4(u) = \prod_{n=1}^{\infty} \left(1 - 2q^{2n-1}\cos 2u + q^{2(2n-1)}\right)(1 - q^{2n})$$
SI 200(9), ZH 90(9)

2. $$\vartheta_3(u) = \prod_{n=1}^{\infty} \left(1 + 2q^{2n-1}\cos 2u + q^{2(2n-1)}\right)(1 - q^{2n})$$
SI 200(9), ZH 90(9)
