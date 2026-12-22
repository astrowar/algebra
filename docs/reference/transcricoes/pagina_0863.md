# Hypergeometric Functions
**814** ... **7.513**

10. $$\begin{aligned} \int_0^\infty x^{\gamma-1}(x+z)^{-\sigma}\, F(\alpha,\beta;\gamma;-x)\, dx &= \frac{\Gamma(\gamma)\,\Gamma(\alpha-\gamma+\sigma)\,\Gamma(\beta-\gamma+\sigma)}{\Gamma(\sigma)\,\Gamma(\alpha+\beta-\gamma+\sigma)} \\ &\quad \times\, F\left(\alpha-\gamma+\sigma,\,\beta-\gamma+\sigma;\,\alpha+\beta-\gamma+\sigma;\,1-z\right) \\ &\quad \left[\operatorname{Re}\gamma > 0,\quad \operatorname{Re}(\alpha-\gamma+\sigma) > 0,\quad \operatorname{Re}(\beta-\gamma+\sigma) > 0,\quad |\arg z| < \pi\right] \quad \text{ET II 400(10)} \end{aligned}$$

11. $$\begin{aligned} \int_0^1 (1-x)^{\mu-1}x^{\nu-1}\, {}_pF_q\left(a_1,\ldots,a_p;\nu,b_2,\ldots,b_q;ax\right)\, dx \\ &= \frac{\Gamma(\mu)\,\Gamma(\nu)}{\Gamma(\mu+\nu)}\; {}_pF_q\left(a_1,\ldots,a_p;\mu+\nu,b_2,\ldots,b_q;a\right) \\ &\quad \left[\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > 0,\quad p \le q+1;\ \text{if } p=q+1,\ \text{then } |a| < 1\right] \quad \text{ET II 200(94)} \end{aligned}$$

12. $$\begin{aligned} \int_0^1 (1-x)^{\mu-1}x^{\nu-1}\, {}_pF_q\left(a_1,\ldots,a_p;b_1,\ldots,b_q;ax\right)\, dx \\ &= \frac{\Gamma(\mu)\,\Gamma(\nu)}{\Gamma(\mu+\nu)}\; {}_{p+1}F_{q+1}\left(\nu,a_1,\ldots,a_p;\mu+\nu,b_1,\ldots,b_q;a\right) \\ &\quad \left[\operatorname{Re}\mu > 0,\quad \operatorname{Re}\nu > 0,\quad p \le q+1,\ \text{if } p=q+1,\ \text{then } |a| < 1\right] \quad \text{ET II 200(95)} \end{aligned}$$

**7.513** $$\begin{aligned} \int_0^1 x^{s-1}\left(1-x^2\right)^\nu F\left(-n,a;b;x^2\right)\, dx &= \frac{1}{2}\operatorname{B}\left(\nu+1,\frac{s}{2}\right)\; {}_3F_2\left(-n,a,\frac{s}{2};b,\nu+1+\frac{s}{2};1\right) \\ &\quad \left[\operatorname{Re}s > 0,\quad \operatorname{Re}\nu > -1\right] \quad \text{ET I 336(4)} \end{aligned}$$

**7.52 Combinations of hypergeometric functions and exponentials**

**7.521** $$\begin{aligned} \int_0^\infty e^{-st}\; {}_pF_q\left(a_1,\ldots,a_p;b_1,\ldots,b_q,t\right)\, dt &= \frac{1}{s}\; {}_{p+1}F_q\left(1,a_1,\ldots,a_p;b_1,\ldots,b_q,s^{-1}\right) \\ &\quad \left[p \le q\right] \quad \text{EH I 192} \end{aligned}$$

**7.522**

1.$^{11}$ $$\begin{aligned} \int_0^\infty e^{-\lambda x}x^{\gamma-1}\; {}_2F_1(\alpha,\beta;\delta;-x)\, dx &= \frac{\Gamma(\delta)\lambda^{-\gamma}}{\Gamma(\alpha)\,\Gamma(\beta)}\; E(\alpha,\beta,\gamma:\delta:\lambda) \\ &\quad \left[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}\gamma > 0\right] \quad \text{EH I 205(10)} \end{aligned}$$

2.$^{6}$ $$\begin{aligned} \int_0^\infty e^{-bx}x^{a-1}\; F\left(\frac{1}{2}+\nu,\,\frac{1}{2}-\nu;a;-\frac{x}{2}\right)\, dx &= 2^a e^b \frac{1}{\sqrt{\pi}}\; \Gamma(a)(2b)^{\frac{1}{2}-a}K_\nu(b) \\ &\quad \left[\operatorname{Re}a > 0,\quad \operatorname{Re}b > 0\right] \quad \text{ET I 212(1)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty e^{-bx}x^{\gamma-1}\; F(2\alpha,2\beta;\gamma;-\lambda x)\, dx &= \Gamma(\gamma)b^{-\gamma}\left(\frac{b}{\lambda}\right)^{\alpha+\beta-\frac{1}{2}} e^{\frac{b}{2\lambda}}\; W_{\frac{1}{2}-\alpha-\beta,\,\alpha-\beta}\left(\frac{b}{\lambda}\right) \\ &\quad \left[\operatorname{Re}b > 0,\quad \operatorname{Re}\gamma > 0,\quad |\arg\lambda| < \pi\right] \\ &\quad \text{BU 78(30), ET I 212(4)} \end{aligned}$$

4.$^{6}$ $$\begin{aligned} \int_0^\infty e^{-xt}t^{b-1}\; F(a,a-c+1;b;-t)\, dt &= x^{a-b}\,\Gamma(b)\,\Psi(a,c;x) \\ &\quad \left[\operatorname{Re}b > 0,\quad \operatorname{Re}x > 0\right] \quad \text{EH I 273(11)} \end{aligned}$$

5. $$\begin{aligned} \int_0^\infty e^{-x}x^{s-1}\; {}_pF_q\left(a_1,\ldots,a_p,b_1,\ldots,b_q;ax\right)\, dx &= \Gamma(s)\; {}_{p+1}F_q\left(s,a_1,\ldots,a_p;b_1,\ldots,b_q;a\right) \\ &\quad \left[p < q,\quad \operatorname{Re}s > 0\right] \quad \text{ET I 337(11)} \end{aligned}$$
