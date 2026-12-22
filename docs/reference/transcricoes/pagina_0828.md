# Associated Legendre functions, powers, and trigonometric functions
**779** ... **7.162**

**7.16 Combinations of associated Legendre functions, powers, and trigonometric functions**

**7.161**

1. $$\begin{aligned} \int_0^1 x^{\lambda-1}\,(1-x^2)^{-\frac{1}{2}\mu}\,\sin(ax)\,P_\nu^\mu(x)\,dx \\ = \frac{\pi^{1/2}2^{\mu-\lambda-1}\,\Gamma(\lambda+1)\,a}{\Gamma\left(1+\frac{\lambda-\mu-\nu}{2}\right)\Gamma\left(\frac{3+\lambda-\mu+\nu}{2}\right)} \\ \times\,{}_2F_3\left(\frac{1+\lambda}{2},1+\frac{\lambda}{2};\frac{3}{2},1+\frac{\lambda-\mu-\nu}{2},\frac{3+\lambda-\mu+\nu}{2};-\frac{a^2}{4}\right) \\ [\operatorname{Re}\lambda>-1,\quad \operatorname{Re}\mu<1] \qquad \text{ET II 314(7)} \end{aligned}$$

2. $$\begin{aligned} \int_0^1 x^{\lambda-1}\,(1-x^2)^{-\frac{1}{2}\mu}\,\cos(ax)\,P_\nu^\mu(x)\,dx \\ = \frac{\pi^{1/2}2^{\mu-\lambda}\,\Gamma(\lambda)}{\Gamma\left(1+\frac{\lambda-\mu+\nu}{2}\right)\Gamma\left(\frac{1+\lambda-\mu-\nu}{2}\right)} \\ \times\,{}_2F_3\left(\frac{\lambda}{2},\frac{\lambda+1}{2};\frac{1}{2},\frac{1+\lambda-\mu-\nu}{2},1+\frac{\lambda-\mu+\nu}{2};-\frac{a^2}{4}\right) \\ [\operatorname{Re}\lambda>0,\quad \operatorname{Re}\mu<1] \qquad \text{ET II 314(8)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty (x^2-1)^{\frac{1}{2}\mu}\,\sin(ax)\,P_\nu^\mu(x)\,dx = \frac{2^\mu\pi^{1/2}a^{-\mu-\frac{1}{2}}}{\Gamma\left(\frac{1}{2}-\frac{1}{2}\mu-\frac{1}{2}\nu\right)\Gamma\left(1-\frac{1}{2}\mu+\frac{1}{2}\nu\right)}\,S_{\mu+\frac{1}{2},\nu+\frac{1}{2}}(a) \\ [a>0,\quad \operatorname{Re}\mu<\frac{3}{2},\quad \operatorname{Re}(\mu+\nu)<1] \qquad \text{ET II 320(1)} \end{aligned}$$

**7.162**

1. $$\begin{aligned} \int_a^\infty P_\nu\left(2x^2a^{-2}-1\right)\sin(bx)\,dx = -\frac{\pi a}{4\cos(\nu\pi)}\left\{\left[J_{\nu+\frac{1}{2}}\left(\frac{ab}{2}\right)\right]^2 - \left[J_{-\nu-\frac{1}{2}}\left(\frac{ab}{2}\right)\right]^2\right\} \\ [a>0,\quad b>0,\quad -1<\operatorname{Re}\nu<0] \qquad \text{ET II 326(1)} \end{aligned}$$

2. $$\begin{aligned} \int_a^\infty P_\nu\left(2x^2a^{-2}-1\right)\cos(bx)\,dx \\ = -\frac{\pi}{4}a\left[J_{\nu+\frac{1}{2}}\left(\frac{ab}{2}\right)J_{-\nu-\frac{1}{2}}\left(\frac{ab}{2}\right) - Y_{\nu+\frac{1}{2}}\left(\frac{ab}{2}\right)Y_{-\nu-\frac{1}{2}}\left(\frac{ab}{2}\right)\right] \\ [a>0,\quad b>0,\quad -1<\operatorname{Re}\nu<0] \qquad \text{ET II 326(2)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty (x^2+2)^{-1/2}\sin(ax)\,P_\nu^{-1}\left(x^2+1\right)\,dx = 2^{-1/2}\pi^{-1}a\sin(\nu\pi)\left[K_{\nu+\frac{1}{2}}\left(2^{-1/2}a\right)\right]^2 \\ [a>0,\quad -2<\operatorname{Re}\nu<1] \qquad \text{ET I 98(22)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty (x^2+2)^{-1/2}\sin(ax)\,Q_\nu^{1}\left(x^2+1\right)\,dx = -2^{-3/2}\pi a\,K_{\nu+\frac{1}{2}}\left(2^{-1/2}a\right)I_{\nu+\frac{1}{2}}\left(2^{-1/2}a\right) \\ [a>0,\quad \operatorname{Re}\nu>-\frac{3}{2}] \qquad \text{ET 98(23)} \end{aligned}$$
