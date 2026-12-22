# Hypergeometric Functions
**818** ... **7.542**

3. $$\begin{aligned}
&\int_0^\infty x^{\sigma-1} \ {}_pF_q\left(a_1,\ldots,a_p;b_1,\ldots,b_q;-\lambda x^2\right) Y_\nu(xy)\, dx \\
&\qquad = -\pi^{-1}2^{\sigma-1}y^{-\sigma} \cos\left[\frac{\pi}{2}(\sigma-\nu)\right] \Gamma\left(\frac{\sigma+\nu}{2}\right) \Gamma\left(\frac{\sigma-\nu}{2}\right) \\
&\qquad\quad \times\ {}_{p+2}F_q\left(a_1,\ldots,a_p,\frac{\sigma+\nu}{2},\frac{\sigma-\nu}{2};b_1,\ldots,b_q;-\frac{4\lambda}{y^2}\right) \\
&\qquad [y>0,\quad p\le q-1,\quad \operatorname{Re}\sigma > |\operatorname{Re}\nu|] \quad \text{ET II 119(55)}
\end{aligned}$$

4. $$\begin{aligned}
&\int_0^\infty x^{\sigma-1} \ {}_pF_q\left(a_1,\ldots,a_p;b_1,\ldots,b_q;-\lambda x^2\right) K_\nu(xy)\, dx \\
&\qquad = 2^{\sigma-2}y^{-\sigma} \Gamma\left(\frac{\sigma+\nu}{2}\right) \Gamma\left(\frac{\sigma-\nu}{2}\right) \ {}_{p+2}F_q\left(a_1,\ldots,a_p,\frac{\sigma+\nu}{2},\frac{\sigma-\nu}{2};b_1,\ldots,b_q;\frac{4\lambda}{y^2}\right) \\
&\qquad [\operatorname{Re}y>0,\quad p\le q-1,\quad \operatorname{Re}\sigma > |\operatorname{Re}\nu|] \quad \text{ET II 153(88)}
\end{aligned}$$

5. $$\begin{aligned}
&\int_0^\infty x^{2\rho} \ {}_pF_p\left(a_1,\ldots,a_p;b_1,\ldots,b_p;-\lambda x^2\right) J_\nu(xy)\, dx \\
&\qquad = \frac{2^{2\rho}\,\Gamma\left(b_1\right)\ldots\Gamma\left(b_p\right)}{y^{2\rho+1}\,\Gamma\left(a_1\right)\ldots\Gamma\left(a_p\right)}\, G^{p+1,1}_{p+1,p+2}\left( \frac{y^2}{4\lambda} \;\middle|\; \begin{matrix} 1, & b_1,\ldots,b_p \\ h, & a_1,\ldots,a_p, & k \end{matrix} \right) \\
&\qquad\qquad\qquad\qquad h = \tfrac{1}{2}+\rho+\tfrac{1}{2}\nu,\qquad k = \tfrac{1}{2}+\rho-\tfrac{1}{2}\nu \\
&\qquad [y>0,\quad \operatorname{Re}\lambda>0,\quad -1-\operatorname{Re}\nu < 2\operatorname{Re}\rho < \tfrac{1}{2}+2\operatorname{Re}a_r,\quad r=1,\ldots,p] \quad \text{ET II 91(18)}
\end{aligned}$$

6. $$\begin{aligned}
&\int_0^\infty x^{2\rho} \ {}_{m+1}F_m\left(a_1,\ldots,a_{m+1};b_1,\ldots,b_m;-\lambda^2 x^2\right) J_\nu(xy)\, dx \\
&\qquad = \frac{2^{2\rho}\,\Gamma\left(b_1\right)\ldots\Gamma\left(b_m\right) y^{-2\rho-1}}{\Gamma\left(a_1\right)\ldots\Gamma\left(a_{m+1}\right)}\, G^{m+2,1}_{m+1,m+3}\left( \frac{y^2}{4\lambda^2} \;\middle|\; \begin{matrix} 1, & b_1,\ldots,b_m \\ h, & a_1,\ldots,a_{m+1}, & k \end{matrix} \right) \\
&\qquad\qquad\qquad\qquad h = \tfrac{1}{2}+\rho+\tfrac{1}{2}\nu,\qquad k = \tfrac{1}{2}+\rho-\tfrac{1}{2}\nu, \\
&\qquad [y>0,\quad \operatorname{Re}\lambda>0,\quad \operatorname{Re}(2\rho+\nu)>-1,\quad \operatorname{Re}(\rho-a_r)<\tfrac{1}{4};\quad r=1,\ldots,m+1] \quad \text{ET II 91(19)}
\end{aligned}$$

7. $$\begin{aligned}
&\int_0^\infty x^{\delta} \ F\left(\alpha,\beta;\gamma;-\lambda^2 x^2\right) J_\nu(xy)\, dx \\
&\qquad = \frac{2^{\delta}\,\Gamma(\gamma)}{\Gamma(\alpha)\,\Gamma(\beta)} y^{-\delta-1}\, G^{22}_{24}\left( \frac{y^2}{4\lambda^2} \;\middle|\; \begin{matrix} 1-\alpha, & 1-\beta \\ \frac{1+\delta+\nu}{2}, & 0, & 1-\gamma, & \frac{1+\delta-\nu}{2} \end{matrix} \right) \\
&\qquad [y>0,\quad \operatorname{Re}\lambda>0,\quad -1-\operatorname{Re}\nu-2\min\left(\operatorname{Re}\alpha,\quad \operatorname{Re}\beta\right) < \operatorname{Re}\delta < -\tfrac{1}{2}] \quad \text{ET II 82(9)}
\end{aligned}$$

8. $$\begin{aligned}
&\int_0^\infty x^{\delta} \ F\left(\alpha,\beta;\gamma;-\lambda^2 x^2\right) J_\nu(xy)\, dx = \frac{2^{\delta}y^{-\delta-1}\,\Gamma(\gamma)}{\Gamma(\alpha)\,\Gamma(\beta)}\, G^{31}_{24}\left( \frac{y^2}{4\lambda^2} \;\middle|\; \begin{matrix} 1, & \gamma \\ \frac{1+\delta+\nu}{2}, & \alpha, & \beta, & \frac{1+\delta-\nu}{2} \end{matrix} \right) \\
&\qquad [y>0,\quad \operatorname{Re}\lambda>0,\quad -\operatorname{Re}\nu-1 < \operatorname{Re}\delta < 2\max\left(\operatorname{Re}\alpha,\quad \operatorname{Re}\beta\right)-\tfrac{1}{2}] \quad \text{ET II 81(6)}
\end{aligned}$$

9. $$\begin{aligned}
&\int_0^\infty x^{\nu+1} \ F\left(\alpha,\beta;\gamma;-\lambda^2 x^2\right) J_\nu(xy)\, dx = \frac{2^{\nu+1}\,\Gamma(\gamma)}{\Gamma(\alpha)\,\Gamma(\beta)} y^{-\nu-2}\, G^{30}_{13}\left( \frac{y^2}{4\lambda^2} \;\middle|\; \begin{matrix} \gamma \\ \nu+1, & \alpha, & \beta \end{matrix} \right) \\
&\qquad [y>0,\quad \operatorname{Re}\lambda>0,\quad -1 < \operatorname{Re}\nu < 2\max\left(\operatorname{Re}\alpha,\quad \operatorname{Re}\beta\right)-\tfrac{3}{2}] \quad \text{ET II 81(5)}
\end{aligned}$$
