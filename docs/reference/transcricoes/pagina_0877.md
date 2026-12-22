# Confluent Hypergeometric Functions
**828** ... **7.628**

9. $$\begin{aligned} \int_0^\infty e^{-\frac{1}{2}x} x^{n+\mu+\frac{1}{2}}\, M_{\kappa,\mu}(x)\, \frac{dx}{x+a} &= (-1)^{n+1} a^{n+\mu+\frac{1}{2}} e^{\frac{1}{2}a}\, \Gamma(1+2\mu)\, \Gamma\left(\frac{1}{2}-\mu+\kappa\right) W_{-\kappa,\mu}(a) \\ \left[n=0,1,2,\ldots,\quad \operatorname{Re}\left(\mu+1+\frac{n}{2}\right)>0,\quad \operatorname{Re}\left(\kappa-\mu-\frac{1}{2}\right)<n,\quad |\arg a|<\pi\right] \end{aligned}$$ BU 127(10a)a

**7.628**

1. $$\begin{aligned} \int_0^\infty e^{-st} e^{-t^2} t^{2c-2}\, {}_1F_1\left(a;c;t^2\right) dt &= 2^{1-2c}\, \Gamma(2c-1)\, \Psi\left(c-\frac{1}{2},\, a+\frac{1}{2};\, \frac{1}{4}s^2\right) \\ &\quad \left[\operatorname{Re} c>\frac{1}{2},\quad \operatorname{Re} s>0\right] \end{aligned}$$ EH I 270(11)

2. $$\begin{aligned} \int_0^\infty t^{2\nu-1} e^{-\frac{1}{2a}t^2} e^{-st}\, M_{-3\nu,\nu}\left(\frac{t^2}{a}\right) dt &= \frac{1}{2\sqrt{\pi}}\, \Gamma(4\nu+1)\, a^{-\nu} s^{-4\nu} e^{as^2/8}\, K_{2\nu}\left(\frac{as^2}{8}\right) \\ &\quad \left[\operatorname{Re} a>0,\quad \operatorname{Re} \nu>-\frac{1}{4},\quad \operatorname{Re} s>0\right] \end{aligned}$$ ET I 215(12)

3. $$\begin{aligned} \int_0^\infty t^{2\mu-1} e^{-\frac{1}{2a}t^2} e^{-st}\, M_{\lambda,\mu}\left(\frac{t^2}{a}\right) dt &= 2^{-3\mu-\lambda}\, \Gamma(4\mu+1)\, a^{\frac{1}{2}(\lambda+\mu-1)} s^{\lambda-\mu-1} e^{\frac{as^2}{8}}\, W_{-\frac{1}{2}(\lambda+3\mu),\, \frac{1}{2}(\lambda-\mu)}\left(\frac{as^2}{4}\right) \\ &\quad \left[\operatorname{Re} a>0,\quad \operatorname{Re} \mu>-\frac{1}{4},\quad \operatorname{Re} s>0\right] \end{aligned}$$ ET I 215(13)

**7.629**

1.$^{8}$ $$\begin{aligned} \int_0^\infty t^k \exp\left(\frac{a}{2t}\right) e^{-st}\, W_{k,\mu}\left(\frac{a}{t}\right) dt &= 2^{1-2k} \sqrt{a}\, s^{-k-\frac{1}{2}}\, S_{2k,2\mu}\left(2\sqrt{a}s\right) \\ &\quad \left[|\arg a|<\pi,\quad \operatorname{Re}(k\pm\mu)>-\frac{1}{2},\quad \operatorname{Re} s>0\right] \end{aligned}$$ ET I 217(21)

2. $$\begin{aligned} \int_0^\infty t^{-k} \exp\left(-\frac{a}{2t}\right) e^{-st}\, W_{k,\mu}\left(\frac{a}{t}\right) dt &= 2\sqrt{a}\, s^{k-\frac{1}{2}}\, K_{2\mu}\left(2\sqrt{a}s\right) \\ &\quad \left[\operatorname{Re} a>0,\quad \operatorname{Re} s>0\right] \end{aligned}$$ ET I 217(22)

**7.631**

1. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[\frac{1}{2}\left(\alpha^{-1}x - \beta x^{-1}\right)\right] W_{k,\mu}\left(\alpha^{-1}x\right) W_{\lambda,\nu}\left(\beta x^{-1}\right) dx &= \beta^\rho \left[\Gamma\left(\frac{1}{2}-k+\mu\right) \Gamma\left(\frac{1}{2}-k-\mu\right)\right]^{-1} \\ &\quad \times\, G_{24}^{41}\left(\frac{\beta}{\alpha} \left| \begin{matrix} 1+k, & 1-\lambda-\rho \\ \frac{1}{2}+\mu, & \frac{1}{2}-\mu, & \frac{1}{2}+\nu-\rho, & \frac{1}{2}-\nu-\rho \end{matrix} \right.\right) \\ &\quad \left[|\arg \alpha|<\frac{3}{2}\pi,\quad \operatorname{Re} \beta>0,\quad \operatorname{Re}(k+\rho)<-|\operatorname{Re} \nu|-\frac{1}{2}\right] \end{aligned}$$ ET II 412(55)

2. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[\frac{1}{2}\left(\alpha^{-1}x - \beta x^{-1}\right)\right] W_{k,\mu}\left(\alpha^{-1}x\right) W_{\lambda,\nu}\left(\beta x^{-1}\right) dx &= \beta^\rho \left[\Gamma\left(\frac{1}{2}-k+\mu\right) \Gamma\left(\frac{1}{2}-k-\mu\right) \Gamma\left(\frac{1}{2}-\lambda+\nu\right) \Gamma\left(\frac{1}{2}-\lambda-\nu\right)\right]^{-1} \\ &\quad \times\, G_{24}^{42}\left(\frac{\beta}{\alpha} \left| \begin{matrix} 1+k, & 1+\lambda-\rho \\ \frac{1}{2}+\mu, & \frac{1}{2}-\mu, & \frac{1}{2}+\nu-\rho, & \frac{1}{2}-\nu-\rho \end{matrix} \right.\right) \\ &\quad \left[|\arg \alpha|<\frac{3}{2}\pi,\quad |\arg \beta|<\frac{3}{2}\pi,\quad \operatorname{Re}(\lambda-\rho)<\frac{1}{2}-|\operatorname{Re} \mu|,\quad \operatorname{Re}(k+\rho)<\frac{1}{2}-|\operatorname{Re} \nu|\right] \end{aligned}$$ ET II 412(57)
