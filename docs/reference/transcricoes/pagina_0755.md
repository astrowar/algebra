# Bessel Functions
**706** ... **6.629**

**6.629**$^8$
$$\int_0^\infty x^{-1/2} e^{-x\alpha \cos\varphi \cos\psi}\, J_\mu (\alpha x \sin\varphi)\, J_\nu (\alpha x \sin\psi)\, dx$$
$$=\Gamma\left(\mu+\nu+\frac{1}{2}\right) \alpha^{-\frac{1}{2}} P^{-\mu}_{\nu-\frac{1}{2}} (\cos\varphi)\, P^{-\nu}_{\mu-\frac{1}{2}} (\cos\psi)$$
$$\left[\alpha>0,\quad 0<\varphi<\frac{\pi}{2},\quad 0<\psi<\frac{\pi}{2},\quad \operatorname{Re}(\mu+\nu)>-\frac{1}{2}\right] \quad \text{ET II 50(19)}$$

**6.631**

1. $$\int_0^\infty x^\mu e^{-\alpha x^2} J_\nu(\beta x)\, dx = \frac{\beta^\nu \Gamma\left(\frac{1}{2}\nu+\frac{1}{2}\mu+\frac{1}{2}\right)}{2^{\nu+1}\alpha^{\frac{1}{2}(\mu+\nu+1)}\Gamma(\nu+1)}\; {}_1F_1\left(\frac{\nu+\mu+1}{2};\ \nu+1;\ -\frac{\beta^2}{4\alpha}\right)$$

BU 8(15)

$$=\frac{\Gamma\left(\frac{1}{2}\nu+\frac{1}{2}\mu+\frac{1}{2}\right)}{\beta\alpha^{\frac{1}{2}\mu}\Gamma(\nu+1)} \exp\left(-\frac{\beta^2}{8\alpha}\right) M_{\frac{1}{2}\mu,\frac{1}{2}\nu}\left(\frac{\beta^2}{4\alpha}\right)$$

$$[\operatorname{Re}\alpha>0,\quad \operatorname{Re}(\mu+\nu)>-1]$$
EH II 50(22), ET II 30(14), BU 14(13b)

2. $$\int_0^\infty x^\mu e^{-\alpha x^2} Y_\nu(\beta x)\, dx$$
$$\begin{aligned} =-\alpha^{-\frac{1}{2}\mu}\beta^{-1} \sec\left(\frac{\nu-\mu}{2}\pi\right) \exp\left(-\frac{\beta^2}{8\alpha}\right) \\ \times \left\{ \frac{\Gamma\left(\frac{1}{2}+\frac{1}{2}\mu+\frac{1}{2}\nu\right)}{\Gamma(1+\nu)} \sin\left(\frac{\nu-\mu}{2}\pi\right) M_{\frac{1}{2}\mu,\frac{1}{2}\nu}\left(\frac{\beta^2}{4\alpha}\right) + W_{\frac{1}{2}\mu,\frac{1}{2}\nu}\left(\frac{\beta^2}{4\alpha}\right) \right\} \end{aligned}$$
$$[\operatorname{Re}\alpha>0,\quad \operatorname{Re}\mu>|\operatorname{Re}\nu|-1,\quad \beta>0] \quad \text{ET II 106(4)}$$

3. $$\int_0^\infty x^\mu e^{-\alpha x^2} K_\nu(\beta x)\, dx = \frac{1}{2}\alpha^{-\frac{1}{2}\mu}\beta^{-1} \Gamma\left(\frac{1+\nu+\mu}{2}\right) \Gamma\left(\frac{1-\nu+\mu}{2}\right) \exp\left(\frac{\beta^2}{8\alpha}\right) W_{-\frac{1}{2}\mu,\frac{1}{2}\nu}\left(\frac{\beta^2}{4\alpha}\right)$$
$$[\operatorname{Re}\mu>|\operatorname{Re}\nu|-1] \quad \text{ET II 132(25)}$$

4.$^{11}$ $$\int_0^\infty x^{\nu+1} e^{-\alpha x^2} J_\nu(\beta x)\, dx = \frac{\beta^\nu}{(2\alpha)^{\nu+1}} \exp\left(-\frac{\beta^2}{4\alpha}\right) \quad [\operatorname{Re}\alpha>0,\quad \operatorname{Re}\nu>-1]$$
WA 431(4), ET II 29(10)

5. $$\int_0^\infty x^{\nu-1} e^{-\alpha x^2} J_\nu(\beta x)\, dx = 2^{\nu-1}\beta^{-\nu} \left[1-\gamma\left(\nu,\ \frac{\beta^2}{4\alpha}\right)\right]$$
$$[\operatorname{Re}\alpha>0,\quad \operatorname{Re}\nu>0] \quad \text{ET II 30(11)}$$

6. $$\int_0^\infty x^{\nu+1} e^{\pm i\alpha x^2} J_\nu(\beta x)\, dx = \frac{\beta^\nu}{(2\alpha)^{\nu+1}} \exp\left[\pm i\left(\frac{\nu+1}{2}\pi-\frac{\beta^2}{4\alpha}\right)\right]$$
$$[\alpha>0,\quad -1<\operatorname{Re}\nu<\frac{1}{2},\quad \beta>0] \quad \text{ET II 30(12)}$$

7. $$\int_0^\infty x e^{-\alpha x^2} J_\nu(\beta x)\, dx = \frac{\sqrt{\pi}\,\beta}{8\alpha^{\frac{3}{2}}} \exp\left(-\frac{\beta^2}{8\alpha}\right) \left[I_{\frac{1}{2}\nu-\frac{1}{2}}\left(\frac{\beta^2}{8\alpha}\right) - I_{\frac{1}{2}\nu+\frac{1}{2}}\left(\frac{\beta^2}{8\alpha}\right)\right]$$
$$[\operatorname{Re}\alpha>0,\quad \operatorname{Re}\nu>-2] \quad \text{ET II 29(9)}$$
