# Generalized elliptic integrals
**635** ... **6.165**

**6.17**$^{10}$ **Generalized elliptic integrals**

1. Set

$$\Omega_j(k) \equiv \int_0^{\pi} \left[1 - k^2 \cos\phi\right]^{-(j+\frac{1}{2})} d\phi,$$

$$\alpha_m(j) = \frac{\pi}{(64)^m} \frac{j!}{(2j)!} \frac{(4m+2j)!}{(2m+j)!} \left(\frac{1}{m!}\right)^2, \qquad \lambda = \frac{\pi}{2} \sqrt{\frac{(2j+1)k^2}{1-k^2}},$$

then

$$\begin{aligned}
\Omega_j(k) = \sum_{m=0}^{\infty} \alpha_m(j) k^{4m} = \sqrt{\frac{\pi}{(2j+1)k^2}} (1-k^2)^{-j} &\left[ \operatorname{erf}\lambda + \frac{1}{2}(2j+1)^{-1} \left(1 + \frac{1}{2k^2}\right) \right. \\
&\times \left\{ \operatorname{erf}\lambda - \left(\frac{2}{\sqrt{\pi}}\right) \left(\lambda e^{-\lambda^2}\right) \left(1 + \frac{2}{3}\lambda^2\right) \right\} - \frac{1}{12}(2j+1)^{-2} \left(16 + \frac{13}{k^2} + \frac{1}{k^4}\right) \\
&\left. \times \left\{ \operatorname{erf}\lambda - \left(\frac{2}{\sqrt{\pi}}\right) \left(\lambda e^{-\lambda^2}\right) \left(1 + \frac{2}{3}\lambda^2 + \frac{4}{15}\lambda^4\right) \right\} + \ldots \right]
\end{aligned}$$

while for large $\lambda$

$$\begin{aligned}
\lim_{j\to\infty} \Omega_j(k) = \sqrt{\frac{\pi}{(2j+1)} k^2} (1-k^2)^{-j} \\
\times \left[ 1 + \frac{1}{2}(2j+1)^{-1} \left\{ 1 + \frac{1}{2k^2} \right\} - \frac{4}{3}(2j+1)^{-2} \left\{ 1 + \frac{13}{16k^2} + \frac{1}{16k^4} \right\} + \ldots \right]
\end{aligned}$$

2. Set

$$R_\mu(k, \alpha, \delta) = \int_0^{\pi} \frac{\cos^{2\alpha-1}(\theta/2) \sin^{2\delta-2\alpha-1}(\theta/2)}{[1-k^2\cos\theta]^{\mu+\frac{1}{2}}} d\theta,$$

$$0 < k < 1, \quad \operatorname{Re}\delta > \operatorname{Re}\alpha > 0, \quad \operatorname{Re}\mu > -1/2,$$

$$M_\nu(\mu, \alpha, \delta) = \frac{(-1)^\nu 2^\nu \left(\mu+\frac{1}{2}\right)_\nu}{\nu!} \frac{\Gamma(\alpha)\Gamma(\delta-\alpha+\nu)}{\Gamma(\delta+\nu)},$$

with $(\lambda)_\nu = \Gamma(\lambda+\nu)/\Gamma(\lambda)$, and

$$W_\nu(\mu, \alpha, \delta) = \frac{2^\nu \left(\mu+\frac{1}{2}\right)_\nu}{\nu!} \frac{\Gamma(\alpha+\nu)\Gamma(\delta-\alpha)}{\Gamma(\delta+\nu)},$$

then:

- for small $k$:

$$\begin{aligned}
R_\mu(k, \alpha, \delta) = (1-k^2)^{-(\mu+\frac{1}{2})} \sum_{\nu=0}^{\infty} \left[k^2/(1-k^2)\right]^\nu M_\nu(\mu, \alpha, \delta) \\
= (1+k^2)^{-(\mu+\frac{1}{2})} \sum_{\nu=0}^{\infty} \left[k^2/(1+k^2)\right]^\nu W_\nu(\mu, \alpha, \delta),
\end{aligned}$$
