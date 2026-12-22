# Confluent Hypergeometric Functions
**820** ... **7.543**

**7.543**

1. $$\begin{aligned}
\int_0^\infty x^{-2\alpha-1} F\left(\frac{1}{2}+\alpha,\ 1+\alpha;\ 1+2\alpha;\ -\frac{4\lambda^2}{x^2}\right) J_\nu(xy)\, dx &= \lambda^{-2\alpha} I_{\frac{1}{2}\nu+\alpha}(\lambda y)\, K_{\frac{1}{2}\nu-\alpha}(\lambda y)\\
\nonumber\\
\left[y>0,\quad \operatorname{Re}\lambda>0,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}\alpha>-\frac{1}{2}\right]
\end{aligned}$$ ET II 81(7)

2. $$\begin{aligned}
\int_0^\infty x^{\nu+1-4\alpha} F\left(\alpha,\ \alpha+\frac{1}{2};\ \nu+1;\ -\frac{\lambda^2}{x^2}\right) J_\nu(xy)\, dx\\
\phantom{{}=}=\frac{\Gamma(\nu)}{\Gamma(2\alpha)} 2^\nu \lambda^{1-2\alpha} y^{2\alpha-\nu-1} I_\nu\left(\frac{1}{2}\lambda y\right) K_{2\alpha-\nu-1}\left(\frac{1}{2}\lambda y\right)\\
\phantom{{}=}\left[y>0,\quad \operatorname{Re}\lambda>0,\quad \operatorname{Re}\alpha-1<\operatorname{Re}\nu<4\operatorname{Re}\alpha-\frac{3}{2}\right]
\end{aligned}$$ ET II 81(8)

**7.544** $$\begin{aligned}
\int_0^\infty x^{\nu+1}(1+x)^{-2\alpha} F\left[\alpha,\ \nu+\frac{1}{2};\ 2\nu+1;\ \frac{4x}{(1+x)^2}\right] J_\nu(xy)\, dx\\
\phantom{{}=}=\frac{\Gamma(\nu+1)\,\Gamma(\nu-\alpha+1)}{\Gamma(\alpha)} 2^{2\nu-2\alpha+1} y^{2(\alpha-\nu-1)} J_\nu(y)\\
\phantom{{}=}\left[y>0,\quad -1<\operatorname{Re}\nu<2\operatorname{Re}\alpha-\frac{3}{2}\right]
\end{aligned}$$ ET II 82(10)

## 7.6 Confluent Hypergeometric Functions

## 7.61 Combinations of confluent hypergeometric functions and powers

**7.611**

1. $$\int_0^\infty x^{-1} W_{k,\mu}(x)\, dx = \frac{\pi^{\frac{3}{2}} 2^k \sec(\mu\pi)}{\Gamma\left(\frac{3}{4}-\frac{1}{2}k+\frac{1}{2}\mu\right) \Gamma\left(\frac{3}{4}-\frac{1}{2}k-\frac{1}{2}\mu\right)}$$
$$\left[|\operatorname{Re}\mu|<\frac{1}{2}\right]$$ ET II 406(22)

2. $$\int_0^\infty x^{-1} M_{k,\mu}(x)\, W_{\lambda,\mu}(x)\, dx = \frac{\Gamma(2\mu+1)}{(k-\lambda)\, \Gamma\left(\frac{1}{2}+\mu-\lambda\right)}$$
$$\left[\operatorname{Re}\mu>-\frac{1}{2},\quad \operatorname{Re}(k-\lambda)>0\right]$$ BU 116(11), ET II 409(39)

3. $$\begin{aligned}
\int_0^\infty x^{-1} W_{k,\mu}(x)\, W_{\lambda,\mu}(x)\, dx\\
\phantom{{}=}=\frac{1}{(k-\lambda)\sin(2\mu\pi)}\left[ \frac{1}{\Gamma\left(\frac{1}{2}-k+\mu\right) \Gamma\left(\frac{1}{2}-\lambda-\mu\right)} - \frac{1}{\Gamma\left(\frac{1}{2}-k-\mu\right) \Gamma\left(\frac{1}{2}-\lambda+\mu\right)} \right]\\
\phantom{{}=}\left[|\operatorname{Re}\mu|<\frac{1}{2}\right]
\end{aligned}$$ BU 116(12), ET II 409(40)

4. $$\int_0^\infty \left\{W_{\kappa,\mu}(z)\right\}^2 \frac{dz}{z} = \frac{\pi}{\sin 2\pi\mu}\, \frac{\psi\left(\frac{1}{2}+\mu-\kappa\right) - \psi\left(\frac{1}{2}-\mu-\kappa\right)}{\Gamma\left(\frac{1}{2}+\mu-\kappa\right) \Gamma\left(\frac{1}{2}-\mu-\kappa\right)}$$
$$\left[|\operatorname{Re}\mu|<\frac{1}{2}\right]$$ BU 117(12a)

5. $$\int_0^\infty \frac{1}{z} \left[W_{\kappa,0}(z)\right]^2 dz = \frac{\psi'\left(\frac{1}{2}-\kappa\right)}{\left[\Gamma\left(\frac{1}{2}-\kappa\right)\right]^2}$$ BU 117(12b)
