# Confluent hypergeometric functions, Bessel functions, and powers
**831** ... **7.661**

**7.652** $$\begin{aligned} \int_0^\infty M_{-\mu,\frac{1}{2}\nu}\left\{a\left[(b^2+x^2)^{\frac{1}{2}}-b\right]\right\} W_{\mu,\frac{1}{2}\nu}\left\{a\left[(b^2+x^2)^{\frac{1}{2}}+b\right]\right\} J_\nu(xy)\,dx \\ = \frac{a y^{-2\mu-1}\,\Gamma(1+\nu)\left[(a^2+y^2)^{\frac{1}{2}}+a\right]^{2\mu}}{\Gamma\left(\frac{1}{2}+\frac{1}{2}\nu-\mu\right)(A^2+Y^2)^{\frac{1}{2}}}\exp\left[-b\left(a^2+y^2\right)^{\frac{1}{2}}\right] \end{aligned}$$
$$[y>0,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}\mu<\tfrac{1}{4},\quad \operatorname{Re}a>0,\quad \operatorname{Re}b>0]\quad \text{ET II 87(29)}$$

**7.66 Combinations of confluent hypergeometric functions, Bessel functions, and powers**

**7.661**

1. $$\begin{aligned} \int_0^\infty x^{-1}\,W_{k,\mu}(ax)\,M_{-k,\mu}(ax)\,J_0(xy)\,dx \\ = e^{-ik\pi}\,\frac{\Gamma(1+2\mu)}{\Gamma\left(\frac{1}{2}+\mu+k\right)}\,P_{\mu-\frac{1}{2}}^{k}\left[\left(1+\frac{y^2}{a^2}\right)^{\frac{1}{2}}\right] Q_{\mu-\frac{1}{2}}^{k}\left[\left(1+\frac{y^2}{a^2}\right)^{\frac{1}{2}}\right] \end{aligned}$$
$$[y>0,\quad \operatorname{Re}a>0,\quad \operatorname{Re}\mu>-\tfrac{1}{2},\quad \operatorname{Re}k<\tfrac{3}{4}]\quad \text{ET II 18(44)}$$

2. $$\int_0^\infty x^{-1}\,W_{k,\mu}(ax)\,W_{-k,\mu}(ax)\,J_0(xy)\,dx = \frac{1}{2}\pi\cos(\mu\pi)\,P_{\mu-\frac{1}{2}}^{k}\left[\left(1+\frac{y^2}{a^2}\right)^{\frac{1}{2}}\right] P_{\mu-\frac{1}{2}}^{-k}\left[\left(1+\frac{y^2}{a^2}\right)^{\frac{1}{2}}\right]$$
$$[y>0,\quad \operatorname{Re}a>0,\quad |\operatorname{Re}\mu|<\tfrac{1}{2}]\quad \text{ET II 18(45)}$$

3. $$\begin{aligned} \int_0^\infty x^{2\mu-\nu}\,W_{k,\mu}(ax)\,M_{-k,\mu}(ax)\,J_\nu(xy)\,dx \\ = 2^{2\mu-\nu+2k}a^{2k}y^{\nu-2\mu-2k-1}\,\frac{\Gamma(2\mu+1)}{\Gamma\left(\nu-k-\mu+\frac{1}{2}\right)} \\ \times\ {}_3F_2\left(\frac{1}{2}-k,\,1-k,\,\frac{1}{2}-k+\mu;\ 1-2k,\,\frac{1}{2}-k-\mu+\nu;\ -\frac{y^2}{a^2}\right) \end{aligned}$$
$$[y>0,\quad \operatorname{Re}\mu>-\tfrac{1}{2},\quad \operatorname{Re}a>0,\quad \operatorname{Re}(2\mu+2k-\nu)<\tfrac{1}{2}]\quad \text{ET II 85(20)}$$

4. $$\begin{aligned} \int_0^\infty x^{2\rho-\nu}\,W_{k,\mu}(iax)\,W_{k,\mu}(-iax)\,J_\nu(xy)\,dx \\ = 2^{2\rho-\nu}y^{\nu-2\rho-1}\pi^{-\frac{1}{2}}\left[\Gamma\left(\frac{1}{2}-k+\mu\right)\Gamma\left(\frac{1}{2}-k-\mu\right)\right]^{-1} G_{44}^{24}\left(\frac{y^2}{a^2}\;\middle|\; \begin{array}{l} \frac{1}{2},0,\frac{1}{2}-\mu,\frac{1}{2}+\mu \\ \rho+\frac{1}{2},-k,k,\rho-\nu+\frac{1}{2} \end{array}\right) \end{aligned}$$
$$[y>0,\quad \operatorname{Re}a>0,\quad \operatorname{Re}\rho>|\operatorname{Re}\mu|-1,\quad \operatorname{Re}(2\rho+2k-\nu)<\tfrac{1}{2}]\quad \text{ET II 86(23)a}$$

5. $$\begin{aligned} \int_0^\infty x^{2\rho-\nu}\,W_{k,\mu}(ax)\,M_{-k,\mu}(ax)\,J_\nu(xy)\,dx \\ = \frac{2^{2\rho-\nu}\,\Gamma(2\mu+1)}{\pi^{\frac{1}{2}}\,\Gamma\left(\frac{1}{2}-k+\mu\right)}\,y^{\nu-2\rho-1}\, G_{44}^{23}\left(\frac{y^2}{a^2}\;\middle|\; \begin{array}{l} \frac{1}{2},0,\frac{1}{2}-\mu,\frac{1}{2}+\mu \\ \rho+\frac{1}{2},-k,k,\rho-\nu+\frac{1}{2} \end{array}\right) \end{aligned}$$
$$[y>0,\quad \operatorname{Re}a>0,\quad \operatorname{Re}\rho>-1,\quad \operatorname{Re}(\rho+\mu)>-1,\quad \operatorname{Re}(2e+2k+\nu)<\tfrac{1}{2}]\quad \text{ET II 86(21)a}$$
