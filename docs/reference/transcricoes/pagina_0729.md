# Bessel Functions
**680** ... **6.567**

2. $$\begin{aligned} \int_0^1 x^{\nu+1} \left(1-x^2\right)^{\mu} Y_\nu(bx) \, dx \\ = b^{-(\mu+1)} \left[2^{\mu} \, \Gamma(\mu+1) \, Y_{\mu+\nu+1}(b) + 2^{\nu+1}\pi^{-1} \, \Gamma(\nu+1) \, S_{\mu-\nu,\mu+\nu+1}(b)\right] \\ [b > 0, \quad \operatorname{Re} \mu > -1, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 103(35)a} \end{aligned}$$

3. $$\int_0^1 x^{1-\nu} \left(1-x^2\right)^{\mu} J_\nu(bx) \, dx = \frac{2^{1-\nu} S_{\nu+\mu,\mu-\nu+1}(b)}{b^{\mu+1} \Gamma(\nu)} \quad [b > 0, \quad \operatorname{Re} \mu > -1] \quad \text{ET II 25(31)a}$$

4. $$\begin{aligned} \int_0^1 x^{1-\nu} \left(1-x^2\right)^{\mu} Y_\nu(bx) \, dx &= b^{-(\mu+1)} \left[2^{1-\nu}\pi^{-1} \cos(\nu\pi) \, \Gamma(1-\nu)\right. \\ &\quad \left. \times S_{\mu+\nu,\mu-\nu+1}(b) - 2^{\mu} \operatorname{cosec}(\nu\pi) \, \Gamma(\mu+1) \, J_{\mu-\nu+1}(b)\right] \\ &\quad [b > 0, \quad \operatorname{Re} \mu > -1, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 104(37)a} \end{aligned}$$

5. $$\begin{aligned} \int_0^1 x^{1-\nu} \left(1-x^2\right)^{\mu} K_\nu(bx) \, dx &= 2^{-\nu-2} b^{\nu} (\mu+1)^{-1} \Gamma(-\nu) \, {}_1F_2\left(1; \nu+1, \mu+2; \frac{b^2}{4}\right) \\ &\quad + \pi 2^{\mu-1} b^{-(\mu+1)} \operatorname{cosec}(\nu\pi) \, \Gamma(\mu+1) \, I_{\mu-\nu+1}(b) \\ &\quad [\operatorname{Re} \mu > -1, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 129(12)a} \end{aligned}$$

6. $$\int_0^1 x^{1-\nu} J_\nu(bx) \frac{dx}{\sqrt{1-x^2}} = \sqrt{\frac{\pi}{2b}} \mathbf{H}_{\nu-\frac{1}{2}}(b) \quad [b > 0] \quad \text{ET II 24(24)a}$$

7. $$\begin{aligned} \int_0^1 x^{1+\nu} Y_\nu(bx) \frac{dx}{\sqrt{1-x^2}} &= \sqrt{\frac{\pi}{2b}} \operatorname{cosec}(\nu\pi) \left[\cos(\nu\pi) \, J_{\nu+\frac{1}{2}}(b) - \mathbf{H}_{-\nu-\frac{1}{2}}(b)\right] \\ &\quad [b > 0, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 102(28)a} \end{aligned}$$

8. $$\begin{aligned} \int_0^1 x^{1-\nu} Y_\nu(bx) \frac{dx}{\sqrt{1-x^2}} &= \sqrt{\frac{\pi}{2b}} \left\{\cot(\nu\pi) \left[\mathbf{H}_{\nu-\frac{1}{2}}(b) - Y_{\nu-\frac{1}{2}}(b)\right] - J_{\nu-\frac{1}{2}}(b)\right\} \\ &\quad [b > 0, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 102(30)a} \end{aligned}$$

9. $$\begin{aligned} \int_0^1 x^{\nu} \left(1-x^2\right)^{\nu-\frac{1}{2}} J_\nu(bx) \, dx &= 2^{\nu-1} \sqrt{\pi} b^{-\nu} \Gamma\left(\nu+\frac{1}{2}\right) \left[J_\nu\left(\frac{b}{2}\right)\right]^2 \\ &\quad [b > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}] \quad \text{ET II 24(25)a} \end{aligned}$$

10. $$\begin{aligned} \int_0^1 x^{\nu} \left(1-x^2\right)^{\nu-\frac{1}{2}} Y_\nu(bx) \, dx &= 2^{\nu-1} \sqrt{\pi} b^{-\nu} \Gamma\left(\nu+\frac{1}{2}\right) J_\nu\left(\frac{b}{2}\right) Y_\nu\left(\frac{b}{2}\right) \\ &\quad [b > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}] \quad \text{ET II 102(31)a} \end{aligned}$$

11. $$\begin{aligned} \int_0^1 x^{\nu} \left(1-x^2\right)^{\nu-\frac{1}{2}} K_\nu(bx) \, dx &= 2^{\nu-1} \sqrt{\pi} b^{-\nu} \Gamma\left(\nu+\frac{1}{2}\right) I_\nu\left(\frac{b}{2}\right) K_\nu\left(\frac{b}{2}\right) \\ &\quad [\operatorname{Re} \nu > -\frac{1}{2}] \quad \text{ET II 129(10)a} \end{aligned}$$

12. $$\int_0^1 x^{\nu} \left(1-x^2\right)^{\nu-\frac{1}{2}} I_\nu(bx) \, dx = 2^{-\nu-1} \sqrt{\pi} b^{-\nu} \Gamma\left(\nu+\frac{1}{2}\right) \left[I_\nu\left(\frac{b}{2}\right)\right]^2 \quad \text{ET II 365(5)a}$$

13. $$\begin{aligned} \int_0^1 x^{\nu+1} \left(1-x^2\right)^{-\nu-\frac{1}{2}} J_\nu(bx) \, dx &= 2^{-\nu} \frac{b^{\nu-1}}{\sqrt{\pi}} \Gamma\left(\frac{1}{2}-\nu\right) \sin b \\ &\quad [b > 0, \quad |\operatorname{Re} \nu| < \frac{1}{2}] \quad \text{ET II 25(27)a} \end{aligned}$$
