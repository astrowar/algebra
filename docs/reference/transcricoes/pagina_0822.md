# Associated Legendre functions and powers
**773** ... **7.135**

7. $$\int_1^\infty x^{-\rho}\,(x^2-1)^{-\frac{1}{2}\mu}\,P_\nu^\mu(x)\,dx = \frac{2^{\rho+\mu-2}\,\Gamma\left(\frac{\rho+\mu+\nu}{2}\right)\Gamma\left(\frac{\rho+\mu-\nu-1}{2}\right)}{\sqrt{\pi}\,\Gamma(\rho)}$$
$$[\operatorname{Re}\mu < 1,\quad \operatorname{Re}(\rho+\mu+\nu) > 0,\quad \operatorname{Re}(\rho+\mu-\nu) > 1]\quad \text{ET II 320(3)}$$

**7.133**

1. $$\int_u^\infty Q_\nu(x)\,(x-u)^{\mu-1}\,dx = \Gamma(\mu)\,e^{\mu\pi i}\,(u^2-1)^{\frac{1}{2}\mu}\,Q_\nu^{-\mu}(u)$$
$$[|\arg(u-1)| < \pi,\quad 0 < \operatorname{Re}\mu < 1 + \operatorname{Re}\nu]\quad \text{MO 90a}$$

2. $$\int_u^\infty (x^2-1)^{\frac{1}{2}\lambda}\,Q_\nu^{-\lambda}(x)\,(x-u)^{\mu-1}\,dx = \Gamma(\mu)\,e^{\mu\pi i}\,(u^2-1)^{\frac{1}{2}\lambda+\frac{1}{2}\mu}\,Q_\nu^{-\lambda-\mu}(u)$$
$$[|\arg(u-1)| < \pi,\quad 0 < \operatorname{Re}\mu < 1 + \operatorname{Re}(\nu-\lambda)]\quad \text{ET II 204(30)}$$

**7.134**

1. $$\int_1^\infty (x-1)^{\lambda-1}\,(x^2-1)^{\frac{1}{2}\mu}\,P_\nu^\mu(x)\,dx = \frac{2^{\lambda+\mu}\,\Gamma(\lambda)\,\Gamma(-\lambda-\mu-\nu)\,\Gamma(1-\lambda-\mu+\nu)}{\Gamma(1-\mu+\nu)\,\Gamma(-\mu-\nu)\,\Gamma(1-\lambda-\mu)}$$
$$[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}(\lambda+\mu+\nu) < 0,\quad \operatorname{Re}(\lambda+\mu-\nu) < 1]\quad \text{ET II 321(4)}$$

2. $$\int_1^\infty (x-1)^{\lambda-1}\,(x^2-1)^{-\frac{1}{2}\mu}\,P_\nu^\mu(x)\,dx = -\,\frac{2^{\lambda-\mu}\,\sin\pi\nu\,\Gamma(\lambda-\mu)\,\Gamma(-\lambda+\mu-\nu)\,\Gamma(1-\lambda+\mu+\nu)}{\pi\,\Gamma(1-\lambda)}$$
$$[\operatorname{Re}(\lambda-\mu) > 0,\quad \operatorname{Re}(\mu-\lambda-\nu) > 0,\quad \operatorname{Re}(\mu-\lambda+\nu) > -1]\quad \text{ET II 321(5)}$$

**7.135**

1. $$\int_{-1}^1 (1-x^2)^{-\frac{1}{2}\mu}\,(z-x)^{-1}\,P_{\mu+n}^\mu(x)\,dx = 2e^{-i\mu\pi}\,(z^2-1)^{-\frac{1}{2}\mu}\,Q_{\mu+n}^\mu(z)$$
$$[n = 0, 1, 2, \ldots,\quad \operatorname{Re}\mu + n > -1,\; z \text{ is in the complex plane with a cut along the interval } (-1, 1)$$
$$\text{of the real axis.}]\quad \text{ET II 316(17)}$$

2. $$\begin{aligned} \int_1^\infty (x-1)^{\lambda-1}\,(x^2-1)^{\mu/2}\,(x+z)^{-\rho}\,P_\nu^\mu(x)\,dx \\ = \frac{2^{\lambda+\mu-\rho}\,\Gamma(\lambda-\rho)\,\Gamma(\rho-\lambda-\mu-\nu)\,\Gamma(\rho-\lambda-\mu+\nu+1)}{\Gamma(1-\mu+\nu)\,\Gamma(-\mu-\nu)\,\Gamma(1+\rho-\lambda-\mu)} \\ \times\; {}_3F_2\left(\rho, \rho-\lambda-\mu-\nu, \rho-\lambda-\mu+\nu+1; \rho-\lambda+1, \rho-\lambda-\mu+1; \frac{1+z}{2}\right) \\ +\; \frac{\Gamma(\rho-\lambda)\,\Gamma(\lambda)}{\Gamma(\rho)\,\Gamma(1-\mu)}\,2^\mu\,(z+1)^{\lambda-\rho}\; {}_3F_2\left(\lambda, -\mu-\nu, 1-\mu+\nu; 1-\mu, 1-\rho+\lambda; \frac{1+z}{2}\right) \end{aligned}$$
$$[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}(\rho-\lambda-\mu-\nu) > 0,\quad \operatorname{Re}(\rho-\lambda-\mu+\nu+1) > 0,\quad |\arg(z+1)| < \pi]\quad \text{ET II 322(9)}$$
