# Confluent hypergeometric functions and exponentials
**827** ... **7.627**

**7.627**

1. $$\int_0^\infty x^{2\lambda-1}(a+x)^{-\mu-\frac{1}{2}}\, e^{\frac{1}{2}x}\; W_{k,\mu}(a+x)\; dx = \frac{\Gamma(2\lambda)\,\Gamma\left(\frac{1}{2}-k+\mu-2\lambda\right)}{\Gamma\left(\frac{1}{2}-k+\mu\right)}\, a^{\lambda-\mu-\frac{1}{2}}\; W_{k+\lambda,\,\mu-\lambda}(a)$$

$$\left[\,|\arg a| < \pi,\quad 0 < 2\operatorname{Re}\lambda < \frac{1}{2} - \operatorname{Re}(k+\mu)\,\right] \qquad \text{ET II 411(50)}$$

2. $$\begin{aligned} \int_0^\infty x^{2\lambda-1}(a+x)^{-\mu-\frac{1}{2}}\, e^{-\frac{1}{2}x}\; M_{k,\mu}^{-\frac{1}{2}x}(a+x)\; dx \\[4pt] = \frac{\Gamma(2\lambda)\,\Gamma(2\mu+1)\,\Gamma\left(k+\mu-2\lambda+\frac{1}{2}\right)}{\Gamma\left(k+\mu+\frac{1}{2}\right)\,\Gamma(1-2\lambda+2\mu)}\, a^{\lambda-\mu-\frac{1}{2}}\; M_{k-\lambda,\,\mu-\lambda}(a) \end{aligned}$$

$$\left[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}(k+\mu-2\lambda) > -\frac{1}{2}\right] \qquad \text{ET II 405(20)}$$

3. $$\int_0^\infty x^{2\lambda-1}(a+x)^{-\mu-\frac{1}{2}}\, e^{-\frac{1}{2}x}\; W_{k,\mu}(a+x)\; dx = \Gamma(2\lambda)\, a^{\lambda-\mu-\frac{1}{2}}\; W_{k-\lambda,\,\mu-\lambda}(a)$$

$$\left[|\arg a| < \pi,\quad \operatorname{Re}\lambda > 0\right] \qquad \text{ET II 411(47)}$$

4. $$\int_0^\infty x^{\lambda-1}(a+x)^{k-\lambda-1}\, e^{-\frac{1}{2}x}\; W_{k,\mu}(a+x)\; dx = \Gamma(\lambda)\, a^{k-1}\; W_{k-\lambda,\,\mu}(a)$$

$$\left[|\arg a| < \pi,\quad \operatorname{Re}\lambda > 0\right] \qquad \text{ET II 411(48)}$$

5. $$\int_0^\infty x^{\rho-1}(a+x)^{-\sigma}\, e^{-\frac{1}{2}x}\; W_{k,\mu}(a+x)\; dx = \Gamma(\rho)\, a^\rho e^{\frac{1}{2}a}\; G_{23}^{30}\left(a\;\left|\,\begin{array}{c} 0,\;1-k-\sigma \\[2pt] -\rho,\;\frac{1}{2}+\mu-\sigma,\;\frac{1}{2}-\mu-\sigma \end{array}\,\right.\right)$$

$$\left[|\arg a| < \pi,\quad \operatorname{Re}\rho > 0\right] \qquad \text{ET II 411(49)}$$

6. $$\begin{aligned} \int_0^\infty x^{\rho-1}(a+x)^{-\sigma}\, e^{\frac{1}{2}x}\; W_{k,\mu}(a+x)\; dx \\[4pt] = \frac{\Gamma(\rho)\, a^\rho e^{-\frac{1}{2}a}}{\Gamma\left(\frac{1}{2}-k+\mu\right)\,\Gamma\left(\frac{1}{2}-k-\mu\right)}\; G_{23}^{31}\left(a\;\left|\,\begin{array}{c} k-\sigma+1,\;0 \\[2pt] -\rho,\;\frac{1}{2}+\mu-\sigma,\;\frac{1}{2}-\mu-\sigma \end{array}\,\right.\right) \end{aligned}$$

$$\left[|\arg a| < \pi,\quad 0 < \operatorname{Re}\rho < \operatorname{Re}(\sigma-k)\right] \qquad \text{ET II 412(51)}$$

7. $$\int_0^\infty e^{-\frac{1}{2}(a+x)}\; \frac{(a+x)^{2\kappa-1}}{(ax)^\kappa}\; W_{\kappa,\mu}(x)\; \frac{dx}{x} = \frac{\Gamma\left(\frac{1}{2}-\mu-\kappa\right)\,\Gamma\left(\frac{1}{2}+\mu-\kappa\right)}{a\,\Gamma(1-2\kappa)}\; W_{\kappa,\mu}(a)$$

$$\left[\operatorname{Re}\left(\frac{1}{2} \pm \mu-\kappa\right) > 0\right] \qquad \text{BU 126(7a)}$$

8. $$\begin{aligned} \int_0^\infty e^{-\frac{1}{2}x}\, x^{\gamma+\alpha-1}\; M_{\kappa,\mu}(x)\; \frac{dx}{(x+a)^\alpha} \\[4pt] = \frac{\Gamma(1+2\mu)\,\Gamma\left(\frac{1}{2}+\mu+\gamma\right)\,\Gamma(\kappa-\gamma)}{\Gamma\left(\frac{1}{2}+\mu-\gamma\right)\,\Gamma\left(\frac{1}{2}+\mu+\kappa\right)}\; {}_2F_2\left(\alpha,\,\kappa-\gamma;\,\frac{1}{2}+\mu-\gamma,\,\frac{1}{2}-\mu-\gamma;\,a\right) \\[4pt] + \frac{\Gamma\left(\alpha+\gamma+\frac{1}{2}+\mu\right)\,\Gamma\left(-\gamma-\frac{1}{2}-\mu\right)}{\Gamma(\alpha)}\; a^{\gamma+\frac{1}{2}+\mu} \\[4pt] \times\; {}_2F_2\left(\alpha+\gamma+\mu+\frac{1}{2},\,\kappa+\mu+\frac{1}{2};\,1+2\mu,\,\frac{3}{2}+\mu+\gamma;\,a\right) \end{aligned}$$

$$\left[\operatorname{Re}\left(\gamma+\alpha+\frac{1}{2}+\mu\right) > 0,\quad \operatorname{Re}(\gamma-\kappa) < 0\right] \qquad \text{BU 126(8)a}$$
