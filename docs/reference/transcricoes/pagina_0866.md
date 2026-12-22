# Hypergeometric and Bessel functions
**817** ... **7.542**

**7.53 Hypergeometric and trigonometric functions**

**7.531**

1. $$\int_0^\infty x \sin \mu x \, F\left(\alpha, \beta; \frac{3}{2}; -c^2 x^2\right) \, dx = 2^{-\alpha-\beta+1} \pi c^{-\alpha-\beta} \mu^{\alpha+\beta-2} \frac{K_{\alpha-\beta}\left(\frac{\mu}{c}\right)}{\Gamma(\alpha)\Gamma(\beta)}$$
$$\left[\mu > 0, \quad \operatorname{Re} \alpha > \frac{1}{2}, \quad \operatorname{Re} \beta > \frac{1}{2}\right]$$
ET I 115(6)

2. $$\int_0^\infty \cos \mu x \, F\left(\alpha, \beta; \frac{1}{2}; -c^2 x^2\right) \, dx = 2^{-\alpha-\beta+1} \pi c^{-\alpha-\beta} \mu^{\alpha+\beta-1} \frac{K_{\alpha-\beta}\left(\frac{\mu}{c}\right)}{\Gamma(\alpha)\Gamma(\beta)}$$
$$\left[\mu > 0, \quad \operatorname{Re} \alpha > 0, \quad \operatorname{Re} \beta > 0, \quad c > 0\right]$$
ET I 61(9)

**7.54 Combinations of hypergeometric and Bessel functions**

**7.541** $$\int_0^\infty x^{\alpha+\beta-2\nu-1} (x+1)^{-\nu} e^{xz} K_\nu[(x+1)z] \, F(\alpha, \beta; \alpha+\beta-2\nu; -x) \, dx$$
$$= \pi^{-\frac{1}{2}} \cos(\nu \pi) \, \Gamma\left(\frac{1}{2} - \alpha + \nu\right) \Gamma\left(\frac{1}{2} - \beta + \nu\right) \Gamma(\gamma) (2z)^{-\frac{1}{2} - \frac{1}{2}\gamma} \, W_{\frac{1}{2}\gamma, \frac{1}{2}(\beta-\alpha)}(2z)$$
$$\gamma = \alpha + \beta - 2\nu \qquad \left[\operatorname{Re}(\alpha+\beta-2\nu) > 0, \quad \operatorname{Re}\left(\frac{1}{2} - \alpha + \nu\right) > 0, \quad \operatorname{Re}\left(\frac{1}{2} - \beta + \nu\right) > 0, \quad |\arg z| < \frac{3}{2}\pi\right]$$
ET II 401(16)

**7.542**

1. $$\int_0^\infty x^{\sigma-1} \, {}_pF_{p-1}\left(a_1, \ldots, a_p; b_1, \ldots, b_{p-1}; -\lambda x^2\right) \, Y_\nu(xy) \, dx$$
$$= \frac{\Gamma(b_1) \ldots \Gamma(b_{p-1})}{2\lambda^{\frac{1}{2}\sigma} \Gamma(a_1) \ldots \Gamma(a_p)} \, G_{p+2,p+3}^{p+2,1}\left(\frac{y^2}{4\lambda} \;\middle|\; \begin{matrix} b_0^*, \ldots, b_{p+1}^*, \\ h, k, a_1^*, \ldots, a_p^*, l \end{matrix}\right)$$
$$a_j^* = a_j - \frac{\sigma}{2}, \quad j = 1, \ldots, p; \quad b_0^* = 1 - \frac{\sigma}{2}; \quad b_j^* = b_j - \frac{\sigma}{2},$$
$$j = 1, \ldots, p-1; \quad h = \frac{\nu}{2}, \quad k = -\frac{\nu}{2}, \quad l = -\frac{1+\nu}{2}$$
$$\left[|\arg \lambda| < \pi, \quad \operatorname{Re} \sigma > |\operatorname{Re} \nu|, \quad \operatorname{Re} a_j > \frac{1}{2} \operatorname{Re} \sigma - \frac{3}{4}, \quad y > 0\right]$$
ET II 118(53)

2. $$\int_0^\infty x^{\sigma-1} \, {}_pF_p\left(a_1, \ldots, a_p; b_1, \ldots, b_p; -\lambda x^2\right) \, Y_\nu(xy) \, dx$$
$$= \frac{\Gamma(b_1) \ldots \Gamma(b_p)}{2\lambda^{\frac{1}{2}\sigma} \Gamma(a_1) \ldots \Gamma(a_p)} \, G_{p+2,p+3}^{p+2,1}\left(\frac{y^2}{4\lambda} \;\middle|\; \begin{matrix} b_0^*, \ldots, b_p^*, l \\ h, k, a_1^*, \ldots, a_p^*, l \end{matrix}\right)$$
$$b_0^* = 1 - \frac{\sigma}{2}; \quad a_j^* = a_j - \frac{\sigma}{2}, \quad b_{j*} = b_j - \frac{\sigma}{2}; \quad j = 1, \ldots, p; \quad h = \frac{\nu}{2}, \quad k = -\frac{\nu}{2}, \quad l = -\frac{1+\nu}{2}$$
$$\left[\operatorname{Re} \lambda > 0, \quad \operatorname{Re} \sigma > |\operatorname{Re} \nu|, \quad \operatorname{Re} a_j > \frac{1}{2} \operatorname{Re} \sigma - \frac{3}{4}, \quad y > 0\right]$$
ET II 119(54)
