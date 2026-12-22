# Exponentials and arbitrary powers
**347** ... **3.383**

10.* $$\int_0^\infty x^m e^{-\beta x^n} \, dx = \frac{\gamma(v, \beta u^n) + \Gamma(v, \beta u^n)}{n\beta^v}$$
$$v = \frac{m+1}{n} \quad [u > 0, \quad \operatorname{Re} v > 0, \quad \operatorname{Re} n > 0, \quad \operatorname{Re} \beta > 0] \quad \text{See also 3.326 1}$$

11.* $$\int_{-\infty}^\infty x^{2m} e^{-\beta x^{2n}} \, dx = 2 \int_0^\infty x^{2m} e^{-\beta x^{2n}} \, dx = \frac{2(\gamma(v, \beta u^n) + \Gamma(v, \beta u^n))}{n\beta^v} = \frac{\Gamma(v)}{n\beta^v}$$
$$v = \frac{2m+1}{2n} \quad [u > 0, \quad \operatorname{Re} v > 0, \quad \operatorname{Re} n > 0, \quad \operatorname{Re} \beta > 0]$$

**3.382**

1.⁶ $$\int_0^u (u-x)^\nu e^{-\mu x} \, dx = (-\mu)^{-\nu-1} e^{-u\mu} \gamma(\nu+1, -u\mu) \quad [\operatorname{Re} \nu > -1, \quad u > 0] \quad \text{ET I 137(6)}$$

2. $$\int_u^\infty (x-u)^\nu e^{-\mu x} \, dx = \mu^{-\nu-1} e^{-u\mu} \Gamma(\nu+1) \quad [u > 0, \quad \operatorname{Re} \nu > -1, \quad \operatorname{Re} \mu > 0]$$
$$\text{ET I 137(5), ET II 202(11)}$$

3. $$\int_0^\infty (1+x)^{-\nu} e^{-\mu x} \, dx = \mu^{\frac{\nu}{2}-1} e^{\frac{\mu}{2}} W_{-\frac{\nu}{2}, \frac{(1-\nu)}{2}}(\mu) \quad [\operatorname{Re} \mu > 0] \quad \text{WH}$$

4. $$\int_0^\infty (x+\beta)^\nu e^{-\mu x} \, dx = \mu^{-\nu-1} e^{\beta\mu} \Gamma(\nu+1, \beta\mu) \quad [|\arg \beta| < \pi, \quad \operatorname{Re} \mu > 0]$$
$$\text{ET I 137(4), ET II 233(10)}$$

5. $$\int_0^u (a+x)^{\mu-1} e^{-x} \, dx = e^a [\gamma(\mu, a+u) - \gamma(\mu, a)] \quad [\operatorname{Re} \mu > 0] \quad \text{EH II 139}$$

6. $$\int_{-\infty}^\infty (\beta+ix)^{-\nu} e^{-ipx} \, dx = 0 \quad [\text{for } p > 0]$$
$$= \frac{2\pi(-p)^{\nu-1} e^{\beta p}}{\Gamma(\nu)} \quad [\text{for } p < 0]$$
$$[\operatorname{Re} \nu > 0, \quad \operatorname{Re} \beta > 0] \quad \text{ET I 118(4)}$$

7. $$\int_{-\infty}^\infty (\beta-ix)^{-\nu} e^{-ipx} \, dx = \frac{2\pi p^{\nu-1} e^{-\beta p}}{\Gamma(\nu)} \quad [\text{for } p > 0]$$
$$= 0 \quad [\text{for } p < 0]$$
$$[\operatorname{Re} \nu > 0, \quad \operatorname{Re} \beta > 0] \quad \text{ET I 118(3)}$$

**3.383**

1.¹¹ $$\int_0^u x^{\nu-1} (u-x)^{\mu-1} e^{\beta x} \, dx = \operatorname{B}(\mu, \nu) u^{\mu+\nu-1} \operatorname{{}_1F_1}(\nu; \mu+\nu; \beta u)$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0] \quad \text{ET II 187(14)}$$

2.¹¹ $$\int_0^u x^{\mu-1} (u-x)^{\mu-1} e^{\beta x} \, dx = \sqrt{\pi} \left(\frac{u}{\beta}\right)^{\mu-\frac{1}{2}} \exp\left(\frac{\beta u}{2}\right) \Gamma(\mu) I_{\mu-\frac{1}{2}}\left(\frac{\beta u}{2}\right)$$
$$[\operatorname{Re} \mu > 0] \quad \text{ET II 187(13)}$$

3. $$\int_u^\infty x^{\mu-1} (x-u)^{\mu-1} e^{-\beta x} \, dx = \frac{1}{\sqrt{\pi}} \left(\frac{u}{\beta}\right)^{\mu-\frac{1}{2}} \Gamma(\mu) \exp\left(-\frac{\beta u}{2}\right) K_{\mu-\frac{1}{2}}\left(\frac{\beta u}{2}\right)$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \beta u > 0] \quad \text{ET II 202(12)}$$
