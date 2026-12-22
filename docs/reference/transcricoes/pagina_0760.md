# Bessel and exponential functions and powers
**711** ... **6.651**

**6.649**

1. $$\int_0^\infty K_{\mu-\nu}\,(2z\sinh x)\,e^{(\nu+\mu)x}\,dx = \frac{\pi^2}{4\sin[(\nu-\mu)\pi]}\,[J_\nu(z)\,Y_\mu(z) - J_\mu(z)\,Y_\nu(z)]$$
$$[\operatorname{Re}z>0,\quad -1<\operatorname{Re}(\nu-\mu)<1]$$ MO 44

2. $$\int_0^\infty J_{\nu+\mu}\,(2x\sinh t)\,e^{(\nu-\mu)t}\,dt = K_\nu(x)\,I_\mu(x)$$
$$[\operatorname{Re}(\nu-\mu)<\tfrac{3}{2},\quad \operatorname{Re}(\nu+\mu)>-1,\quad x>0]$$ EH II 97(68)

3. $$\int_0^\infty Y_{\nu-\mu}\,(2x\sinh t)\,e^{-(\nu+\mu)t}\,dt = \frac{1}{\sin[\pi(\mu-\nu)]}\,\{I_\mu(x)\,K_\nu(x) - \cos[(\nu-\mu)\pi]\,I_\nu(x)\,K_\mu(x)\}$$
$$[|\operatorname{Re}(\nu-\mu)|<1,\quad \operatorname{Re}(\nu+\mu)>-\tfrac{1}{2},\quad x>0]$$ EH II 97(73)

4. $$\int_0^\infty K_0\,(2z\sinh x)\,e^{-2\nu x}\,dx = -\frac{\pi}{4}\left\{J_\nu(z)\frac{\partial\,Y_\nu(z)}{\partial\nu} - Y_\nu(z)\frac{\partial\,J_\nu(z)}{\partial\nu}\right\}$$

**6.65 Combinations of Bessel and exponential functions of more complicated arguments and powers**

**6.651**

1. $$\begin{aligned}\int_0^\infty x^{\lambda+\frac{1}{2}}e^{-\frac{1}{4}\alpha^2x^2}\,I_\mu\left(\tfrac{1}{4}\alpha^2x^2\right)J_\nu(\beta x)\,dx\\ = \frac{1}{\sqrt{2\pi}}\,2^{\lambda+1}\beta^{-\lambda-\frac{3}{2}}\,G_{23}^{21}\left(\frac{\beta^2}{2\alpha^2}\ \middle|\ \begin{matrix}1-\mu,\,1+\mu\\ h,\,\frac{1}{2},\,k\end{matrix}\right)\end{aligned}$$
$$h=\tfrac{3}{4}+\tfrac{1}{2}\lambda+\tfrac{1}{2}\nu,\quad k=\tfrac{3}{4}+\tfrac{1}{2}\lambda-\tfrac{1}{2}\nu$$
$$[|\arg\alpha|<\tfrac{\pi}{4},\quad \beta>0,\quad -\tfrac{3}{2}-\operatorname{Re}(2\mu+\nu)<\operatorname{Re}\lambda<0]$$ ET II 68(8)

2. $$\begin{aligned}\int_0^\infty x^{\lambda+\frac{1}{2}}e^{-\frac{1}{4}\alpha^2x^2}\,K_\mu\left(\tfrac{1}{4}\alpha^2x^2\right)J_\nu(\beta x)\,dx\\ = \sqrt{\frac{\pi}{2}}\,2^{\lambda+1}\beta^{-\lambda-\frac{3}{2}}\,G_{23}^{12}\left(\frac{\beta^2}{2\alpha^2}\ \middle|\ \begin{matrix}1-\mu,\,1+\mu\\ h,\,\frac{1}{2},\,k\end{matrix}\right)\end{aligned}$$
$$h=\tfrac{3}{4}+\tfrac{1}{2}\lambda+\tfrac{1}{2}\nu,\quad k=\tfrac{3}{4}+\tfrac{1}{2}\lambda-\tfrac{1}{2}\nu$$
$$[|\arg\alpha|<\tfrac{\pi}{4},\quad \operatorname{Re}(\lambda+\nu\pm2\mu)>-\tfrac{3}{2}]$$ ET II 69(15)

3. $$\begin{aligned}\int_0^\infty x^{2\mu-\nu+1}e^{-\frac{1}{4}\alpha x^2}\,I_\mu\left(\tfrac{1}{4}\alpha x^2\right)J_\nu(\beta x)\,dx\\ = 2^{\mu-\nu+\frac{1}{2}}(\pi\alpha)^{-\frac{1}{2}}\,\Gamma\left(\tfrac{1}{2}+\mu\right)\,\frac{\beta^{\nu-2\mu-1}}{\Gamma\left(\tfrac{1}{2}-\mu+\nu\right)}\;{}_1F_1\left(\tfrac{1}{2}+\mu;\,\tfrac{1}{2}-\mu+\nu;\,-\frac{\beta^2}{2\alpha}\right)\end{aligned}$$
$$[\operatorname{Re}\alpha>0,\quad \beta>0,\quad \operatorname{Re}\nu>2\operatorname{Re}\mu+\tfrac{1}{2}>-\tfrac{1}{2}]$$ ET II 68(6)
