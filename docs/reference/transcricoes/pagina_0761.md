# Bessel Functions
**712** ... **6.652**

4. $$\begin{aligned}
\int_0^\infty x^{2\mu+\nu+1} e^{-\frac{1}{4}\alpha^2 x^2} K_\mu\left(\frac{1}{4}\alpha^2 x^2\right) J_\nu(\beta x)\, dx \\
= \sqrt{\pi} 2^\mu \alpha^{-2\mu-2\nu-2} \beta^\nu \frac{\Gamma(1+2\mu+\nu)}{\Gamma\left(\mu+\nu+\frac{3}{2}\right)} {}_1F_1\left(1+2\mu+\nu;\ \mu+\nu+\frac{3}{2};\ -\frac{\beta^2}{2\alpha^2}\right) \\
\left[|\arg \alpha| < \frac{1}{4}\pi, \quad \operatorname{Re} \nu > -1, \quad \operatorname{Re}(2\mu+\nu) > -1, \quad \beta > 0\right] \quad \text{ET II 69(13)}
\end{aligned}$$

5. $$\begin{aligned}
\int_0^\infty x^{2\mu+\nu+1} e^{-\frac{1}{2}\alpha x^2} I_\mu\left(\frac{1}{2}\alpha x^2\right) K_\nu(\beta x)\, dx \\
= \frac{2^{\mu-\frac{1}{2}}}{\sqrt{\pi}} \beta^{-\mu-\frac{3}{2}} \alpha^{-\frac{1}{2}\mu-\frac{1}{2}\nu-\frac{1}{4}} \Gamma(2\mu+\nu+1)\, \Gamma\left(\mu+\frac{1}{2}\right) \exp\left(\frac{\beta^2}{8\alpha}\right) W_{k,m}\left(\frac{\beta^2}{4\alpha}\right) \\
2k = -3\mu-\nu-\frac{1}{2}, \quad 2m = \mu+\nu+\frac{1}{2} \\
\left[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \mu > -\frac{1}{2}, \quad \operatorname{Re}(2\mu+\nu) > -1\right] \quad \text{ET II 146(53)}
\end{aligned}$$

6. $$\begin{aligned}
\int_0^\infty x e^{-\frac{1}{4}\alpha x^2} J_{\frac{1}{2}\nu}\left(\frac{1}{4}\beta x^2\right) J_\nu(\gamma x)\, dx = 2\left(\alpha^2+\beta^2\right)^{-\frac{1}{2}} \exp\left(-\frac{\alpha\gamma^2}{\alpha^2+\beta^2}\right) J_{\frac{1}{2}\nu}\left(\frac{\beta\gamma^2}{\alpha^2+\beta^2}\right) \\
\left[\gamma > 0, \quad \operatorname{Re} \alpha > |\operatorname{Im} \beta|, \quad \operatorname{Re} \nu > -1\right] \\
\text{ET II 56(2)}
\end{aligned}$$

7. $$\begin{aligned}
\int_0^\infty x e^{-\frac{1}{4}\alpha x^2} I_{\frac{1}{2}\nu}\left(\frac{1}{4}\alpha x^2\right) J_\nu(\beta x)\, dx = \left(\frac{1}{2}\pi\alpha\right)^{-\frac{1}{2}} \beta^{-1} \exp\left(-\frac{\beta^2}{2\alpha}\right) \\
\left[\operatorname{Re} \alpha > 0, \quad \beta > 0, \quad \operatorname{Re} \nu > -1\right] \\
\text{ET II 67(3)}
\end{aligned}$$

8. $$\begin{aligned}
\int_0^\infty x^{1-\nu} e^{-\frac{1}{4}\alpha^2 x^2} I_\nu\left(\frac{1}{4}\alpha^2 x^2\right) J_\nu(\beta x)\, dx = \sqrt{\frac{2}{\pi}} \frac{\beta^{\nu-1}}{\alpha} \exp\left(-\frac{\beta^2}{4\alpha^2}\right) D_{-2\nu}\left(\frac{\beta}{\alpha}\right) \\
\left[|\arg \alpha| < \frac{1}{4}\pi, \quad \beta > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}\right] \\
\text{ET II 67(1)}
\end{aligned}$$

9. $$\begin{aligned}
\int_0^\infty x^{-\nu-1} e^{-\frac{1}{4}\alpha^2 x^2} I_{\nu+1}\left(\frac{1}{4}\alpha^2 x^2\right) J_\nu(\beta x)\, dx = \sqrt{\frac{2}{\pi}} \beta^\nu \exp\left(-\frac{\beta^2}{4\alpha^2}\right) D_{-2\nu-3}\left(\frac{\beta}{\alpha}\right) \\
\left[|\arg \alpha| < \frac{1}{4}\pi, \quad \operatorname{Re} \nu > -1, \quad \beta > 0\right] \\
\text{ET II 67(2)}
\end{aligned}$$

**6.652** $$\begin{aligned}
\int_0^\infty x^{2\nu} e^{-\left(\frac{x^2}{8}+\alpha x\right)} I_\nu\left(\frac{x^2}{8}\right)\, dx = \frac{\Gamma(4\nu+1)}{2^{4\nu}\, \Gamma(\nu+1)} \frac{e^{\frac{\alpha^2}{2}}}{\alpha^{\nu+1}}\, W_{-\frac{3}{2}\nu,\,\frac{1}{2}\nu}\left(\alpha^2\right) \\
\left[\operatorname{Re}\left(\nu+\frac{1}{4}\right) > 0\right] \quad \text{MI 45}
\end{aligned}$$

**6.653**

1. $$\begin{aligned}
\int_0^\infty \exp\left[-\frac{1}{2}x - \frac{1}{2x}\left(a^2+b^2\right)\right] I_\nu\left(\frac{ab}{x}\right) \frac{dx}{x} = 2\, I_\nu(a)\, K_\nu(b) \quad [0 < a < b] \\
= 2\, K_\nu(a)\, I_\nu(b) \quad [0 < b < a] \\
\left[\operatorname{Re} \nu > -1\right] \quad \text{WA 482(2)a, EH II 53(37), WA 482(3)a}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty \exp\left[-\frac{1}{2}x - \frac{1}{2x}\left(z^2+w^2\right)\right] K_\nu\left(\frac{zw}{x}\right) \frac{dx}{x} = 2\, K_\nu(z)\, K_\nu(w) \\
\left[|\arg z| < \pi, \quad |\arg w| < \pi, \quad \arg(z+w)\right] < \frac{1}{4}\pi \quad \text{WA 483(1), EH II 53(36)}
\end{aligned}$$
