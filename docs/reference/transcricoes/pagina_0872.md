# Confluent hypergeometric functions and exponentials
**823** ... **7.622**

8. $$\begin{aligned}
\int_0^\infty e^{-sx}\, M_{\kappa,\mu}(x)\,\frac{dx}{x} &= \frac{2\,\Gamma(1+2\mu)\,e^{-i\pi\kappa}}{\Gamma\left(\frac{1}{2}+\mu+\kappa\right)} \left(\frac{s-\frac{1}{2}}{s+\frac{1}{2}}\right)^{\frac{\kappa}{2}} Q^{\kappa}_{\mu-\frac{1}{2}}(2s)\\[4pt]
&\qquad \left[\operatorname{Re}\left(\frac{1}{2}+\mu\right)>0,\quad \operatorname{Re}s>\frac{1}{2}\right]\qquad \text{BU 119(4a)}
\end{aligned}$$

9. $$\begin{aligned}
\int_0^\infty e^{-sx}\, W_{\kappa,\mu}(x)\,\frac{dx}{x} &= \frac{\pi}{\cos\left(\frac{\pi\mu}{2}\right)} \left(\frac{s-\frac{1}{2}}{s+\frac{1}{2}}\right)^{\frac{\kappa}{2}} P^{\kappa}_{\mu-\frac{1}{2}}(2s)\\[4pt]
&\qquad \left[\operatorname{Re}\left(\frac{1}{2}\pm\mu\right)>0,\quad \operatorname{Re}s>-\frac{1}{2}\right]\qquad \text{BU 121(7)}
\end{aligned}$$

10. $$\begin{aligned}
\int_0^\infty x^{k+2\mu-1}e^{-\frac{3}{2}x}\, W_{k,\mu}(x)\,dx &= \frac{\Gamma\left(k+\mu+\frac{1}{2}\right)\Gamma\left[\frac{1}{4}(2k+6\mu+5)\right]}{\left(k+3\mu+\frac{1}{2}\right)\Gamma\left[\frac{1}{4}(2\mu-2k+3)\right]}\\[4pt]
&\qquad \left[\operatorname{Re}(k+\mu)>-\frac{1}{2},\quad \operatorname{Re}(k+3\mu)>-\frac{1}{2}\right]\qquad \text{BU 122(8a), ET II 406(23)}
\end{aligned}$$

11. $$\begin{aligned}
\int_0^\infty e^{-\frac{1}{2}x}x^{\nu-1}\, W_{\kappa,\mu}(x)\,dx &= \frac{\Gamma\left(\nu+\frac{1}{2}-\mu\right)\Gamma\left(\nu+\frac{1}{2}+\mu\right)}{\Gamma(\nu-\kappa+1)}\\[4pt]
&\qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\pm\mu\right)>0\right]\qquad \text{BU 122(8b)}
\end{aligned}$$

12. $$\begin{aligned}
\int_0^\infty e^{\frac{1}{2}x}x^{\nu-1}\, W_{\kappa,\mu}(x)\,dx &= \Gamma(-\kappa-\mu)\,\frac{\Gamma\left(\frac{1}{2}+\mu+\nu\right)\Gamma\left(\frac{1}{2}-\mu+\nu\right)}{\Gamma\left(\frac{1}{2}-\mu-\kappa\right)\Gamma\left(\frac{1}{2}+\mu-\kappa\right)}\\[4pt]
&\qquad \left[\operatorname{Re}\left(\nu+\frac{1}{2}\pm\mu\right)>0,\quad \operatorname{Re}(\kappa+\nu)<0\right]\qquad \text{BU 122(8c)a}
\end{aligned}$$

**7.622**

1. $$\begin{aligned}
\int_0^\infty e^{-st}t^{c-1}\, {}_1F_1(a;c;t)\, {}_1F_1(\alpha;c;\lambda t)\,dt &= \Gamma(c)(s-1)^{-a}(s-\lambda)^{-\alpha}s^{a+\alpha-c}\, F\left[a,\alpha;c;\lambda(s-1)^{-1}(s-\lambda)^{-1}\right]\\[4pt]
&\qquad \left[\operatorname{Re}c>0,\quad \operatorname{Re}s>\operatorname{Re}\lambda+1\right]\qquad \text{EH I 287(22)}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty e^{-t}t^{\rho}\, {}_1F_1(a;c;t)\,\Psi\left(a';c';\lambda t\right)\,dt &= C\,\frac{\Gamma(c)\Gamma(\beta)}{\Gamma(\gamma)}\lambda^{\sigma}\, F\left(c-a,\beta;\gamma;1-\lambda^{-1}\right),\\
\rho &= c-1,\quad \sigma=-c,\quad \beta=c-c'+1,\quad \gamma=c-a+a'-c'+1,\quad C=\frac{\Gamma(a'-a)}{\Gamma(a')},\quad \text{or}\\
\rho &= c+c'-2,\quad \sigma=1-c-c',\quad \beta=c+c'-1,\quad \gamma=a'-a+c,\quad C=\frac{\Gamma(a'-a-c'+1)}{\Gamma(a'-c'+1)}\\[4pt]
&\qquad\text{EH I 287(24)}
\end{aligned}$$
