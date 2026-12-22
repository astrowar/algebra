# Bessel functions and powers
**683** ... **6.576**

**6.574**

1.$^8$ $$\begin{aligned} \int_0^\infty J_\nu(\alpha t)\, J_\mu(\beta t)\, t^{-\lambda}\, dt &= \frac{\alpha^\nu \Gamma\left(\frac{\nu+\mu-\lambda+1}{2}\right)}{2^\lambda \beta^{\nu-\lambda+1} \Gamma\left(\frac{-\nu+\mu+\lambda+1}{2}\right) \Gamma(\nu+1)} \\ &\quad \times F\left(\frac{\nu+\mu-\lambda+1}{2}, \frac{\nu-\mu-\lambda+1}{2}; \nu+1; \frac{\alpha^2}{\beta^2}\right) \\ &\quad \big[\operatorname{Re}(\nu+\mu-\lambda+1) > 0, \quad \operatorname{Re}\lambda > -1, \quad 0 < \alpha < \beta\big] \quad \text{WA 439(2)a, MO 49} \end{aligned}$$

If we reverse the positions of $\nu$ and $\mu$ and at the same time reverse the positions of $\alpha$ and $\beta$, the function on the right-hand side of this equation will change. Thus, the right-hand side represents a function of $\frac{\alpha}{\beta}$ that is not analytic at $\frac{\alpha}{\beta} = 1$.

For $\alpha = \beta$, we have the following equation:

2. $$\begin{aligned} \int_0^\infty J_\nu(\alpha t)\, J_\mu(\alpha t)\, t^{-\lambda}\, dt &= \frac{\alpha^{\lambda-1} \Gamma(\lambda) \Gamma\left(\frac{\nu+\mu-\lambda+1}{2}\right)}{2^\lambda \Gamma\left(\frac{-\nu+\mu+\lambda+1}{2}\right) \Gamma\left(\frac{\nu+\mu+\lambda+1}{2}\right) \Gamma\left(\frac{\nu-\mu+\lambda+1}{2}\right)} \\ &\quad \big[\operatorname{Re}(\nu+\mu+1) > \operatorname{Re}\lambda > 0, \quad \alpha > 0\big] \\ &\quad \text{MO 49, WA 441(2)a} \end{aligned}$$

If $\mu-\nu+\lambda+1$ (or $\nu-\mu+\lambda+1$) is a negative integer, the right-hand side of equation **6.574 1** (or **6.574 3**) vanishes. The cases in which the hypergeometric function $F$ in **6.574 3** (or **6.574 1**) can be reduced to an elementary function are then especially important.

3.$^*$ $$\begin{aligned} \int_0^\infty J_\nu(\alpha t)\, J_\mu(\beta t)\, t^{-\lambda}\, dt &= \frac{\beta^\nu \Gamma\left(\frac{\mu+\nu-\lambda+1}{2}\right)}{2^\lambda \alpha^{\mu-\lambda+1} \Gamma\left(\frac{\nu-\mu+\lambda+1}{2}\right) \Gamma(\nu+1)} \\ &\quad \times F\left(\frac{\nu+\mu-\lambda+1}{2}, \frac{-\nu+\mu-\lambda+1}{2}; \mu+1; \frac{\beta^2}{\alpha^2}\right) \\ &\quad \big[\operatorname{Re}(\nu+\mu-\lambda+1) > 0, \quad \operatorname{Re}\lambda > -1, \quad 0 < \beta < \alpha\big] \quad \text{MO 50, WA 440(3)a} \end{aligned}$$

If $\mu-\nu+\lambda+1$ (or $\nu-\mu+\lambda+1$) is a negative integer, the right-hand side of equation **6.754 1** (or **6.574 3**) vanishes. The cases in which the hypergeometric function $F$ in **6.754 3** (or **6.574 1**) can be reduced to an elementary function are then especially important.

**6.575**

1.$^{11}$ $$\begin{aligned} \int_0^\infty J_{\nu+1}(\alpha t)\, J_\mu(\beta t)\, t^{\mu-\nu}\, dt &= 0 \quad [\alpha < \beta] \\ &= \frac{(\alpha^2-\beta^2)^{\nu-\mu} \beta^\mu}{2^{\nu-\mu} \alpha^{\nu+1} \Gamma(\nu-\mu+1)} \quad [\alpha \geq \beta] \\ &\quad \big[\operatorname{Re}(\nu+1) > \operatorname{Re}\mu > -1\big] \quad \text{MO 51} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty \frac{J_\nu(x)\, J_\mu(x)}{x^{\nu+\mu}}\, dx &= \frac{\sqrt{\pi}\, \Gamma(\nu+\mu)}{2^{\nu+\mu} \Gamma\left(\nu+\mu+\frac{1}{2}\right) \Gamma\left(\nu+\frac{1}{2}\right) \Gamma\left(\mu+\frac{1}{2}\right)} \\ &\quad \big[\operatorname{Re}(\nu+\mu) > 0\big] \quad \text{KU 147(17), WA 434(1)} \end{aligned}$$
