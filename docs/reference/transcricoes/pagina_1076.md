# The Whittaker functions $M_{\lambda,\mu}(z)$ and $W_{\lambda,\mu}(z)$
**1027** ... **9.237**

**9.234** Recursion formulas

1. $$W_{\lambda,\mu}(z) = \sqrt{z}\, W_{\lambda-\frac12, \mu-\frac12}(z) + \left(\frac12 + \mu - \lambda\right) W_{\lambda-1, \mu}(z)$$ WH

2.$^{11}$ $$W_{\lambda,\mu}(z) = \sqrt{z}\, W_{\lambda-\frac12, \mu+\frac12}(z) + \left(\frac12 - \mu - \lambda\right) W_{\lambda-1, \mu}(z)$$ WH

3. $$z \frac{d}{dz} W_{\lambda,\mu}(z) = \left(\lambda - \frac12 z\right) W_{\lambda,\mu}(z) - \left[\mu^2 - \left(\lambda - \frac12\right)^2\right] W_{\lambda-1, \mu}(z)$$ WH

4. $$\begin{aligned}
\left[\left(\mu + \frac{1-z}{2}\right) W_{\lambda,\mu}(z) - z \frac{d}{dz} W_{\lambda,\mu}(z)\right] \left(\mu + \frac12 + \lambda\right) \\
= \left[\left(\mu + \frac{1+z}{2}\right) W_{\lambda,\mu+1}(z) + z \frac{d}{dz} W_{\lambda,\mu+1}(z)\right] \left(\mu + \frac12 - \lambda\right)
\end{aligned}$$ MO 117

5. $$\begin{aligned}
\left(\frac32 + \lambda + \mu\right) \left(\frac12 + \lambda + \mu\right) z W_{\lambda,\mu}(z) &= z(z + 2\mu + 1) \frac{d}{dz} W_{\lambda+1,\mu+1}(z) \\
&\quad + \left[\frac12 z^2 + \left(\mu - \lambda - \frac12\right) z + 2\mu^2 + 2\mu + \frac12\right] W_{\lambda+1,\mu+1}(z)
\end{aligned}$$ MO 117

**Connections with other functions**

**9.235**

1. $$M_{0,\mu}(z) = 2^{2\mu} \Gamma(\mu + 1) \sqrt{z}\, I_\mu \left(\frac{z}{2}\right)$$ MO 125a

2. $$W_{0,\mu}(z) = \sqrt{\frac{z}{\pi}}\, K_\mu \left(\frac{z}{2}\right)$$ MO 125

**9.236**

1. $$\Phi(x) = 1 - \frac{e^{\frac{x^2}{2}}}{\sqrt{\pi x}} W_{-\frac14, \frac14}(x^2) = \frac{2x}{\sqrt{\pi}} \Phi\left(\frac12, \frac32; -x^2\right)$$ WH, MO 126

2. $$\operatorname{li}(z) = -\frac{\sqrt{z}}{\sqrt{\ln \frac12}} W_{-\frac12, 0}(-\ln z)$$ WH

3. $$\Gamma(\alpha, x) = e^{-x} \Psi(1 - \alpha, 1 - \alpha; x)$$ EH I 266(21)

4. $$\gamma(\alpha, x) = \frac{x^\alpha}{\alpha} \Phi(\alpha, \alpha + 1; -x)$$ EH I 266(22)

**9.237**

1. $$\begin{aligned}
W_{\lambda,\mu}(z) &= \frac{(-1)^{2\mu} z^\mu e^{-\frac12 z}}{\Gamma\left(\frac12 - \mu - \lambda\right) \Gamma\left(\frac12 + \mu - \lambda\right)} \\
&\quad \times \left\{ \sum_{k=0}^{\infty} \frac{\Gamma\left(\mu + k - \lambda + \frac12\right)}{k! (2\mu + k)!} z^k \left[ \Psi(k+1) + \Psi(2\mu + k + 1) - \Psi\left(\mu + k - \lambda + \frac12\right) - \ln z \right] \right. \\
&\quad + (-z)^{-2\mu} \sum_{k=0}^{2\mu - 1} \frac{\Gamma(2\mu - k) \Gamma\left(k - \mu - \lambda + \frac12\right)}{k!} (-z)^k \left. \right\} \\
&\qquad [\arg z] < \frac32 \pi; \quad 2\mu + 1 \text{ is a natural number}
\end{aligned}$$ MO 116
