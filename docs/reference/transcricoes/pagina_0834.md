# Associated Legendre and Bessel functions
**785** ... **7.187**

7. $$\int_0^\infty x^{-\nu} (x^2+a^2)^{\frac{1}{4}-\frac{1}{2}\nu} Q_{-\frac{1}{2}}^{\frac{1}{2}-\nu} (1+2a^2x^{-2}) K_\nu(xy)\, dx$$
$$= i e^{-i\pi\nu} \pi^{3/2} 2^{-\nu-3} a^{\frac{1}{2}-\nu} y^{\nu-1} [\Gamma(1-\nu)]^2 \times \left\{ \left[ J_{\nu-\frac{1}{2}} \left( \frac{ay}{2} \right) \right]^2 + \left[ Y_{\nu-\frac{1}{2}} \left( \frac{ay}{2} \right) \right]^2 \right\}$$
$$[\operatorname{Re} a > 0, \quad \operatorname{Re} y > 0, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 136(12)}$$

**7.185** $$\int_0^\infty x^{1/2} Q_{\nu-\frac{1}{2}} \left[ (a^2+x^2) x^{-1} \right] J_\nu(xy)\, dx = 2^{-1/2} \pi y^{-1} \exp\left[ -\left(a^2-\frac{1}{4}\right)^{1/2} y \right] J_\nu\left( \tfrac{1}{2} y \right)$$
$$[\operatorname{Re} \nu > -\tfrac{1}{2}, \quad y > 0] \quad \text{ET II 46(10)}$$

**7.186** $$\int_0^\infty x (1+x^2)^{-\nu-1} P_\nu\left( \frac{1-x^2}{1+x^2} \right) J_0(xy)\, dx = y^{2\nu} [2^\nu \Gamma(\nu+1)]^{-2} K_0(y)$$
$$[\operatorname{Re} \nu > 0] \quad \text{ET II 13(10)}$$

**7.187**
1. $$\int_0^\infty x P_\mu^\nu\left( \sqrt{1+x^2} \right) K_\nu(xy)\, dx = y^{-3/2} S_{\nu+\frac{1}{2},\mu+\frac{1}{2}}(y)$$
$$[\operatorname{Re} \nu < 1, \quad \operatorname{Re} y > 0] \quad \text{ET II 137(14)}$$

2. $$\int_0^\infty x \left[ P_{\lambda-\frac{1}{2}}\left( \sqrt{1+a^2x^2} \right) \right]^2 J_0(xy)\, dx = 2\pi^{-2} y^{-1} a^{-1} \cos(\lambda\pi) \left[ K_\lambda\left( \frac{y}{2a} \right) \right]^2$$
$$[\operatorname{Re} a > 0, \quad |\operatorname{Re} \lambda| < \tfrac{1}{4}, \quad y > 0] \quad \text{ET II 13(11)}$$

3. $$\int_0^\infty x (1+x^2)^{-1/2} P_\mu^\nu\left( \sqrt{1+x^2} \right) K_\nu(xy)\, dx = y^{-1/2} S_{\nu-\frac{1}{2},\mu+\frac{1}{2}}(y)$$
$$[\operatorname{Re} \nu < 1, \quad \operatorname{Re} y > 0] \quad \text{ET II 137(15)}$$

4. $$\int_0^\infty x P_\mu^{-\frac{1}{2}\nu}\left( \sqrt{1+a^2x^2} \right) Q_\mu^{-\frac{1}{2}\nu}\left( \sqrt{1+a^2x^2} \right) J_\nu(xy)\, dx$$
$$= \frac{y^{-1} e^{-\frac{1}{2}\nu\pi i} \Gamma\left( 1+\mu+\frac{1}{2}\nu \right)}{a \Gamma\left( 1+\mu-\frac{1}{2}\nu \right)} I_{\mu+\frac{1}{2}}\left( \frac{y}{2a} \right) K_{\mu+\frac{1}{2}}\left( \frac{y}{2a} \right)$$
$$[\operatorname{Re} a > 0, \quad y > 0, \quad \operatorname{Re} \mu > -\tfrac{3}{4}, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 47(16)}$$

5. $$\int_0^\infty x P_{\sigma-\frac{1}{2}}^\mu\left( \sqrt{1+a^2x^2} \right) Q_{\sigma-\frac{1}{2}}^\mu\left( \sqrt{1+a^2x^2} \right) J_0(xy)\, dx$$
$$= y^{-2} e^{\mu\pi i} \frac{\Gamma\left( \frac{1}{2}+\sigma-\mu \right)}{\Gamma(1+2\sigma)} W_{\mu,\sigma}\left( \frac{y}{a} \right) M_{-\mu,\sigma}\left( \frac{y}{a} \right)$$
$$[\operatorname{Re} a > 0, \quad y > 0, \quad \operatorname{Re} \sigma > -\tfrac{1}{4}, \quad \operatorname{Re} \mu < 1] \quad \text{ET II 14(15)}$$

6. $$\int_0^\infty x P_{\sigma-\frac{1}{2}}^\mu\left( \sqrt{1+a^2x^2} \right) P_{\sigma-\frac{1}{2}}^{-\mu}\left( \sqrt{1+a^2x^2} \right) J_0(xy)\, dx$$
$$= 2\pi^{-1} y^{-2} \cos(\sigma\pi) W_{\mu,\sigma}\left( \frac{y}{a} \right) W_{-\mu,\sigma}\left( \frac{y}{a} \right)$$
$$[\operatorname{Re} a > 0, \quad y > 0, \quad |\operatorname{Re} \sigma| < \tfrac{1}{4}] \quad \text{ET II 14(14)}$$

7. $$\int_0^\infty x \left\{ P_{\sigma-\frac{1}{2}}^\mu\left( \sqrt{1+a^2x^2} \right) \right\}^2 J_0(xy)\, dx = -i\pi^{-1} y^{-2} W_{\mu,\sigma}\left( \frac{y}{a} \right) \left[ W_{\mu,\sigma}\left( e^{\pi i} \frac{y}{a} \right) - W_{\mu,\sigma}\left( e^{-\pi i} \frac{y}{a} \right) \right]$$
$$[\operatorname{Re} a > 0, \quad y > 0, \quad |\operatorname{Re} \sigma| < \tfrac{1}{4}, \quad \operatorname{Re} \mu < 1] \quad \text{ET II 14(13)}$$
