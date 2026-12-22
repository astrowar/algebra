# Confluent Hypergeometric Functions
**832** ... **7.662**

6. $$\begin{aligned}
&\int_0^\infty x^{2\rho-\nu}\, W_{k,\mu}(ax)\, W_{-k,\mu}(ax)\, J_\nu(xy)\, dx \\
&\quad= \frac{\Gamma(\rho+1+\mu)\,\Gamma(\rho+1-\mu)\,\Gamma(2\rho+2)}{\Gamma\left(\frac{3}{2}+k+\rho\right)\Gamma\left(\frac{3}{2}-k+\rho\right)\Gamma(1+\nu)}\, y^\nu 2^{-\nu-1} a^{-2\rho-1} \\
&\quad\quad \times\, {}_4F_3\left(\rho+1,\, \rho+\frac{3}{2},\, \rho+1+\mu,\, \rho+1-\mu;\, \frac{3}{2}+k+\rho,\, \frac{3}{2}-k+\rho,\, 1+\nu;\, -\frac{y^2}{a^2}\right) \\
&\qquad [y>0,\quad \operatorname{Re}\rho>|\operatorname{Re}\mu|-1,\quad \operatorname{Re}a>0] \quad \text{ET II 86(22)a}
\end{aligned}$$

**7.662**

1. $$\begin{aligned}
&\int_0^\infty x^{-1}\, M_{-\mu,\frac{1}{4}\nu}\left(\frac{1}{2}x^2\right) W_{\mu,\frac{1}{4}\nu}\left(\frac{1}{2}x^2\right) J_\nu(xy)\, dx \\
&\quad= \frac{\Gamma\left(1+\frac{1}{2}\nu\right)}{\Gamma\left(\frac{1}{2}+\frac{1}{4}\nu-\mu\right)}\, I_{\frac{1}{4}\nu-\mu}\left(\frac{1}{4}y^2\right) K_{\frac{1}{4}\nu+\mu}\left(\frac{1}{4}y^2\right) \\
&\qquad [y>0,\quad \operatorname{Re}\nu>-1] \quad \text{ET II 86(24)}
\end{aligned}$$

2. $$\begin{aligned}
&\int_0^\infty x^{-1}\, M_{\alpha-\beta,\,\frac{1}{4}\nu-\gamma}\left(\frac{1}{2}x^2\right) W_{\alpha+\beta,\,\frac{1}{4}\nu+\gamma}\left(\frac{1}{2}x^2\right) J_\nu(xy)\, dx \\
&\quad= \frac{\Gamma\left(1+\frac{1}{2}\nu-2\gamma\right)}{\Gamma\left(1+\frac{1}{2}\nu-2\beta\right)}\, y^{-2}\, M_{\alpha-\gamma,\,\frac{1}{4}\nu-\beta}\left(\frac{1}{2}y^2\right) W_{\alpha+\gamma,\,\frac{1}{4}\nu+\beta}\left(\frac{1}{2}y^2\right) \\
&\qquad [y>0,\quad \operatorname{Re}\beta<\frac{1}{8},\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}(\nu-4\gamma)>-2] \quad \text{ET II 86(25)}
\end{aligned}$$

3. $$\begin{aligned}
&\int_0^\infty x^{-1}\, M_{k,0}(iax^2)\, M_{k,0}(-iax^2)\, K_0(xy)\, dx = \frac{\pi}{16}\left\{\left[J_k\left(\frac{y^2}{8a}\right)\right]^2 + \left[Y_k\left(\frac{y^2}{8a}\right)\right]^2\right\} \\
&\qquad [a>0] \quad \text{ET II 152(83)}
\end{aligned}$$

4. $$\begin{aligned}
&\int_0^\infty x^{-1}\, M_{k,\mu}(iax^2)\, M_{k,\mu}(-iax^2)\, K_0(xy)\, dx = a y^{-2}\,[\Gamma(2\mu+1)]^2\, W_{-\mu,k}\left(\frac{iy^2}{4a}\right) W_{-\mu,k}\left(-\frac{iy^2}{4a}\right) \\
&\qquad [a>0,\quad \operatorname{Re}y>0,\quad \operatorname{Re}\mu>-\tfrac{1}{2}] \quad \text{ET II 152(84)}
\end{aligned}$$

**7.663**

1. $$\begin{aligned}
&\int_0^\infty x^{2\rho}\, {}_1F_1(a; b; -\lambda x^2)\, J_\nu(xy)\, dx = \frac{2^{2\rho}\,\Gamma(b)}{\Gamma(a)\, y^{2\rho+1}}\, G^{2\ 1}_{2\ 3}\left(\frac{y^2}{4\lambda}\ \middle|\ \begin{array}{l} 1,\ b \\ \frac{1}{2}+\rho+\frac{1}{2}\nu,\ a,\ \frac{1}{2}+\rho-\frac{1}{2}\nu \end{array}\right) \\
&\qquad [y>0,\quad -1-\operatorname{Re}\nu < 2\operatorname{Re}\rho < \frac{1}{2}+2\operatorname{Re}a,\quad \operatorname{Re}\lambda>0] \quad \text{ET II 88(6)}
\end{aligned}$$

2. $$\begin{aligned}
&\int_0^\infty x^{\nu+1}\, {}_1F_1\left(2a-\nu;\, a+1;\, -\frac{1}{2}x^2\right) J_\nu(xy)\, dx \\
&\quad= \frac{2^{\nu-a+\frac{1}{2}}\,\Gamma(a+1)}{\pi^{\frac{1}{2}}\,\Gamma(2a-\nu)}\, y^{2a-\nu-1} e^{-\frac{1}{4}y^2}\, K_{a-\nu-\frac{1}{2}}\left(\frac{1}{4}y^2\right) \\
&\qquad [y>0,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}(4a-3\nu)>\frac{1}{2}] \quad \text{ET II 87(1)}
\end{aligned}$$

3. $$\begin{aligned}
&\int_0^\infty x^a\, {}_1F_1\left(a;\, \frac{1+a+\nu}{2};\, -\frac{1}{2}x^2\right) J_\nu(xy)\, dx = y^{a-1}\, {}_1F_1\left(a;\, \frac{1+a+\nu}{2};\, -\frac{y^2}{2}\right) \\
&\qquad [y>0,\quad \operatorname{Re}a>-\frac{1}{2},\quad \operatorname{Re}(a+\nu)>-1] \quad \text{ET II 87(2)}
\end{aligned}$$
