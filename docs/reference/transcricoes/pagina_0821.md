# Associated Legendre Functions
**772** ... **7.129**

**7.129**
$$\int_{-1}^{1} P_\nu(x)\, P_\lambda(x) (1+x)^{\lambda+\nu}\, dx = \frac{2^{\lambda+\nu+1} \left[\Gamma(\lambda+\nu+1)\right]^4}{\left[\Gamma(\lambda+1)\, \Gamma(\nu+1)\right]^2 \Gamma(2\lambda+2\nu+2)}$$
$$\left[\operatorname{Re}(\nu+\lambda+1) > 0\right] \quad \text{EH I 172(30)}$$

**7.131**

1. $$\begin{aligned} \int_{1}^{\infty} (x-1)^{-\frac{1}{2}\mu} (x+1)^{\frac{1}{2}\mu-\frac{1}{2}} (z+x)^{\mu-\frac{1}{2}}\, P_\nu^\mu(x)\, dx \\ = \pi^{1/2} \frac{\Gamma(-\mu-\nu)\, \Gamma(1-\mu+\nu)}{\Gamma\left(\frac{1}{2}-\mu\right)} (z-1)^\mu \left\{ P_\nu^\mu \left[ \left( \frac{1+z}{2} \right)^{1/2} \right] \right\}^2 \end{aligned}$$
$$\left[\operatorname{Re}(\mu+\nu) < 0, \quad \operatorname{Re}(\mu-\nu) < 1, \quad |\arg(z+1)| < \pi\right] \quad \text{ET II 321(6)}$$

2. $$\begin{aligned} \int_{1}^{\infty} (x-1)^{-\frac{1}{2}\mu} (x+1)^{\frac{1}{2}\mu-\frac{1}{2}} (z+x)^{\mu-\frac{3}{2}}\, P_\nu^\mu(x)\, dx \\ = \frac{\pi^{1/2}\, \Gamma(1-\mu-\nu)\, \Gamma(2-\mu+\nu)\, (z-1)^{\mu-\frac{1}{2}}\, (z+1)^{-1/2}}{\Gamma\left(\frac{3}{2}-\mu\right)}\, P_\nu^\mu \left[ \left( \frac{1+z}{2} \right)^{1/2} \right] P_\nu^{\mu-1} \left[ \left( \frac{1+z}{2} \right)^{1/2} \right] \end{aligned}$$
$$\left[\operatorname{Re}\mu < 1, \quad \operatorname{Re}(\mu+\nu) < 1, \quad \operatorname{Re}(\mu-\nu) < 2, \quad |\arg(1+z)| < \pi\right] \quad \text{ET II 321(7)}$$

**7.132**

1. $$\int_{-1}^{1} (1-x^2)^{\lambda-1}\, P_\nu^\mu(x)\, dx = \frac{\pi 2^\mu\, \Gamma\left(\lambda+\frac{1}{2}\mu\right) \Gamma\left(\lambda-\frac{1}{2}\mu\right)}{\Gamma\left(\lambda+\frac{1}{2}\nu+\frac{1}{2}\right) \Gamma\left(\lambda-\frac{1}{2}\nu\right) \Gamma\left(-\frac{1}{2}\mu+\frac{1}{2}\nu+1\right) \Gamma\left(-\frac{1}{2}\mu-\frac{1}{2}\nu+\frac{1}{2}\right)}$$
$$\left[2\operatorname{Re}\lambda > |\operatorname{Re}\mu|\right] \quad \text{ET II 316(16)}$$

2. $$\int_{1}^{\infty} (x^2-1)^{\lambda-1}\, P_n^\mu(x)\, dx = \frac{2^{\mu-1}\, \Gamma\left(\lambda-\frac{1}{2}\mu\right) \Gamma\left(1-\lambda+\frac{1}{2}\nu\right) \Gamma\left(\frac{1}{2}-\lambda-\frac{1}{2}\nu\right)}{\Gamma\left(1-\frac{1}{2}\mu+\frac{1}{2}\nu\right) \Gamma\left(\frac{1}{2}-\frac{1}{2}\mu-\frac{1}{2}\nu\right) \Gamma\left(1-\lambda-\frac{1}{2}\mu\right)}$$
$$\left[\operatorname{Re}\lambda > \operatorname{Re}\mu, \quad \operatorname{Re}(1-2\lambda-\nu) > 0, \quad \operatorname{Re}(2-2\lambda+\nu) > 0\right] \quad \text{ET II 320(2)}$$

3.<sup>9</sup> $$\int_{1}^{\infty} (x^2-1)^{\lambda-1}\, Q_\nu^\mu(x)\, dx = e^{\mu\pi i} \frac{\Gamma\left(\frac{1}{2}+\frac{1}{2}\nu+\frac{1}{2}\mu\right) \Gamma\left(1-\lambda+\frac{1}{2}\nu\right) \Gamma\left(\lambda+\frac{1}{2}\mu\right) \Gamma\left(\lambda-\frac{1}{2}\mu\right)}{2^{2-\mu}\, \Gamma\left(1+\frac{1}{2}\nu-\frac{1}{2}\mu\right) \Gamma\left(\frac{1}{2}+\lambda+\frac{1}{2}\nu\right)}$$
$$\left[|\operatorname{Re}\mu| < 2\operatorname{Re}\lambda < \operatorname{Re}\nu+2\right] \quad \text{ET II 324(23)}$$

4. $$\int_{0}^{1} x^\sigma (1-x^2)^{-\frac{1}{2}\mu}\, P_\nu^\mu(x)\, dx = \frac{2^{\mu-1}\, \Gamma\left(\frac{1}{2}+\frac{1}{2}\sigma\right) \Gamma\left(1+\frac{1}{2}\sigma\right)}{\Gamma\left(1+\frac{1}{2}\sigma-\frac{1}{2}\nu-\frac{1}{2}\mu\right) \Gamma\left(\frac{1}{2}\sigma+\frac{1}{2}\nu-\frac{1}{2}\mu+\frac{3}{2}\right)}$$
$$\left[\operatorname{Re}\mu < 1, \quad \operatorname{Re}\sigma > -1\right] \quad \text{EH I 172(24)}$$

5. $$\int_{0}^{1} x^\sigma (1-x^2)^{\frac{1}{2}m}\, P_\nu^m(x)\, dx = \frac{(-1)^m 2^{-m-1}\, \Gamma\left(\frac{1}{2}+\frac{1}{2}\sigma\right) \Gamma\left(1+\frac{1}{2}\sigma\right) \Gamma(1+m+\nu)}{\Gamma(1-m+\nu)\, \Gamma\left(1+\frac{1}{2}\sigma+\frac{1}{2}m-\frac{1}{2}\nu\right) \Gamma\left(\frac{3}{2}+\frac{1}{2}\sigma+\frac{1}{2}m+\frac{1}{2}\nu\right)}$$
$$\left[\operatorname{Re}\sigma > -1, \quad m \text{ is a positive integer}\right] \quad \text{EH I 172(25), ET II 313(4)}$$

6. $$\begin{aligned} \int_{0}^{1} (1-x^2)^\eta\, P_\nu^\mu(x)\, dx &= \frac{2^{\mu-1}\, \Gamma\left(1+\eta-\frac{1}{2}\mu\right) \Gamma\left(\frac{1}{2}+\frac{1}{2}\sigma\right)}{\Gamma(1-\mu)\, \Gamma\left(\frac{3}{2}+\eta+\frac{1}{2}\sigma-\frac{1}{2}\mu\right)} \\ &\quad \times {}_3F_2\left( \frac{\nu-\mu+1}{2}, -\frac{\mu+\nu}{2}, 1+\eta-\frac{\mu}{2};\ 1-\mu, \frac{3+\sigma-\mu}{2}+\eta;\ 1 \right) \end{aligned}$$
$$\left[\operatorname{Re}\left(\eta-\frac{1}{2}\mu\right) > -1, \operatorname{Re}\sigma > -1\right] \quad \text{ET II 314(6)}$$
