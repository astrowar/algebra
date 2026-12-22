# Bessel functions and exponentials
**695** ... **6.611**

2. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, Y_\nu(\beta x)\, dx &= \left(\alpha^2+\beta^2\right)^{-\frac{1}{2}} \operatorname{cosec}(\nu\pi) \\ &\quad \times \left\{ \beta^\nu \left[ \left(\alpha^2+\beta^2\right)^{\frac{1}{2}} + \alpha \right]^{-\nu} \cos(\nu\pi) - \beta^{-\nu} \left[ \left(\alpha^2+\beta^2\right)^{\frac{1}{2}} + \alpha \right]^\nu \right\} \\ &\quad \left[ \operatorname{Re}\alpha > 0,\quad \beta > 0,\quad |\operatorname{Re}\nu| < 1 \right] \quad \text{MO 179, ET II 105(1)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, K_\nu(\beta x)\, dx &= \frac{\pi}{\beta \sin(\nu\pi)}\, \frac{\sin(\nu\theta)}{\sin\theta} \\ &\quad \left[ \cos\theta = \frac{\alpha}{\beta};\quad \theta \to \frac{\pi}{2} \quad \text{for } \beta \to \infty \right] \quad \text{ET II 131(22)} \\ &= \frac{\pi \operatorname{cosec}(\nu\pi)}{2\sqrt{\alpha^2-\beta^2}} \left[ \beta^{-\nu} \left( \alpha + \sqrt{\alpha^2-\beta^2} \right)^\nu - \beta^\nu \left( \sqrt{\alpha^2-\beta^2} + \alpha \right)^{-\nu} \right] \\ &\quad \left[ |\operatorname{Re}\nu| < 1,\quad \operatorname{Re}(\alpha+\beta) > 0 \right] \\ &\quad \text{ET I 197(24), MO 180} \end{aligned}$$

4.$^{8}$ $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, I_\nu(\beta x)\, dx &= \frac{\beta^{-\nu} \left[ \alpha - \sqrt{\alpha^2-\beta^2} \right]^\nu}{\sqrt{\alpha^2-\beta^2}} \quad \left[ \operatorname{Re}\nu > -1,\quad \operatorname{Re}\alpha > |\operatorname{Re}\beta| \right] \\ &\quad \text{MO 180, ET I 195(1)} \end{aligned}$$

5. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, H_\nu^{(1,2)}(\beta x)\, dx &= \frac{\left( \sqrt{\alpha^2+\beta^2} - \alpha \right)^\nu}{\beta^\nu \sqrt{\alpha^2+\beta^2}} \left\{ 1 \pm \frac{i}{\sin(\nu\pi)} \left[ \cos(\nu\pi) - \frac{\left( \alpha + \sqrt{\alpha^2+\beta^2} \right)^{2\nu}}{\beta^{2\nu}} \right] \right\} \\ &\quad \left[ -1 < \operatorname{Re}\nu < 1;\ \text{a plus sign corresponds to the function } H_\nu^{(1)},\ \text{a minus sign to the function } H_\nu^{(2)} \right] \\ &\quad \text{MO 180, ET I 188(54, 55)} \end{aligned}$$

6. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, H_0^{(1)}(\beta x)\, dx &= \frac{1}{\sqrt{\alpha^2+\beta^2}} \left\{ 1 - \frac{2i}{\pi} \ln \left[ \frac{\alpha}{\beta} + \sqrt{1 + \left( \frac{\alpha}{\beta} \right)^2} \right] \right\} \\ &\quad \left[ \operatorname{Re}\alpha > |\operatorname{Im}\beta| \right] \quad \text{MO 180, ET I 188(53)} \end{aligned}$$

7. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, H_0^{(2)}(\beta x)\, dx &= \frac{1}{\sqrt{\alpha^2+\beta^2}} \left\{ 1 + \frac{2i}{\pi} \ln \left[ \frac{\alpha}{\beta} + \sqrt{1 + \left( \frac{\alpha}{\beta} \right)^2} \right] \right\} \\ &\quad \left[ \operatorname{Re}\alpha > |\operatorname{Im}\beta| \right] \quad \text{MO 180, ET I 188(53)} \end{aligned}$$

8. $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, Y_0(\beta x)\, dx &= \frac{-2}{\pi \sqrt{\alpha^2+\beta^2}} \ln \frac{\alpha + \sqrt{\alpha^2+\beta^2}}{\beta} \\ &\quad \left[ \operatorname{Re}\alpha > |\operatorname{Im}\beta| \right] \quad \text{MO 47, ET I 187(44)} \end{aligned}$$

9.$^{11}$ $$\begin{aligned} \int_0^\infty e^{-\alpha x}\, K_0(\beta x)\, dx &= \frac{\arccos \frac{\alpha}{\beta}}{\sqrt{\beta^2-\alpha^2}} \quad \left[ \operatorname{Re}(\alpha+\beta) > 0 \right] \quad \text{WA 424, ET II 131(22)} \\ &= \frac{1}{\sqrt{\alpha^2-\beta^2}} \ln \left( \frac{\alpha}{\beta} + \sqrt{\frac{\alpha^2}{\beta^2} - 1} \right) \quad \left[ \operatorname{Re}(\alpha+\beta) > 0 \right] \\ &\quad \text{MO 48} \end{aligned}$$
