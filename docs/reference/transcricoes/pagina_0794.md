# Combinations of Bessel, trigonometric, and exponential functions and powers
**745** ... **6.755**

6. $$\begin{aligned} \int_0^\infty x^\nu e^{-a x \cos\varphi \cos\psi} \cos\left(a x \sin\psi\right) J_\nu\left(a x \sin\varphi\right) dx \\ = 2^\nu \frac{\Gamma\left(\nu + \frac{1}{2}\right)}{\sqrt{\pi}} a^{-\nu-1} (\sin\varphi)^\nu \left(\cos^2\psi + \sin^2\psi \cos^2\varphi\right)^{-\nu-\frac{1}{2}} \cos\left[\left(\nu + \frac{1}{2}\right)\beta\right] \\ \tan\frac{\beta}{2} = \tan\psi \cos\varphi \qquad \left[a > 0, \quad 0 < \varphi, \quad \psi < \frac{\pi}{2}, \quad \operatorname{Re}\nu > -\frac{1}{2}\right] \qquad \text{ET II 38(37)} \end{aligned}$$

**6.754**

1. $$\int_0^\infty e^{-x^2} \sin(bx) I_0\left(x^2\right) dx = \frac{\sqrt{\pi}}{2^{3/2}} e^{-\frac{b^2}{8}} I_0\left(\frac{b^2}{8}\right) \qquad [b > 0] \qquad \text{ET I 108(9)}$$

2. $$\begin{aligned} \int_0^\infty e^{-ax} \cos\left(x^2\right) J_0\left(x^2\right) dx = \frac{1}{4}\sqrt{\frac{\pi}{2}} \left[ J_0\left(\frac{a^2}{16}\right) \cos\left(\frac{a^2}{16} - \frac{\pi}{4}\right) - Y_0\left(\frac{a^2}{16}\right) \cos\left(\frac{a^2}{16} + \frac{\pi}{4}\right) \right] \\ [a > 0] \qquad \text{MI 42} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty e^{-ax} \sin\left(x^2\right) J_0\left(x^2\right) dx = \frac{1}{4}\sqrt{\frac{\pi}{2}} \left[ J_0\left(\frac{a^2}{16}\right) \sin\left(\frac{a^2}{16} - \frac{\pi}{4}\right) - Y_0\left(\frac{a^2}{16}\right) \sin\left(\frac{a^2}{16} + \frac{\pi}{4}\right) \right] \\ [a > 0] \qquad \text{MI 42} \end{aligned}$$

**6.755**

1. $$\begin{aligned} \int_0^\infty x^{-\nu} e^{-x} \sin\left(4a\sqrt{x}\right) I_\nu(x) \, dx = \left(2^{3/2}a\right)^{\nu-1} e^{-a^2} W_{\frac{1}{2}-\frac{3}{2}\nu, \frac{1}{2}-\frac{1}{2}\nu}\left(2a^2\right) \\ [a > 0, \quad \operatorname{Re}\nu > 0] \qquad \text{ET II 366(14)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x^{-\nu-\frac{1}{2}} e^{-x} \cos\left(4a\sqrt{x}\right) I_\nu(x) \, dx = 2^{\frac{3}{2}\nu-1} a^{\nu-1} e^{-a^2} W_{-\frac{3}{2}\nu, \frac{1}{2}\nu}\left(2a^2\right) \\ [a > 0, \quad \operatorname{Re}\nu > -\frac{1}{2}] \qquad \text{ET II 366(16)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty x^{-\nu} e^{x} \sin\left(4a\sqrt{x}\right) K_\nu(x) \, dx = \left(2^{3/2}a\right)^{\nu-1} \pi \frac{\Gamma\left(\frac{3}{2}-2\nu\right)}{\Gamma\left(\frac{1}{2}+\nu\right)} e^{a^2} W_{\frac{3}{2}\nu-\frac{1}{2}, \frac{1}{2}-\frac{1}{2}\nu}\left(2a^2\right) \\ [a > 0, \quad 0 < \operatorname{Re}\nu < \frac{3}{4}] \qquad \text{ET II 369(38)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty x^{-\nu-\frac{1}{2}} e^{x} \cos\left(4a\sqrt{x}\right) K_\nu(x) \, dx = 2^{\frac{3}{2}\nu-1} \pi a^{\nu-1} \frac{\Gamma\left(\frac{1}{2}-2\nu\right)}{\Gamma\left(\frac{1}{2}+\nu\right)} e^{a^2} W_{\frac{3}{2}\nu, -\frac{1}{2}\nu}\left(2a^2\right) \\ [a > 0, \quad -\frac{1}{2} < \operatorname{Re}\nu < \frac{1}{4}] \qquad \text{ET II 369(42)} \end{aligned}$$

5. $$\begin{aligned} \int_0^\infty x^{\varrho-\frac{3}{2}} e^{-x} \sin\left(4a\sqrt{x}\right) K_\nu(x) \, dx = \frac{\sqrt{\pi} a \, \Gamma(\varrho+\nu) \Gamma(\varrho-\nu)}{2^{\varrho-2} \Gamma\left(\varrho+\frac{1}{2}\right)} \, _2F_2\left(\varrho+\nu, \varrho-\nu; \frac{3}{2}, \varrho+\frac{1}{2}; -2a^2\right) \\ [\operatorname{Re}\varrho > |\operatorname{Re}\nu|] \qquad \text{ET II 369(39)} \end{aligned}$$

6. $$\begin{aligned} \int_0^\infty x^{\varrho-1} e^{-x} \cos\left(4a\sqrt{x}\right) K_\nu(x) \, dx = \frac{\sqrt{\pi} \, \Gamma(\varrho+\nu) \Gamma(\varrho-\nu)}{2^\varrho \Gamma\left(\varrho+\frac{1}{2}\right)} \, _2F_2\left(\varrho+\nu, \varrho-\nu; \frac{1}{2}, \varrho+\frac{1}{2}; -2a^2\right) \\ [\operatorname{Re}\varrho > |\operatorname{Re}\nu|] \qquad \text{ET II 370(43)} \end{aligned}$$

7. $$\begin{aligned} \int_0^\infty x^{-1/2} e^{-x} \cos\left(4a\sqrt{x}\right) I_0(x) \, dx = \frac{1}{\sqrt{2\pi}} e^{-a^2} K_0\left(a^2\right) \\ [a > 0] \qquad \text{ET II 366(15)} \end{aligned}$$
