# Confluent Hypergeometric Functions
**830** ... **7.651**

2. $$\begin{aligned} \int_0^\infty x^{\rho-1} \sin\left(cx^{\frac{1}{2}}\right) e^{-\frac{1}{2}x}\, W_{k,\mu}(x)\, dx &= \frac{c\,\Gamma(1+\mu+\rho)\,\Gamma(1-\mu+\rho)}{\Gamma\left(\frac{3}{2}-k+\rho\right)} \\ &\quad\times\, {}_2F_2\left(1+\mu+\rho,\, 1-\mu+\rho;\, \frac{3}{2},\, \frac{3}{2}-k+\rho;\, -\frac{c^2}{4}\right) \\ &\quad\left[\operatorname{Re}\rho > |\operatorname{Re}\mu| - 1\right] \qquad \text{ET II 407(28)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty x^{\rho-1} \sin\left(cx^{\frac{1}{2}}\right) e^{\frac{1}{2}x}\, W_{k,\mu}(x)\, dx &= \frac{\pi^{\frac{1}{2}}}{\Gamma\left(\frac{1}{2}-k+\mu\right)\Gamma\left(\frac{1}{2}-k-\mu\right)}\, G^{22}_{23}\left(\frac{c^2}{4} \,\middle|\, \begin{matrix} \frac{1}{2}+\mu-\rho,\ \frac{1}{2}-\mu-\rho \\ \frac{1}{2},\ -k-\rho,\ 0 \end{matrix}\right) \\ &\quad\left[c>0,\quad \operatorname{Re}\rho > |\operatorname{Re}\mu| - 1,\quad \operatorname{Re}(k+\rho) < \frac{1}{2}\right] \qquad \text{ET II 407(29)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty x^{\rho-1} \cos\left(cx^{\frac{1}{2}}\right) e^{-\frac{1}{2}x}\, W_{k,\mu}(x)\, dx &= \frac{\Gamma\left(\frac{1}{2}+\mu+\rho\right)\Gamma\left(\frac{1}{2}-\mu+\rho\right)}{\Gamma(1-k+\rho)} \\ &\quad\times\, {}_2F_2\left(\frac{1}{2}+\mu+\rho,\, \frac{1}{2}-\mu+\rho;\, \frac{1}{2},\, 1-k+\rho;\, -\frac{c^2}{4}\right) \\ &\quad\left[\operatorname{Re}\rho > |\operatorname{Re}\mu| - \frac{1}{2}\right] \qquad \text{ET II 407(30)} \end{aligned}$$

5. $$\begin{aligned} \int_0^\infty x^{\rho-1} \cos\left(cx^{\frac{1}{2}}\right) e^{\frac{1}{2}x}\, W_{k,\mu}(x)\, dx &= \frac{\pi^{\frac{1}{2}}}{\Gamma\left(\frac{1}{2}-k+\mu\right)\Gamma\left(\frac{1}{2}-k-\mu\right)}\, G^{22}_{23}\left(\frac{c^2}{4} \,\middle|\, \begin{matrix} \frac{1}{2}+\mu-\rho,\ \frac{1}{2}-\mu-\rho \\ 0,\ -k-\rho,\ \frac{1}{2} \end{matrix}\right) \\ &\quad\left[c>0,\quad \operatorname{Re}\rho > |\operatorname{Re}\mu| - \frac{1}{2},\quad \operatorname{Re}(k+\rho) < \frac{1}{2}\right] \qquad \text{ET II 407(31)} \end{aligned}$$

## 7.65 Combinations of confluent hypergeometric functions and Bessel functions

**7.651**

1. $$\begin{aligned} \int_0^\infty J_\nu(xy)\, M_{-\frac{1}{2}\mu,\,\frac{1}{2}\nu}(ax)\, W_{\frac{1}{2}\mu,\,\frac{1}{2}\nu}(ax)\, dx &= a y^{-\mu-1}\, \frac{\Gamma(\nu+1)}{\Gamma\left(\frac{1}{2}-\frac{1}{2}\mu+\frac{1}{2}\nu\right)} \left[a+(a^2+y^2)^{\frac{1}{2}}\right]^\mu (a^2+y^2)^{-\frac{1}{2}} \\ &\quad\left[y>0,\quad \operatorname{Re}\nu > -1,\quad \operatorname{Re}\mu < \frac{1}{2},\quad \operatorname{Re}a > 0\right] \qquad \text{ET II 85(19)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty M_{k,\,\frac{1}{2}\nu}(-iax)\, M_{-k,\,\frac{1}{2}\nu}(-iax)\, J_\nu(xy)\, dx &= \frac{a e^{-\frac{1}{2}(\nu+1)\pi i}\,\left[\Gamma(1+\nu)\right]^2}{\Gamma\left(\frac{1}{2}+k+\frac{1}{2}\nu\right)\Gamma\left(\frac{1}{2}-k+\frac{1}{2}\nu\right)}\, y^{-1-2k} \\ &\quad\times\, (a^2-y^2)^{-\frac{1}{2}} \left\{ \left[a+(a^2-y^2)^{\frac{1}{2}}\right]^{2k} + \left[a-(a^2-y^2)^{\frac{1}{2}}\right]^{2k} \right\} \qquad [0<y<a]; \\ &= 0 \qquad [a<y<\infty] \\ &\quad\left[a>0,\quad \operatorname{Re}\nu > -1,\quad |\operatorname{Re}k| < \frac{1}{4}\right] \qquad \text{ET II 85(18)} \end{aligned}$$
