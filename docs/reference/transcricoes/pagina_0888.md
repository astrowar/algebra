# Confluent hypergeometric functions and other special functions
**839** ... **7.681**

## 7.68 Combinations of confluent hypergeometric functions and other special functions
**Combinations of confluent hypergeometric functions and associated Legendre functions**

### 7.681

1. $$\int_0^\infty x^{-1/2}(a+x)^\mu e^{-\frac{1}{2}x} P_\nu^{-2\mu}\left(1+2\frac{x}{a}\right) M_{k,\mu}(x)\, dx$$
$$= -\frac{\sin(\nu\pi)}{\pi\,\Gamma(k)}\Gamma(2\mu+1)\,\Gamma\left(k-\mu+\nu+\frac{1}{2}\right)\Gamma\left(k-\mu-\nu-\frac{1}{2}\right)e^{\frac{1}{2}a}W_{\rho,\sigma}(a),$$
$$\rho = \frac{1}{2}-k+\mu, \quad \sigma = \frac{1}{2}+\nu$$
$$[|\arg a| < \pi, \quad \operatorname{Re}\mu > -\frac{1}{2}, \quad \operatorname{Re}(k-\mu) > \left|\operatorname{Re}\nu+\frac{1}{2}\right|] \quad \text{ET II 403(11)}$$

2. $$\int_0^\infty x^{-1/2}(a+x)^{-\mu}e^{-\frac{1}{2}x} P_\nu^{-2\mu}\left(1+2\frac{x}{a}\right) M_{k,\mu}(x)\, dx$$
$$= \frac{\Gamma(2\mu+1)\,\Gamma\left(k+\mu+\nu+\frac{1}{2}\right)\Gamma\left(k+\mu-\nu-\frac{1}{2}\right)e^{\frac{1}{2}a}}{\Gamma\left(k+\mu+\frac{1}{2}\right)\Gamma(2\mu+\nu+1)\Gamma(2\mu-\nu)} W_{\frac{1}{2}-k-\mu,\,\frac{1}{2}+\nu}(a)$$
$$[|\arg a| < \pi, \quad \operatorname{Re}\mu > -\frac{1}{2}, \quad \operatorname{Re}(k+\mu) > \left|\operatorname{Re}\nu+\frac{1}{2}\right|] \quad \text{ET II 403(12)}$$

3. $$\int_0^\infty x^{-\frac{1}{2}-\frac{1}{2}\mu-\nu}(a+x)^{\frac{1}{2}\mu}e^{-\frac{1}{2}x} P_{k+\nu-\frac{3}{2}}^\mu\left(1+2\frac{x}{a}\right) W_{k,\nu}(x)\, dx$$
$$= \frac{\Gamma(1-\mu-2\nu)}{\Gamma\left(\frac{3}{2}-k-\mu-\nu\right)}a^{-\frac{1}{4}+\frac{1}{2}k-\frac{1}{2}\nu}e^{\frac{1}{2}a}W_{\rho,\sigma}(a)$$
$$2\rho = \frac{1}{2}+2\mu+\nu-k, \quad 2\sigma = k+3\nu-\frac{3}{2}$$
$$[|\arg a| < \pi, \quad \operatorname{Re}\mu < 1, \quad \operatorname{Re}(\mu+2\nu) < 1] \quad \text{ET II 407(32)}$$

4. $$\int_0^\infty x^{-\frac{1}{2}-\frac{1}{2}\mu-\nu}(a+x)^{-\frac{1}{2}\mu}e^{-\frac{1}{2}x} P_{k+\mu+\nu-\frac{3}{2}}^\mu\left(1+2\frac{x}{a}\right) W_{k,\nu}(x)\, dx$$
$$= \frac{\Gamma(1-\mu-2\nu)}{\Gamma\left(\frac{3}{2}-k-\mu-\nu\right)}a^{-\frac{1}{2}+\frac{1}{2}k-\frac{1}{2}\nu}e^{\frac{1}{2}a}W_{\rho,\sigma}(a)$$
$$2\rho = \frac{1}{2}-k+\nu, \quad 2\sigma = k+2\mu+3\nu-\frac{3}{2}$$
$$[|\arg a| < \pi, \quad \operatorname{Re}\mu < 1, \quad \operatorname{Re}(\mu+2\nu) < 1] \quad \text{ET II 408(33)}$$

5. $$\int_0^\infty x^{\mu-\frac{1}{4}k-\frac{1}{2}\nu-\frac{1}{2}}(a+x)^{\frac{1}{2}\nu}e^{-\frac{1}{2}x} Q_{\mu-k+\frac{3}{2}}^\nu\left(1+2\frac{x}{a}\right) M_{k,\nu}(x)\, dx$$
$$= \frac{e^{\nu\pi i}\,\Gamma(1+2\mu-\nu)\,\Gamma(1+2\mu)\,\Gamma\left(\frac{5}{2}-k+\mu+\nu\right)}{2\,\Gamma\left(\frac{1}{2}+k+\mu\right)}a^{\frac{1}{4}(\kappa+2\mu-2\nu+5)}e^{\frac{1}{2}a}W_{\rho,\sigma}(a)$$
$$2\rho = \frac{1}{2}-k-\mu+2\nu, \quad 2\sigma = k-3\mu-\frac{3}{2}$$
$$[|\arg a| < \pi, \quad \operatorname{Re}\mu > -\frac{1}{2}, \quad \operatorname{Re}(2\mu-\nu) > -1] \quad \text{ET II 404(14)}$$
