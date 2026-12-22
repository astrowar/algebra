# Bessel Functions
**704** ... **6.626**

6. $$\int_1^\infty x^{-\lambda}(x-1)^{\mu-1}e^{-\alpha x}\,I_\nu(\alpha x)\,dx=\frac{(2\alpha)^\lambda\,\Gamma(\mu)}{\sqrt{\pi}}\,G_{23}^{21}\left(2\alpha\left|\begin{matrix}\frac12-\lambda,\ 0\\[2pt] -\mu,\ \nu-\lambda,\ -\nu-\lambda\end{matrix}\right.\right)$$
$$[0<\operatorname{Re}\mu<\tfrac12+\operatorname{Re}\lambda,\quad \operatorname{Re}\alpha>0]\qquad\text{ET II 207(50)a}$$

7. $$\int_1^\infty x^{-\lambda}(x-1)^{\mu-1}e^{-\alpha x}\,K_\nu(\alpha x)\,dx=\Gamma(\mu)\sqrt{\pi}\,(2\alpha)^\lambda\,G_{23}^{30}\left(2\alpha\left|\begin{matrix}0,\ \frac12-\lambda\\[2pt] -\mu,\ \nu-\lambda,\ -\nu-\lambda\end{matrix}\right.\right)$$
$$[\operatorname{Re}\mu>0,\quad \operatorname{Re}\alpha>0]\qquad\text{ET II 208(55)a}$$

8. $$\begin{aligned}\int_1^\infty x^{-\nu}(x-1)^{\mu-1}e^{-\alpha x}\,I_\nu(\alpha x)\,dx&=\frac{(2\alpha)^{\nu-\mu}\,\Gamma\left(\frac12-\mu+\nu\right)\Gamma(\mu)}{\sqrt{\pi}\,\Gamma(1-\mu+2\nu)}\\&\quad\times\,{}_1F_1\left(\frac12-\mu+\nu;\,1-\mu+2\nu;\,-2\alpha\right)\end{aligned}$$
$$[0<\operatorname{Re}\mu<\tfrac12+\operatorname{Re}\nu,\quad \operatorname{Re}\alpha>0]\qquad\text{ET II 207(49)a}$$

9. $$\int_1^\infty x^{-\nu}(x-1)^{\mu-1}e^{-\alpha x}\,K_\nu(\alpha x)\,dx=\sqrt{\pi}\,\Gamma(\mu)\,(2\alpha)^{-\frac12\mu-\frac12}\,e^{-\alpha}\,W_{-\frac12\mu,\ \nu-\frac12\mu}(2\alpha)$$
$$[\operatorname{Re}\mu>0,\quad \operatorname{Re}\alpha>0]\qquad\text{ET II 208(53)a}$$

10. $$\int_1^\infty x^{-\mu-\frac12}(x-1)^{\mu-1}e^{-\alpha x}\,K_\nu(\alpha x)\,dx=\sqrt{\pi}\,\Gamma(\mu)\,(2\alpha)^{-\frac12}\,e^{-\alpha}\,W_{-\mu,\nu}(2\alpha)$$
$$[\operatorname{Re}\mu>0,\quad \operatorname{Re}\alpha>0]\qquad\text{ET II 207(51)a}$$

11.$^{3}$ $$\int_{-1}^1\left(1-x^2\right)^{-1/2}x e^{-ax}\,I_1\left(b\sqrt{1-x^2}\right)dx=\frac2b\left\{\sinh a-a\left(a^2+b^2\right)^{-1/2}\sinh\sqrt{a^2+b^2}\right\}$$
$$[a>0,\quad b>0]$$

**6.626**

1.$^{11}$ $$\begin{aligned}\int_0^\infty x^{\lambda-1}e^{-\alpha x}\,J_\mu(\beta x)\,J_\nu(\gamma x)\,dx&=\frac{\beta^\mu\gamma^\nu}{\Gamma(\nu+1)}\,2^{-\nu-\mu}\alpha^{-\lambda-\mu-\nu}\sum_{m=0}^\infty\frac{\Gamma(\lambda+\mu+\nu+2m)}{m!\,\Gamma(\mu+m+1)}\\&\quad\times\,F\left(-m,-\mu-m;\,\nu+1;\,\frac{\gamma^2}{\beta^2}\right)\left(-\frac{\beta^2}{4\alpha^2}\right)^m\end{aligned}$$
$$[\operatorname{Re}(\lambda+\mu+\nu)>0,\quad \operatorname{Re}(\alpha\pm i\beta\pm i\gamma)>1]\qquad\text{EH II 48(15)}$$

2. $$\begin{aligned}\int_0^\infty e^{-2\alpha x}\,J_\nu(\beta x)\,J_\mu(\beta x)\,x^{\nu+\mu}\,dx&=\frac{\Gamma\left(\nu+\mu+\frac12\right)\beta^{\nu+\mu}}{\sqrt{\pi^3}}\\&\quad\times\int_0^{\frac{\pi}{2}}\frac{\cos^{\nu+\mu}\varphi\,\cos(\nu-\mu)\varphi}{\left(\alpha^2+\beta^2\cos^2\varphi\right)^{\nu+\mu}\sqrt{\alpha^2+\beta^2\cos^2\varphi}}\,d\varphi\end{aligned}$$
$$[\operatorname{Re}\alpha>|\operatorname{Im}\beta|,\quad \operatorname{Re}(\nu+\mu)>-\tfrac12]\qquad\text{WA 427(1)}$$

3. $$\int_0^\infty e^{-2\alpha x}\,J_0(\beta x)\,J_1(\beta x)\,x\,dx=\frac{\boldsymbol{K}\left(\frac{\beta}{\sqrt{\alpha^2+\beta^2}}\right)-\boldsymbol{E}\left(\frac{\beta}{\sqrt{\alpha^2+\beta^2}}\right)}{2\pi\beta\sqrt{\alpha^2+\beta^2}}\qquad\text{WA 427(2)}$$

4. $$\int_0^\infty e^{-2\alpha x}\,I_0(\beta x)\,I_1(\beta x)\,x\,dx=\frac{1}{2\pi\beta}\left\{\frac{\alpha}{\alpha^2-\beta^2}\,\boldsymbol{E}\left(\frac{\beta}{\alpha}\right)-\frac{1}{\alpha}\,\boldsymbol{K}\left(\frac{\beta}{\alpha}\right)\right\}$$
$$[\operatorname{Re}\alpha>\operatorname{Re}\beta]\qquad\text{WA 428(5)}$$
