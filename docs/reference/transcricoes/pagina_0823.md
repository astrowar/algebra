# Associated Legendre Functions
**774** ... **7.136**

3. $$\begin{aligned}
&\int_1^\infty (x-1)^{\lambda-1} \left(x^2-1\right)^{-\mu/2} (x+z)^{-\rho} P_\nu^\mu(x)\, dx \\
&\quad = -\frac{\sin(\nu\pi)\, \Gamma(\lambda-\mu-\rho)\, \Gamma(\rho-\lambda+\mu-\nu)\, \Gamma(\rho-\lambda+\mu+\nu+1)}{2^{\rho-\lambda+\mu}\pi\, \Gamma(1+\rho-\lambda)} \\
&\quad\quad \times\, {}_3F_2\left(\rho, \rho-\lambda+\mu-\nu, \rho-\lambda+\mu+\nu+1; 1+\rho-\lambda, 1+\rho-\lambda+\mu; \frac{1+z}{2}\right) \\
&\quad\quad + \frac{\Gamma(\lambda-\mu)\, \Gamma(\rho-\lambda+\mu)}{\Gamma(\rho)\, \Gamma(1-\mu)} (z+1)^{\lambda-\rho-\mu} \\
&\quad\quad \times\, {}_3F_2\left(\lambda-\mu, -\nu, \nu+1; 1+\lambda-\mu-\rho, 1-\mu; \frac{1+z}{2}\right) \\
&\quad \left[\operatorname{Re}(\lambda-\mu)>0,\quad \operatorname{Re}(\rho-\lambda+\mu-\nu)>0,\quad \operatorname{Re}(\rho-\lambda+\mu+\nu+1)>0,\quad |\arg(z+1)|<\pi\right]
\end{aligned}$$

ET II 322(10)

**7.136**

1. $$\begin{aligned}
&\int_{-1}^1 \left(1-x^2\right)^{\lambda-1} \left(1-a^2x^2\right)^{\mu/2} P_\nu(ax)\, dx \\
&\quad = \frac{\pi 2^\mu \Gamma(\lambda)}{\Gamma\left(\frac{1}{2}+\lambda\right) \Gamma\left(\frac{1}{2}-\frac{1}{2}\mu-\frac{1}{2}\nu\right) \Gamma\left(1-\frac{1}{2}\mu+\frac{1}{2}\nu\right)}\; {}_2F_1\left(-\frac{\mu+\nu}{2}, \frac{1-\mu+\nu}{2}; \frac{1}{2}+\lambda; a^2\right) \\
&\quad \left[\operatorname{Re}\lambda>0,\quad -1<a<1\right]
\end{aligned}$$

ET II 318(31)

2. $$\begin{aligned}
&\int_1^\infty \left(x^2-1\right)^{\lambda-1} \left(a^2x^2-1\right)^{\mu/2} P_\nu^\mu(ax)\, dx \\
&\quad = \frac{\Gamma(\lambda)\, \Gamma\left(1-\lambda-\frac{1}{2}\mu+\frac{1}{2}\nu\right) \Gamma\left(\frac{1}{2}-\lambda-\frac{1}{2}\mu-\frac{1}{2}\nu\right)}{\Gamma\left(1-\frac{1}{2}\mu+\frac{1}{2}\nu\right) \Gamma\left(\frac{1}{2}-\frac{1}{2}\nu-\frac{1}{2}\mu\right) \Gamma(1-\lambda-\mu)} \\
&\quad\quad \times\, 2^{\mu-1} a^{\mu-\nu-1}\; {}_2F_1\left(\frac{1-\mu+\nu}{2}, 1-\lambda-\frac{\mu-\nu}{2}; 1-\lambda-\mu; 1-\frac{1}{a^2}\right) \\
&\quad \left[\operatorname{Re} a>0,\quad \operatorname{Re}\lambda>0,\quad \operatorname{Re}(\nu-\mu-2\lambda)>-2,\quad \operatorname{Re}(2\lambda+\mu+\nu)<1\right]
\end{aligned}$$

ET II 325(25)

3. $$\begin{aligned}
&\int_1^\infty \left(x^2-1\right)^{\lambda-1} \left(a^2x^2-1\right)^{-\frac{1}{2}\mu} Q_\nu^\mu(ax)\, dx = \frac{\Gamma\left(\frac{\mu+\nu+1}{2}\right) \Gamma(\lambda) \Gamma\left(1-\lambda+\frac{\mu+\nu}{2}\right) 2^{\mu-2} e^{\mu\pi i} a^{-\mu-\nu-1}}{\Gamma\left(\nu+\frac{3}{2}\right)} \\
&\quad\quad \times\, {}_2F_1\left(\frac{\mu+\nu+1}{2}, 1-\lambda+\frac{\mu+\nu}{2}; \nu+\frac{3}{2}; a^{-2}\right) \\
&\quad \left[|\arg(a-1)|<\pi,\quad \operatorname{Re}\lambda>0,\quad \operatorname{Re}(2\lambda-\mu-\nu)<2\right]
\end{aligned}$$

ET II 325(27)

**7.137**

1. $$\begin{aligned}
&\int_1^\infty x^{-\frac{1}{2}\mu-\frac{1}{2}} (x-1)^{-\mu-\frac{1}{2}} (1+ax)^{\frac{1}{2}\mu} Q_\nu^\mu(1+2ax)\, dx \\
&\quad = \pi^{-1/2} e^{-\mu\pi i} \Gamma\left(\frac{1}{2}-\mu\right) a^{\frac{1}{2}\mu} \left\{Q_\nu^\mu\left[(1+a)^{1/2}\right]\right\}^2 \\
&\quad \left[|\arg a|<\pi,\quad \operatorname{Re}\mu<\frac{1}{2},\quad \operatorname{Re}(\mu+\nu)>-1\right]
\end{aligned}$$

ET II 325(28)

2. $$\begin{aligned}
&\int_1^\infty x^{-\frac{1}{2}\mu-\frac{1}{2}} (x-1)^{-\mu-\frac{3}{2}} (1+ax)^{\frac{1}{2}\mu} Q_\nu^\mu(1+2ax)\, dx \\
&\quad = -\pi^{-1/2} e^{-\mu\pi i}\, \Gamma\left(-\mu-\frac{1}{2}\right) a^{\frac{1}{2}\mu+\frac{1}{2}} \left(1+a^2\right)^{-1/2} Q_\nu^{\mu+1}\left[(1+a)^{1/2}\right] Q_\nu^\mu\left[(1+a)^{1/2}\right] \\
&\quad \left[|\arg a|<\pi,\quad \operatorname{Re}\mu<-\frac{1}{2},\quad \operatorname{Re}(\mu+\nu+2)>0\right]
\end{aligned}$$

ET II 326(29)
