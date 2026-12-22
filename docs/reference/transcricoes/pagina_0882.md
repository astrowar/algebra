# Confluent hypergeometric functions, Bessel functions, and powers
**833** ... **7.664**

4. $$\begin{aligned}
&\int_0^\infty x^{\nu+1-2a}\; {}_1F_1\left(a;1+\nu-a;-\frac{1}{2}x^2\right) J_\nu(xy)\,dx\\
&\qquad = \frac{\pi^{\frac{1}{2}}\,\Gamma(1+\nu-a)}{\Gamma(a)}\,2^{-2a+\nu+\frac{1}{2}y}\,2^{a-\nu-1}e^{-\frac{1}{4}y^2}\,I_{a-\frac{1}{2}}\left(\frac{1}{4}y^2\right)\\
&\qquad \left[y>0,\quad \operatorname{Re}a-1<\operatorname{Re}\nu<4\operatorname{Re}a-\frac{1}{2}\right]\quad\text{ET II 87(3)}
\end{aligned}$$

5. $$\begin{aligned}
&\int_0^\infty x\; {}_1F_1(\lambda;1;-x^2)\,J_0(xy)\,dx=\left[2^{\lambda-1}\,\Gamma(\lambda)\right]^{-1}y^{2\lambda-2}e^{-\frac{1}{4}y^2}\\
&\qquad \left[y>0,\quad \operatorname{Re}\lambda>0\right]\quad\text{ET II 18(46)}
\end{aligned}$$

6. $$\begin{aligned}
&\int_0^\infty x^{\nu+1}\; {}_1F_1(a;b;-\lambda x^2)\,J_\nu(xy)\,dx\\
&\qquad = \frac{2^{1-a}\,\Gamma(b)}{\Gamma(a)\,\lambda^{\frac{1}{2}a+\frac{1}{2}\nu}}\,y^{a-2}e^{-\frac{y^2}{8\lambda}}\;W_{k,\mu}\left(\frac{y^2}{4\lambda}\right),\quad 2k=a-2b+\nu+2,\quad 2\mu=a-\nu-1\\
&\qquad \left[y>0,\quad -1<\operatorname{Re}\nu<2\operatorname{Re}a-\frac{1}{2},\quad \operatorname{Re}\lambda>0\right]\quad\text{ET II 88(4)}
\end{aligned}$$

7. $$\begin{aligned}
&\int_0^\infty x^{2b-\nu-1}\; {}_1F_1(a;b;-\lambda x^2)\,J_\nu(xy)\,dx=\frac{2^{2b-2a-\nu-1}\,\Gamma(b)}{\Gamma(a-b+\nu+1)}\,\lambda^{-a}y^{2a-2b+\nu}\\
&\qquad \times\; {}_1F_1\left(a;1+a-b+\nu;-\frac{y^2}{4\lambda}\right)\\
&\qquad \left[y>0,\quad 0<\operatorname{Re}b<\frac{3}{4}+\operatorname{Re}\left(a+\frac{1}{2}\nu\right),\quad \operatorname{Re}\lambda>0\right]\quad\text{ET II 88(5)}
\end{aligned}$$

**7.664**

1. $$\begin{aligned}
&\int_0^\infty x\;W_{\frac{1}{2}\nu,\mu}\left(\frac{a}{x}\right)W_{-\frac{1}{2}\nu,\mu}\left(\frac{a}{x}\right)K_\nu(xy)\,dx
=2ay^{-1}\,K_{2\mu}\left[(2ay)^{\frac{1}{2}}e^{\frac{1}{4}i\pi}\right]K_{2\mu}\left[(2ay)^{\frac{1}{2}}e^{-\frac{1}{4}i\pi}\right]\\
&\qquad \left[\operatorname{Re}y>0,\quad \operatorname{Re}a>0\right]\quad\text{ET II 152(85)}
\end{aligned}$$

2. $$\begin{aligned}
&\int_0^\infty x\;W_{\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)W_{-\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)J_\nu(xy)\,dx\\
&\qquad =-4y^{-1}\left\{\sin\left[(\mu-\tfrac{1}{2}\nu)\,\pi\right]J_{2\mu}\left(2y^{\frac{1}{2}}\right)+\cos\left[(\mu-\tfrac{1}{2}\nu)\,\pi\right]Y_{2\mu}\left(2y^{\frac{1}{2}}\right)\right\}K_{2\mu}\left(2y^{\frac{1}{2}}\right)\\
&\qquad \left[y>0,\quad \operatorname{Re}(\nu\pm 2\mu)>-1\right]\quad\text{ET II 87(27)}
\end{aligned}$$

3. $$\begin{aligned}
&\int_0^\infty x\;W_{\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)W_{-\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)Y_\nu(xy)\,dx\\
&\qquad =4y^{-1}\left\{\left\{\cos\left[(\mu-\tfrac{1}{2}\nu)\,\pi\right]J_{2\mu}\left(2y^{\frac{1}{2}}\right)-\sin\left[(\mu-\tfrac{1}{2}\nu)\,\pi\right]Y_{2\mu}\left(2y^{\frac{1}{2}}\right)\right\}K_{2\mu}\left(2y^{\frac{1}{2}}\right)\right\}\\
&\qquad \left[y>0,\quad |\operatorname{Re}\mu|<\frac{1}{4}\right]\quad\text{ET II 117(48)}
\end{aligned}$$

4. $$\begin{aligned}
&\int_0^\infty x\;W_{-\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)M_{\frac{1}{2}\nu,\mu}\left(\frac{2}{x}\right)J_\nu(xy)\,dx
=\frac{4\,\Gamma(1+2\mu)\,y^{-1}}{\Gamma\left(\frac{1}{2}+\frac{1}{2}\nu+\mu\right)}\,J_{2\mu}\left(2y^{\frac{1}{2}}\right)K_{2\mu}\left(2y^{\frac{1}{2}}\right)\\
&\qquad \left[y>0,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}\mu>-\frac{1}{4}\right]\\
&\qquad\text{ET II 86(26)}
\end{aligned}$$
