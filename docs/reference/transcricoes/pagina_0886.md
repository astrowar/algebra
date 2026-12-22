# Confluent hypergeometric functions, Bessel functions, exponentials, and powers
**837** ... **7.673**

14. $$\begin{aligned}
\int_0^\infty x^{2\mu+\nu} e^{-\frac14 x^2} M_{k,\mu}\left(\frac12 x^2\right) Y_\nu(xy)\, dx
&= \pi^{-1} 2^{\mu+\beta} y^{k-\mu-\frac32} \Gamma(2\mu+1) \\
&\quad \times \Gamma\left(\frac12-\mu-k\right) e^{-\frac14 y^2} \left\{ \cos(2\mu\pi)\, \frac{\Gamma(2\mu+\nu+1)}{\Gamma\left(\mu+\nu-k+\frac32\right)}\, M_{\alpha,\beta}\left(\frac12 y^2\right) \right. \\
&\quad \left. + \sin[(\mu-k)\pi]\, W_{\alpha,\beta}\left(\frac12 y^2\right) \right\} \\
&\quad 2\alpha = 3\mu+\nu+k+\frac12, \qquad 2\beta = \mu+\nu-k+\frac12 \\
&\quad \left[\, y>0, \quad -1 < 2\operatorname{Re}\mu < \operatorname{Re}(2k-\nu)+\frac12, \quad \operatorname{Re}(2\mu+\nu) > -1 \,\right] \quad \text{ET II 116(43)}
\end{aligned}$$

15. $$\begin{aligned}
\int_0^\infty x^{2\mu+\nu} e^{-\frac12 a x^2} M_{k,\mu}\left(a x^2\right) K_\nu(xy)\, dx &= 2^{\mu-k-\frac12} a^{\frac14-\frac12(\mu+\nu+k)} y^{k-\mu-\frac32} \\
&\quad \times \Gamma(2\mu+1)\, \Gamma(2\mu+\nu+1) \exp\left(\frac{y^2}{8a}\right) W_{\kappa,m}\left(\frac{y^2}{4a}\right), \\
&\quad 2\kappa = -3\mu-\nu-k-\frac12, \qquad 2m = \mu+\nu-k+\frac12 \\
&\quad \left[\operatorname{Re} y > 0, \quad \operatorname{Re} a > 0, \quad \operatorname{Re} \mu > -\frac12, \quad \operatorname{Re}(2\mu+\nu) > -1\right] \quad \text{ET II 152(82)}
\end{aligned}$$

**7.673**

1.\textsuperscript{10} $$\begin{aligned}
\int_0^\infty e^{-\frac12 a x} x^{\frac12(\mu-\nu-1)} M_{\kappa,\frac12\mu}(a x)\, J_\nu\left(2\sqrt{b x}\right)\, dx
&= \left(\frac{b}{a}\right)^{\frac{\kappa-1}{2}-\frac{1+\mu}{4}} a^{-\frac12(\mu+1-\nu)} \Gamma(1+\mu) e^{-\frac{b}{2a}} \frac{1}{\Gamma\left(1+\frac{\kappa+\nu}{2}-\frac{1+\mu}{4}\right)} \\
&\quad \times M_{\frac12(\kappa-\nu-1)+\frac34(1+\mu),\, \frac{\kappa+\nu}{2}-\frac{1+\mu}{4}}\left(\frac{b}{a}\right) \\
&\quad \left[\operatorname{Re}(1+\mu) > 0, \quad \operatorname{Re}\left(\kappa+\frac{\nu-\mu}{2}\right) > -\frac34, \quad \operatorname{Im} b = 0\right] \quad \text{BU 128(12)a}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty e^{\frac12 a x} x^{\frac12(\nu-1\mp\mu)} W_{\kappa,\frac12\mu}(a x)\, J_\nu\left(2\sqrt{b x}\right)\, dx &= a^{-\frac12(\nu+1\mp\mu)} \frac{\Gamma(\nu+1\mp\mu)\, e^{\frac{b}{2a}}}{\Gamma\left(\frac{1\pm\mu}{2}-\kappa\right)} \left(\frac{a}{b}\right)^{\frac12(\kappa+1)+\frac14(1\mp\nu)} \\
&\quad \times W_{\frac12(\kappa+1-\nu)-\frac34(1\mp\mu),\, \frac12(\kappa+\nu)+\frac14(1\mp\mu)}\left(\frac{b}{a}\right) \\
&\quad \left[\operatorname{Re}\left(\frac{\nu\mp\mu}{2}+\kappa\right) < \frac34, \quad \operatorname{Re}\nu > -1\right] \quad \text{BU 128(13)}
\end{aligned}$$
