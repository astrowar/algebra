# Associated Legendre Functions
**788** ... **7.193**

2. $$\begin{aligned}
&\int_1^\infty x^{1/2}\left(x^2-1\right)^{-\beta/2} P_\nu^\beta(x)\, S_{\mu,1/2}(ax)\, dx\\
&\quad\ = \frac{2^{-3/2+\beta-\mu} a^{\beta-1}\, \Gamma\left(\frac{\beta-\mu+\nu}{2}+\frac14\right) \Gamma\left(\frac{\beta-\mu-\nu}{2}-\frac14\right)}{\pi^{1/2}\, \Gamma\left(\frac12-\mu\right)}\, S_{\mu-\beta+1,\,\nu+1/2}(a)\\
&\quad\ \left[\operatorname{Re}\beta<1,\quad a>0,\quad \operatorname{Re}(\mu+\nu-\beta)<-\frac12,\quad \operatorname{Re}(\mu-\nu-\beta)<\frac12\right]\quad \text{ET II 387(25)a}
\end{aligned}$$

**7.193**

1. $$\begin{aligned}
&\int_1^\infty x^{-\nu}\left(x^2-1\right)^{1/4-\nu/2} P_{\mu/2-\nu/2}^{\nu-1/2}\left(2x^{-2}-1\right) S_{\mu,\nu}(ax)\, dx\\
&\quad\ = \frac{2^{\mu-\nu} a^{\nu-2} \pi^{1/2}\, \Gamma\left(\frac{3\nu-\mu-1}{2}\right)}{\Gamma\left(\frac{1+\nu-\mu}{2}\right)}\, W_{\rho,\sigma}\left(a e^{i\pi/2}\right) W_{\rho,\sigma}\left(a e^{-i\pi/2}\right)\\
&\quad\ \rho=\tfrac12(\mu+1-\nu),\quad \sigma=\nu-\tfrac12,\quad \left[\operatorname{Re}(\mu-\nu)<0,\quad a>0,\quad \operatorname{Re}\nu<\frac32,\quad \operatorname{Re}(3\nu-\mu)>1\right]
\end{aligned}$$
ET II 387(27)a

2. $$\begin{aligned}
&\int_1^\infty x\left(x^2-1\right)^{-\nu/2} P_\lambda^\nu\left(2x^2-1\right) S_{\mu,\nu}(ax)\, dx\\
&\quad\ = \frac{a^{\nu-1}\, \Gamma\left(\frac{\nu-\mu+1}{2}+\lambda\right) \Gamma\left(\frac{\nu-\mu-1}{2}-\lambda\right)}{2\, \Gamma\left(\frac{1-\mu-\nu}{2}\right) \Gamma\left(\frac{1-\mu+\nu}{2}\right)}\, S_{\mu-\nu+1,\,2\lambda+1}(a)\\
&\quad\ \left[\operatorname{Re}\nu<1,\quad a>0,\quad \operatorname{Re}(\mu-\nu+\lambda)<-1,\quad \operatorname{Re}(\mu-\nu+\lambda)<0\right]\quad \text{ET II 387(26)a}
\end{aligned}$$

**7.21 Integration of associated Legendre functions with respect to the order**

**7.211**

1. $$\int_0^\infty P_{-x-\frac12}(\cos\theta)\, dx = \frac12 \operatorname{cosec}\left(\frac12\theta\right) \qquad [0<\theta<\pi] \qquad \text{ET II 329(19)}$$

2. $$\int_{-\infty}^\infty P_x(\cos\theta)\, dx = \operatorname{cosec}\left(\frac12\theta\right) \qquad [0<\theta<\pi] \qquad \text{ET II 329(20)}$$

**7.212** $$\int_0^\infty x^{-1}\tanh(\pi x)\, P_{-\frac12+ix}(\cosh a)\, dx = 2 e^{-\frac12 a} \boldsymbol{K}\left(e^{-a}\right)$$
$$[a>0] \qquad \text{ET II 330(22)}$$

**7.213** $$\int_0^\infty \frac{x\tanh(\pi x)}{a^2+x^2}\, P_{-\frac12+ix}(\cosh b)\, dx = Q_{a-\frac12}(\cosh b) \qquad [\operatorname{Re} a>0] \qquad \text{ET II 387(23)}$$

**7.214** $$\int_0^\infty \sinh(\pi x)\cos(ax)\, P_{-\frac12+ix}(b)\, dx = \frac{1}{\sqrt{2\left(b+\cosh a\right)}}$$
$$[a>0,\quad |b|<1] \qquad \text{ET I 42(27)}$$

**7.215** $$\begin{aligned}
&\int_0^\infty \cos(bx)\, P_{-\frac12+ix}^\mu(\cosh a)\, dx = 0 \qquad [0<a<b]\\
&\quad\ = \frac{\sqrt{\frac{\pi}{2}}\, (\sinh a)^\mu}{\Gamma\left(\frac12-\mu\right)\, (\cosh a-\cosh b)^{\mu+\frac12}} \qquad [0<b<a]
\end{aligned}$$
ET II 330(21)
