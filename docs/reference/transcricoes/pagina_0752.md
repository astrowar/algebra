# Bessel functions, exponentials, and powers
**703** ... **6.625**

2. $$\int_0^\infty \sqrt{x} e^{-\alpha x} K_{\pm\frac{1}{2}}(\beta x)\, dx = \sqrt{\frac{\pi}{2\beta}}\, \frac{1}{\alpha+\beta}$$ MO 181

3. $$\int_0^\infty e^{-tz} (z^2-1)^{-1/2} K_\mu(t) t^\nu\, dt = \frac{\Gamma(\nu-\mu+1)}{(z^2-1)^{-\frac{1}{2}(\nu+1)}} e^{i\mu\pi} Q_\nu^\mu(z)$$

$$[\operatorname{Re}(\nu\pm\mu) > -1]$$ EH II 57(7)

4. $$\int_0^\infty e^{-tz} (z^2-1)^{-1/2} I_{-\mu}(t) t^\nu\, dt = \frac{\Gamma(-\nu-\mu)}{(z^2-1)^{\frac{1}{2}\nu}} P_\nu^\mu(z)$$ $$[\operatorname{Re}(\nu+\mu) < 0]$$ EH II 57(8)

5. $$\int_0^\infty e^{-tz} (z^2-1)^{-\frac{1}{2}} I_\mu(t) t^\nu\, dt = \frac{\Gamma(\nu+\mu+1)}{(z^2-1)^{-\frac{1}{2}(\nu+1)}} P_\nu^{-\mu}(z)$$

$$[\operatorname{Re}(\nu+\mu) > -1]$$ EH II 57(9)

6. $$\int_0^\infty e^{-t\cos\theta} J_\mu(t\sin\theta)\, t^\nu\, dt = \Gamma(\nu+\mu+1) P_\nu^{-\mu}(\cos\theta)$$

$$[\operatorname{Re}(\nu+\mu) > -1,\quad 0 \le \theta < \tfrac{1}{2}\pi]$$ EH II 57(10)

7. $$\int_0^\infty \frac{J_\nu(bx) x^\nu}{e^{\pi x}-1}\, dx = \frac{(2b)^\nu \Gamma\left(\nu+\frac{1}{2}\right)}{\sqrt{\pi}} \sum_{n=1}^\infty \frac{1}{(n^2\pi^2+b^2)^{\nu+\frac{1}{2}}}$$

$$[\operatorname{Re}\nu > 0,\quad |\operatorname{Im} b| < \pi]$$ WA 423(9)

**6.625**

1. $$\int_0^1 x^{\lambda-\nu-1} (1-x)^{\mu-1} e^{\pm i\alpha x} J_\nu(\alpha x)\, dx = \frac{2^{-\nu}\alpha^\nu \Gamma(\lambda)\Gamma(\mu)}{\Gamma(\lambda+\mu)\Gamma(\nu+1)}\; {}_2F_2\left(\lambda, \nu+\frac{1}{2}; \lambda+\mu, 2\nu+1; \pm 2i\alpha\right)$$

$$[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}\mu > 0]$$ ET II 194(58)a

2. $$\int_0^1 x^\nu (1-x)^{\mu-1} e^{\pm i\alpha x} J_\nu(\alpha x)\, dx = \frac{(2\alpha)^\nu \Gamma(\mu)\Gamma\left(\nu+\frac{1}{2}\right)}{\sqrt{\pi}\,\Gamma(\mu+2\nu+1)}\; {}_1F_1\left(\nu+\frac{1}{2}; \mu+2\nu+1; \pm 2i\alpha\right)$$

$$[\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > -\tfrac{1}{2}]$$ ET II 194(57)a

3. $$\int_0^1 x^\nu (1-x)^{\mu-1} e^{\pm\alpha x} J_\nu(\alpha x)\, dx = \frac{(2\alpha)^\nu \Gamma\left(\nu+\frac{1}{2}\right)\Gamma(\mu)}{\sqrt{\pi}\,\Gamma(\mu+2\nu+1)}\; {}_1F_1\left(\nu+\frac{1}{2}; \mu+2\nu+1; \pm 2\alpha\right)$$

$$[\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > -\tfrac{1}{2}]$$ BU 9(16a), ET II 197(77)a

4. $$\begin{aligned} \int_0^1 x^{\lambda-1} (1-x)^{\mu-1} e^{\pm\alpha x} I_\nu(\alpha x)\, dx &= \frac{\left(\frac{1}{2}\alpha\right)^\nu \Gamma(\lambda+\nu)\Gamma(\mu)}{\Gamma(\nu+1)\Gamma(\lambda+\mu+\nu)} \\ &\quad \times\; {}_2F_2\left(\nu+\frac{1}{2}, \lambda+\nu; 2\nu+1, \mu+\lambda+\nu; \pm 2\alpha\right) \end{aligned}$$

$$[\operatorname{Re}\mu > 0,\quad \operatorname{Re}(\lambda+\nu) > 0]$$ ET II 197(78)a

5. $$\int_0^1 x^{\mu-\kappa} (1-x)^{2\kappa-1} I_{\mu-\kappa}\left(\frac{1}{2}xz\right) e^{-\frac{1}{2}xz}\, dx = \frac{\Gamma(2\kappa)}{\sqrt{\pi}\,\Gamma(1+2\mu)} e^{\frac{z}{2}} z^{-\kappa-\frac{1}{2}} M_{\kappa,\mu}(z)$$

$$[\operatorname{Re}\left(\kappa-\frac{1}{2}-\mu\right) < 0,\quad \operatorname{Re}\kappa > 0]$$ BU 129(14a)
