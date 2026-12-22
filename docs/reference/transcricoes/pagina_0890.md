# Parabolic cylinder functions
**841** ... **7.711**

**A combination of hypergeometric and confluent hypergeometric functions**

**7.684** $$\int_0^\infty x^{\rho-1} e^{-\frac{1}{2}x}\; M_{\gamma+\rho,\,\beta+\rho+\frac{1}{2}}(x)\; {}_2F_1\left(\alpha,\beta;\gamma;-\frac{\lambda}{x}\right)\, dx$$
$$\begin{aligned} &= \frac{\Gamma(\alpha+\beta+2\rho)\,\Gamma(2\beta+2\rho)\,\Gamma(\gamma)}{\Gamma(\beta)\,\Gamma(\beta+\gamma+2\rho)}\; \lambda^{\frac{1}{2}\beta+\rho-\frac{1}{2}} e^{\frac{1}{2}\lambda}\; W_{k,\mu}(\lambda); \\ k &= \tfrac{1}{2}-\alpha-\tfrac{1}{2}\beta-\rho, \qquad \mu = \tfrac{1}{2}\beta+\rho \\ [|\arg\lambda| < \pi,\quad \operatorname{Re}(\beta+\rho) > 0,\quad \operatorname{Re}(\alpha+\beta+2\rho) > 0,\quad \operatorname{Re}\gamma > 0] \end{aligned}$$
ET II 405(19)

**7.69 Integration of confluent hypergeometric functions with respect to the index**

**7.691** $$\int_{-\infty}^{\infty} \operatorname{sech}(\pi x)\; W_{ix,0}(\alpha)\; W_{-ix,0}(\beta)\, dx = 2\frac{(\alpha\beta)^{1/2}}{\alpha+\beta} \exp\left[-\frac{1}{2}(\alpha+\beta)\right]$$ ET II 414(61)

**7.692** $$\int_{-i\infty}^{i\infty} \Gamma(-a)\,\Gamma(c-a)\,\Psi(a,c;x)\,\Psi(c-a,c;y)\, da = 2\pi i\,\Gamma(c)\,\Psi(c,2c;x+y)$$ EH I 285(15)

**7.693**

1. $$\begin{aligned} \int_{-\infty}^{\infty} \Gamma(ix)\,\Gamma(2k+ix)\; W_{k+ix,\,k-\frac{1}{2}}(\alpha)\; W_{-k-ix,\,k-\frac{1}{2}}(\beta)\, dx \\ &= 2\pi^{1/2}\,\Gamma(2k)\,(\alpha\beta)^k\,(\alpha+\beta)^{\frac{1}{2}-2k}\; K_{2k-\frac{1}{2}}\left(\frac{\alpha+\beta}{2}\right) \end{aligned}$$ ET II 414(62)

2. $$\begin{aligned} \int_{-i\infty}^{i\infty} \Gamma\left(\tfrac{1}{2}+\nu+\mu+x\right)\Gamma\left(\tfrac{1}{2}+\nu+\mu-x\right)\Gamma\left(\tfrac{1}{2}+\nu-\mu+x\right)\Gamma\left(\tfrac{1}{2}+\nu-\mu-x\right) \\ &\quad \times\; M_{\mu+ix,\,\nu}(\alpha)\; M_{\mu-ix,\,\nu}(\beta)\, dx \\ &= \frac{2\pi(\alpha\beta)^{\nu+\frac{1}{2}}\,[\Gamma(2\nu+1)]^2\,\Gamma(2\nu+2\mu+1)\,\Gamma(2\nu-2\mu+1)}{(\alpha+\beta)^{2\nu+1}\,\Gamma(4\nu+2)}\; M_{2\mu,\,2\nu+\frac{1}{2}}(\alpha+\beta) \\ &\quad \left[\operatorname{Re}\nu > |\operatorname{Re}\mu| - \tfrac{1}{2}\right] \end{aligned}$$ ET II 413(59)

**7.694**$^{11}$ $$\begin{aligned} \int_{-\infty}^{\infty} e^{-2\rho x i}\; \Gamma\left(\tfrac{1}{2}+\nu+ix\right)\Gamma\left(\tfrac{1}{2}+\nu-ix\right)\; M_{ix,\,\nu}(\alpha)\; M_{ix,\,\nu}(\beta)\, dx \\ &= \pi\sqrt{\alpha\beta}\,[\Gamma(2\nu+1)]^2 \operatorname{sech}\rho\, \exp\left[-\tfrac{1}{2}(\alpha+\beta)\tanh\rho\right] J_{2\nu}\left(\sqrt{\alpha\beta}\operatorname{sech}\rho\right) \\ &\quad \left[|\operatorname{Im}\rho| < \tfrac{1}{2}\pi,\quad \operatorname{Re}\nu > -\tfrac{1}{2}\right] \end{aligned}$$

**7.7 Parabolic Cylinder Functions**

**7.71 Parabolic cylinder functions**

**7.711**

1. $$\begin{aligned} \int_{-\infty}^{\infty} D_n(x)\, D_m(x)\, dx &= 0 \qquad [m \neq n] \\ &= n!\,(2\pi)^{1/2} \qquad [m = n] \end{aligned}$$

WH
