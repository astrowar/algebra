# Confluent Hypergeometric Functions
**822** ... **7.621**

6. $$\begin{aligned}
\int_0^1 x^{\beta-1}(1-x)^{\sigma-\beta-1}\;{}_1F_1(\alpha;\beta;\lambda x)\;{}_1F_1[\sigma-\alpha;\sigma-\beta;\mu(1-x)]\;dx\\
=\frac{\Gamma(\beta)\,\Gamma(\sigma-\beta)}{\Gamma(\sigma)}\,e^{\lambda}\;{}_1F_1(\alpha;\sigma;\mu-\lambda)\\
[0<\operatorname{Re}\beta<\operatorname{Re}\sigma]\qquad\text{ET II 402(3)}
\end{aligned}$$

**7.62–7.63 Combinations of confluent hypergeometric functions and exponentials**

**7.621**

1. $$\begin{aligned}
\int_0^\infty e^{-st}t^{\alpha}\,M_{\mu,\nu}(t)\;dt=\frac{\Gamma\left(\alpha+\nu+\frac{3}{2}\right)}{\left(\frac{1}{2}+s\right)^{\alpha+\nu+\frac{3}{2}}}\,F\left(\alpha+\nu+\frac{3}{2},\,-\mu+\nu+\frac{1}{2};\,2\nu+1;\,\frac{2}{2s+1}\right)\\
\left[\operatorname{Re}\left(\alpha+\mu+\frac{3}{2}\right)>0,\quad\operatorname{Re}s>\frac{1}{2}\right]\\
\text{BU 118(1), MO 176a, EH I 270(12)a}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty e^{-st}t^{\mu-\frac{1}{2}}\,M_{\lambda,\mu}(qt)\;dt=q^{\mu+\frac{1}{2}}\,\Gamma(2\mu+1)\,\left(s-\frac{1}{2}q\right)^{\lambda-\mu-\frac{1}{2}}\left(s+\frac{1}{2}q\right)^{-\lambda-\mu-\frac{1}{2}}\\
\left[\operatorname{Re}\mu>-\frac{1}{2},\quad\operatorname{Re}s>\frac{|\operatorname{Re}q|}{2}\right]\\
\text{BU 119(4c), MO 176a, EH I 271(13)a}
\end{aligned}$$

3. $$\begin{aligned}
\int_0^\infty e^{-st}t^{\alpha}\,W_{\lambda,\mu}(qt)\;dt=\frac{\Gamma\left(\alpha+\mu+\frac{3}{2}\right)\Gamma\left(\alpha-\mu+\frac{3}{2}\right)q^{\mu+\frac{1}{2}}}{\Gamma(\alpha-\lambda+2)}\left(s+\frac{1}{2}q\right)^{-\alpha-\mu-\frac{3}{2}}\\
\times\,F\left(\alpha+\mu+\frac{3}{2},\,\mu-\lambda+\frac{1}{2};\,\alpha-\lambda+2;\,\frac{2s-q}{2s+q}\right)\\
\left[\operatorname{Re}\left(\alpha\pm\mu+\frac{3}{2}\right)>0,\quad\operatorname{Re}s>-\frac{q}{2},\quad q>0\right]\quad\text{EH I 271(14)a, BU 121(6), MO 176}
\end{aligned}$$

4. $$\begin{aligned}
\int_0^\infty e^{-st}t^{b-1}\;{}_1F_1(a;c;kt)\;dt=\Gamma(b)s^{-b}\,F(a,b;c;ks^{-1})\qquad[|s|>|k|]\\
=\Gamma(b)(s-k)^{-b}\,F\left(c-a,b;c;\frac{k}{k-s}\right)\qquad[|s-k|>|k|]\\
[\operatorname{Re}b>0,\quad\operatorname{Re}s>\max(0,\operatorname{Re}k)]\quad\text{EH I 269(5)}
\end{aligned}$$

5. $$\int_0^\infty t^{c-1}\;{}_1F_1(a;c;t)\,e^{-st}\;dt=\Gamma(c)s^{-c}\left(1-s^{-1}\right)^{-a}\qquad[\operatorname{Re}c>0,\quad\operatorname{Re}s>1]\qquad\text{EH I 270(6)}$$

6. $$\begin{aligned}
\int_0^\infty t^{b-1}\,\Psi(a,c;t)\,e^{-st}\;dt=\frac{\Gamma(b)\,\Gamma(b-c+1)}{\Gamma(a+b-c+1)}\,F(b,b-c+1;a+b-c+1;1-s)\\
[\operatorname{Re}b>0,\quad\operatorname{Re}c<\operatorname{Re}b+1,\quad|1-s|<1]\\
=\frac{\Gamma(b)\,\Gamma(b-c+1)}{\Gamma(a+b-c+1)}\,s^{-b}\,F(a,b;a+b-c+1;1-s^{-1})\\
\left[\operatorname{Re}s>\frac{1}{2}\right]\\
\text{EH I 270(7)}
\end{aligned}$$

7. $$\begin{aligned}
\int_0^\infty e^{-\frac{b}{2}x}\,x^{\nu-1}\,M_{\kappa,\mu}(bx)\;dx=\frac{\Gamma(1+2\mu)\,\Gamma(\kappa-\nu)\,\Gamma\left(\frac{1}{2}+\mu+\nu\right)}{\Gamma\left(\frac{1}{2}+\mu+\kappa\right)\Gamma\left(\frac{1}{2}+\mu-\nu\right)}\,b^{\nu}\\
\left[\operatorname{Re}\left(\nu+\frac{1}{2}+\mu\right)>0,\quad\operatorname{Re}(\kappa-\nu)>0\right]\\
\text{BU 119(3)a, ET I 215(11)a}
\end{aligned}$$
