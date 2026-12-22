# Associated Legendre Functions
**784** ... **7.183**

**7.183**
$$\begin{aligned}
&\int_0^\infty x^{1-\mu}\left(1+a^2x^2\right)^{-\frac{1}{2}\mu-\frac{1}{4}} Q_{\nu-\frac{1}{2}}^{\mu+\frac{1}{2}}\,(\pm iax)\, J_\nu(xy)\, dx\\
&\qquad = i(2\pi)^{1/2} e^{i\pi\left(\mu\mp\frac{1}{2}\nu\mp\frac{1}{4}\right)} a^{-1} y^{\mu-1} I_\nu\left(\tfrac{1}{2}a^{-1}y\right) K_\mu\left(\tfrac{1}{2}a^{-1}y\right)\\
&\qquad \left[-\tfrac{3}{4}-\tfrac{1}{2}\operatorname{Re}\nu < \operatorname{Re}\mu < 1+\operatorname{Re}\nu,\quad y>0,\quad \operatorname{Re}a>0\right] \quad \text{ET II 46(11)}
\end{aligned}$$

**7.184**

1. $$\begin{aligned}
&\int_1^\infty x^{1/2}\left(x^2-1\right)^{\frac{1}{2}\mu-\frac{1}{4}} P_{-\frac{1}{2}+\nu}^{-\frac{1}{2}-\mu}\left(x^{-1}\right) J_\nu(xa)\, dx = 2^{1/2} a^{-1-\mu} \pi^{-1/2} \cos\left[a+\tfrac{1}{2}(\nu-\mu)\pi\right]\\
&\qquad \left[|\operatorname{Re}\mu|<\tfrac{1}{2},\quad \operatorname{Re}\nu>-1,\quad a>0\right] \quad \text{ET II 44(2)a}
\end{aligned}$$

2. $$\begin{aligned}
&\int_1^\infty x^{-\nu}\left(x^2-1\right)^{\frac{1}{4}-\frac{1}{2}\nu} P_\mu^{\nu-\frac{1}{2}}\left(2x^{-2}-1\right) K_\nu(ax)\, dx\\
&\qquad = \pi^{1/2} 2^{-\nu} a^{-2+\nu} W_{\mu+\frac{1}{2},\,\nu-\frac{1}{2}}(a)\, W_{-\mu-\frac{1}{2},\,\nu-\frac{1}{2}}(a)\\
&\qquad \left[\operatorname{Re}\nu<\tfrac{3}{2},\quad a>0\right] \quad \text{ET II 370(45)a}
\end{aligned}$$

3. $$\begin{aligned}
&\int_0^\infty x^\nu \left(1+x^2\right)^{\frac{1}{4}+\frac{\nu}{2}} Q_\mu^{\nu+\frac{1}{2}}\left(1+\frac{2}{x^2}\right) J_\nu(ax)\, dx\\
&\qquad = -i e^{i\pi\nu} \pi^{-\frac{1}{2}} 2^\nu a^{-\nu-2} \left[\Gamma\left(\tfrac{3}{2}+\mu+\nu\right)\right]^2 \Gamma\left(\tfrac{1}{2}+\nu-\mu\right)\\
&\qquad\quad \times W_{-\mu-\frac{1}{2},\,\nu+\frac{1}{2}}(a) \left[\frac{\cos(\mu\pi)}{\Gamma(2+2\nu)} M_{\mu+\frac{1}{2},\,\nu+\frac{1}{2}}(a) + \frac{\sin(\mu\pi)}{\Gamma\left(\nu+\mu+\tfrac{3}{2}\right)} W_{\mu+\frac{1}{2},\,\nu+\frac{1}{2}}(a)\right]\\
&\qquad \left[a>0,\quad \operatorname{Re}(\mu+\nu)>-\tfrac{3}{2},\quad \operatorname{Re}(\mu-\nu)<\tfrac{1}{2}\right] \quad \text{ET II 46(14)}
\end{aligned}$$

4. $$\begin{aligned}
&\int_0^1 x^\nu \left(1-x^2\right)^{\frac{1}{2}\nu+\frac{1}{4}} P_\mu^{-\nu-\frac{1}{2}}\left(2x^{-2}-1\right) J_\nu(xy)\, dx\\
&\qquad = 2^{\nu+\frac{1}{2}} y^\nu \frac{\Gamma\left(\tfrac{3}{2}+\mu+\nu\right)\Gamma\left(\tfrac{1}{2}+\nu-\mu\right)}{(2\pi)^{1/2}\left[\Gamma\left(\tfrac{3}{2}+\nu\right)\right]^2}\\
&\qquad\quad \times {}_1F_1\left(\nu+\mu+\tfrac{3}{2};\, 2\nu+2;\, iy\right) {}_1F_1\left(\nu+\mu+\tfrac{3}{2};\, 2\nu+2;\, -iy\right)\\
&\qquad \left[y>0,\quad -\tfrac{3}{2}-\operatorname{Re}\nu < \operatorname{Re}\mu < \operatorname{Re}\nu+\tfrac{1}{2}\right] \quad \text{ET II 45(3)}
\end{aligned}$$

5. $$\begin{aligned}
&\int_0^\infty x^{-\nu}\left(x^2+a^2\right)^{\frac{1}{4}-\frac{1}{2}\nu} Q_\mu^{\frac{1}{2}-\nu}\left(1+2a^2x^{-2}\right) K_\nu(xy)\, dx\\
&\qquad = i e^{-i\pi\nu} \pi^{1/2} 2^{-\nu-1} a^{-\nu-\frac{1}{2}} y^{\nu-2} \left[\Gamma\left(\tfrac{3}{2}+\mu-\nu\right)\right]^2 W_{-\mu-\frac{1}{2},\,\nu-\frac{1}{2}}(iay)\, W_{-\mu-\frac{1}{2},\,\nu-\frac{1}{2}}(-iay)\\
&\qquad \left[\operatorname{Re}a>0,\quad \operatorname{Re}y>0,\quad \operatorname{Re}\mu>-\tfrac{3}{2},\quad \operatorname{Re}(\mu-\nu)>-\tfrac{3}{2}\right] \quad \text{ET II 137(13)}
\end{aligned}$$

6. $$\begin{aligned}
&\int_0^\infty x^{-\nu}\left(x^2+1\right)^{\frac{1}{4}-\frac{1}{2}\nu} Q_\mu^{\frac{1}{2}-\nu}\left(1+2x^{-2}\right) J_\nu(ax)\, dx\\
&\qquad = 2^{-\nu} a^{-\nu-2} \frac{i e^{-i\nu\pi} \pi^{1/2} \Gamma\left(\tfrac{3}{2}+\mu-\nu\right)}{\Gamma(2\nu)} M_{\mu+\frac{1}{2},\,\nu-\frac{1}{2}}(a)\, W_{-\mu-\frac{1}{2},\,\nu-\frac{1}{2}}(a)\\
&\qquad \left[a>0,\quad 0<\operatorname{Re}\nu<\operatorname{Re}\mu+\tfrac{3}{2}\right] \quad \text{ET II 47(15)a}
\end{aligned}$$
