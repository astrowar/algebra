# Bessel Functions
**708** ... **6.634**

**6.634** $$\int_0^\infty x e^{-\frac{x^2}{2a}} \left[ I_\nu(x) + I_{-\nu}(x) \right] K_\nu(x) \, dx = a e^a K_\nu(a) \qquad [\operatorname{Re} a > 0, \quad -1 < \operatorname{Re} \nu < 1]$$

ET II 371(49)

**6.635**

1. $$\int_0^\infty x^{-1} e^{-\frac{\alpha}{x}} J_\nu(\beta x) \, dx = 2 J_\nu\left(\sqrt{2\alpha\beta}\right) K_\nu\left(\sqrt{2\alpha\beta}\right)$$

$$[\operatorname{Re} \alpha > 0, \quad \beta > 0] \qquad \text{ET II 30(15)}$$

2. $$\int_0^\infty x^{-1} e^{-\frac{\alpha}{x}} Y_\nu(\beta x) \, dx = 2 Y_\nu\left(\sqrt{2\alpha\beta}\right) K_\nu\left(\sqrt{2\alpha\beta}\right)$$

$$[\operatorname{Re} \alpha > 0, \quad \beta > 0] \qquad \text{ET II 106(5)}$$

3. $$\int_0^\infty x^{-1} e^{-\frac{\alpha}{x} - \beta x} J_\nu(\gamma x) \, dx = 2 J_\nu\left\{ \sqrt{2\alpha} \left[ \sqrt{\beta^2 + \gamma^2} - \beta \right]^{\frac{1}{2}} \right\} K_\nu\left\{ \sqrt{2\alpha} \left[ \sqrt{\beta^2 + \gamma^2} + \beta \right]^{\frac{1}{2}} \right\}$$

$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \beta > 0, \quad \gamma > 0] \qquad \text{ET II 30(16)}$$

**6.636** $$\int_0^\infty x^{-\frac{1}{2}} e^{-\alpha \sqrt{x}} J_\nu(\beta x) \, dx = \frac{\sqrt{2}}{\sqrt{\pi \beta}} \Gamma\left(\nu + \frac{1}{2}\right) D_{-\nu - \frac{1}{2}}\left(2^{-\frac{1}{2}} \alpha e^{\frac{1}{4}\pi i} \beta^{-\frac{1}{2}}\right) D_{-\nu - \frac{1}{2}}\left(2^{-\frac{1}{2}} \alpha e^{-\frac{1}{4}\pi i} \beta^{-\frac{1}{2}}\right)$$

$$[\operatorname{Re} \alpha > 0, \quad \beta > 0, \quad \operatorname{Re} \nu > -\tfrac{1}{2}] \qquad \text{ET II 30(17)}$$

**6.637**

1. $$\begin{aligned} \int_0^\infty \left(\beta^2 + x^2\right)^{-\frac{1}{2}} \exp\left[ -\alpha \left(\beta^2 + x^2\right)^{\frac{1}{2}} \right] J_\nu(\gamma x) \, dx \\ = I_{\frac{1}{2}\nu}\left\{ \frac{1}{2}\beta \left[ (\alpha^2 + \gamma^2)^{\frac{1}{2}} - \alpha \right] \right\} K_{\frac{1}{2}\nu}\left\{ \frac{1}{2}\beta \left[ (\alpha^2 + \gamma^2)^{\frac{1}{2}} + \alpha \right] \right\} \end{aligned}$$

$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \beta > 0, \quad \gamma > 0, \quad \operatorname{Re} \nu > -1] \qquad \text{ET II 31(20)}$$

2. $$\begin{aligned} \int_0^\infty \left(\beta^2 + x^2\right)^{-\frac{1}{2}} \exp\left[ -\alpha \left(\beta^2 + x^2\right)^{\frac{1}{2}} \right] Y_\nu(\gamma x) \, dx \\ = -\sec\left(\frac{\nu\pi}{2}\right) K_{\frac{1}{2}\nu}\left\{ \frac{1}{2}\beta \left[ (\alpha^2 + \gamma^2)^{\frac{1}{2}} + \alpha \right] \right\} \\ \times \left( \frac{1}{\pi} K_{\frac{1}{2}\nu}\left\{ \frac{1}{2}\beta \left[ (\alpha^2 + \gamma^2)^{\frac{1}{2}} + \alpha \right] \right\} + \sin\left(\frac{\nu\pi}{2}\right) I_{\frac{1}{2}\nu}\left\{ \frac{1}{2}\beta \left[ (\alpha^2 + \gamma^2)^{\frac{1}{2}} - \alpha \right] \right\} \right) \end{aligned}$$

$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \beta > 0, \quad \gamma > 0, \quad |\operatorname{Re} \nu| < 1] \qquad \text{ET II 106(6)}$$

3. $$\begin{aligned} \int_0^\infty \left(x^2 + \beta^2\right)^{-\frac{1}{2}} \exp\left[ -\alpha \left(x^2 + \beta^2\right)^{\frac{1}{2}} \right] K_\nu(\gamma x) \, dx \\ = \frac{1}{2}\sec\left(\frac{\nu\pi}{2}\right) K_{\frac{1}{2}\nu}\left( \frac{1}{2}\beta \left[ \alpha + (\alpha^2 - \gamma^2)^{\frac{1}{2}} \right] \right) K_{\frac{1}{2}\nu}\left( \frac{1}{2}\beta \left[ \alpha - (\alpha^2 - \gamma^2)^{\frac{1}{2}} \right] \right) \end{aligned}$$

$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \beta > 0, \quad \operatorname{Re}(\gamma + \beta) > 0, \quad |\operatorname{Re} \nu| < 1] \qquad \text{ET II 132(26)}$$

**6.64 Combinations of Bessel functions of more complicated arguments, exponentials, and powers**

**6.641** $$\int_0^\infty \sqrt{x} e^{-\alpha x} J_{\pm\frac{1}{4}}\left(x^2\right) \, dx = \frac{\sqrt{\pi\alpha}}{4} \left[ \mathbf{H}_{\mp\frac{1}{4}}\left(\frac{\alpha^2}{4}\right) - Y_{\mp\frac{1}{4}}\left(\frac{\alpha^2}{4}\right) \right]$$

MI 42
