# Hypergeometric Functions
**812** ... **7.422**

3. $$\int_0^\infty x^{2n+\nu+1} e^{-\frac{1}{2}x^2} L_n^{\nu+n}\left(\frac{1}{2}x^2\right) J_\nu(xy)\, dx = y^{2n+\nu} e^{-\frac{1}{2}y^2} L_n^{\nu+n}\left(\frac{1}{2}y^2\right)$$
$$[y>0,\quad \operatorname{Re}\nu>-1]$$ MO 183

4. $$\int_0^\infty x^{\nu+1} e^{-\beta x^2} L_n^\nu\left(\alpha x^2\right) J_\nu(xy)\, dx = 2^{-\nu-1}\beta^{-\nu-n-1}(\beta-\alpha)^n y^\nu e^{-\frac{y^2}{4\beta}} L_n^\nu\left[\frac{\alpha y^2}{4\beta(\alpha-\beta)}\right]$$
ET II 43(5)

5. $$\int_0^\infty e^{-\frac{1}{2q}x^2} x^{\nu+1} L_n^\nu\left[\frac{x^2}{2q(1-q)}\right] J_\nu(xy)\, dx = \frac{q^{n+\nu+1}}{(q-1)^n} e^{-\frac{qy^2}{2}} y^\nu L_n^\nu\left(\frac{y^2}{2}\right)$$
$$[\nu>0]$$ MO 183

6.* $$\int_0^\infty x^{\nu+1} e^{-x^2} L_n^\nu\left(x^2\right) J_\nu(xy)\, dx = \frac{1}{2n!}\left(\frac{y}{2}\right)^{2n+\nu} e^{-\frac{1}{4}y^2}$$

**7.422**

1. $$\begin{aligned} \int_0^\infty x^{\nu+1} e^{-\beta x^2} \left[L_n^{\frac{1}{2}\nu}\left(\alpha x^2\right)\right]^2 J_\nu(xy)\, dx \\ &= \frac{y^\nu}{\pi n!}\, \Gamma\left(n+1+\frac{1}{2}\nu\right) (2\beta)^{-\nu-1} e^{-\frac{y^2}{4\beta}} \\ &\quad \times \sum_{l=0}^n \frac{(-1)^l\, \Gamma\left(n-l+\frac{1}{2}\right) \Gamma\left(l+\frac{1}{2}\right)}{\Gamma\left(l+1+\frac{1}{2}\nu\right) (n-l)!} \left(\frac{2\alpha-\beta}{\beta}\right)^{2l} L_{2l}^\nu\left[\frac{\alpha y^2}{2\beta(2\alpha-\beta)}\right] \\ &\quad [y>0,\quad \operatorname{Re}\beta>0,\quad \operatorname{Re}\nu>-1] \end{aligned}$$
ET II 43(7)

2.⁹ $$\begin{aligned} \int_0^\infty x^{\nu+1} e^{-\alpha x^2} L_m^{\nu-\sigma}\left(\alpha x^2\right) L_n^\sigma\left(\alpha x^2\right) J_\nu(xy)\, dx \\ &= (-1)^{m+n} (2\alpha)^{-\nu-1} y^\nu e^{-\frac{y^2}{4\alpha}} L_n^{m-n-\sigma}\left(\frac{y^2}{4\alpha}\right) L_m^{n-m+\sigma-\nu}\left(\frac{y^2}{4\alpha}\right) \\ &\quad [y>0,\quad \operatorname{Re}\alpha>0,\quad \operatorname{Re}\nu>-1,\quad n\neq 0,\quad \sigma\neq 0,\quad \alpha\neq 1] \end{aligned}$$
ET II 43(8)

**7.423**

1. $$\int_0^\infty e^{-\frac{1}{2}x^2} L_n\left(\frac{1}{2}x^2\right) H_{2n+1}\left(\frac{x}{2\sqrt{2}}\right) \sin(xy)\, dx = \left(\frac{\pi}{2}\right)^{1/2} e^{-\frac{1}{2}y^2} L_n\left(\frac{1}{2}y^2\right) H_{2n+1}\left(\frac{y}{2\sqrt{2}}\right)$$
ET II 294(13)a

2. $$\int_0^\infty e^{-\frac{1}{2}x^2} L_n\left(\frac{1}{2}x^2\right) H_{2n}\left(\frac{x}{2\sqrt{2}}\right) \cos(xy)\, dx = \left(\frac{\pi}{2}\right)^{1/2} e^{-\frac{1}{2}y^2} L_n\left(\frac{1}{2}y^2\right) H_{2n}\left(\frac{y}{2\sqrt{2}}\right)$$
ET II 294(14)a

## 7.5 Hypergeometric Functions

### 7.51 Combinations of hypergeometric functions and powers

**7.511** $$\int_0^\infty F(a,b;c;-z) z^{-s-1}\, dx = \frac{\Gamma(a+s)\,\Gamma(b+s)\,\Gamma(c)\,\Gamma(-s)}{\Gamma(a)\,\Gamma(b)\,\Gamma(c+s)}$$
$$[c\neq 0,-1,-2,\ldots,\quad \operatorname{Re}s<0,\quad \operatorname{Re}(a+s)>0,\quad \operatorname{Re}(b+s)>0]$$ EH I 79(4)
