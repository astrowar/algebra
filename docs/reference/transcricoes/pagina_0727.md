# Bessel Functions
**678** ... **6.565**

2. $$\begin{aligned} \int_0^\infty x^{1-\nu} J_\nu(bx) \frac{dx}{\sqrt{x^2+a^2}} &= \sqrt{\frac{\pi}{2b}} a^{\frac{1}{2}-\nu} \left[ I_{\nu-\frac{1}{2}}(ab) - \mathbf{L}_{\nu-\frac{1}{2}}(ab) \right] \\ &\quad\quad \left[ \operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -\tfrac{1}{2} \right] \\ &\quad\quad \text{ET II 23(16)} \end{aligned}$$

**6.565**

1. $$\begin{aligned} \int_0^\infty x^{-\nu} \left(x^2+a^2\right)^{-\nu-\frac{1}{2}} J_\nu(bx)\, dx &= 2^\nu a^{-2\nu} b^\nu \frac{\Gamma(\nu+1)}{\Gamma(2\nu+1)} I_\nu\left(\frac{ab}{2}\right) K_\nu\left(\frac{ab}{2}\right) \\ &\quad\quad \left[ \operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -\tfrac{1}{2} \right] \\ &\quad\quad \text{WA 477(4), ET II 23(17)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x^{\nu+1} \left(x^2+a^2\right)^{-\nu-\frac{1}{2}} J_\nu(bx)\, dx &= \frac{\sqrt{\pi} b^{\nu-1}}{2^\nu e^{ab} \Gamma\left(\nu+\frac{1}{2}\right)} \\ &\quad\quad \left[ \operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -\tfrac{1}{2} \right] \\ &\quad\quad \text{ET II 24(18)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty x^{\nu+1} \left(x^2+a^2\right)^{-\nu-\frac{3}{2}} J_\nu(bx)\, dx &= \frac{b^\nu \sqrt{\pi}}{2^{\nu+1} a e^{ab} \Gamma\left(\nu+\frac{3}{2}\right)} \\ &\quad\quad \left[ \operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu > -1 \right] \\ &\quad\quad \text{ET II 24(19)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty \frac{J_\nu(bx) x^{\nu+1}}{\left(x^2+a^2\right)^{\mu+1}}\, dx &= \frac{a^{\nu-\mu} b^\mu}{2^\mu \Gamma(\mu+1)} K_{\nu-\mu}(ab) \\ &\quad\quad \left[ -1 < \operatorname{Re} \nu < \operatorname{Re}\left(2\mu+\tfrac{3}{2}\right), \quad a > 0, \quad b > 0 \right] \quad \text{MO 43} \end{aligned}$$

5. $$\begin{aligned} \int_0^\infty x^{\nu+1} \left(x^2+a^2\right)^\mu Y_\nu(bx)\, dx &= 2^{\nu-1} \pi^{-1} a^{2\mu+2} (1+\mu)^{-1} \Gamma(\nu) b^{-\nu} \\ &\quad \times\, {}_1F_2\left(1; 1-\nu, 2+\mu; \frac{a^2 b^2}{4}\right) - 2^\mu a^{\mu+\nu+1} \left[\sin(\nu\pi)\right]^{-1} \\ &\quad \times\, \Gamma(\mu+1) b^{-1-\mu} \left[ I_{\mu+\nu+1}(ab) - 2\cos(\mu\pi) K_{\mu+\nu+1}(ab) \right] \\ &\quad\quad \left[ b > 0, \quad \operatorname{Re} a > 0, \quad -1 < \operatorname{Re} \nu < -2 \operatorname{Re} \mu \right] \quad \text{ET II 100(19)} \end{aligned}$$

6.$^{10}$ $$\begin{aligned} \int_0^\infty x^{1-\nu} \left(x^2+a^2\right)^\mu Y_\nu(bx)\, dx &= \frac{2^\mu a^{1+\mu-\nu} b^{-1-\mu} \pi}{\Gamma(-\mu)} I_{-1-\mu+\nu}(ab) \cot[\pi(\mu-\nu)] \operatorname{cosec}(\pi\mu) \\ &\quad - \frac{2^\mu a^{1+\mu-\nu} b^{-1-\mu} \pi}{\Gamma(-\mu)} I_{1+\mu-\nu}(ab) \operatorname{cosec}[\pi(\mu-\nu)] \operatorname{cosec}(\pi\nu) \\ &\quad + \frac{2^{-1-\nu} a^{2+2\mu} b^\nu}{(1+\mu)\pi} \cos(\pi\nu) \Gamma(-\mu)\, {}_1F_2\left(1; 2+\mu, 1+\nu; \frac{a^2 b^2}{4}\right) \\ &\quad\quad \left[ \operatorname{Re} \nu < 1, \quad \operatorname{Re}(\nu-2\mu) > -3, \quad \arg a^2 \neq \pi, \quad b > 0 \right] \quad \text{MC} \end{aligned}$$

7. $$\begin{aligned} \int_0^\infty x^{1+\nu} \left(x^2+a^2\right)^\mu K_\nu(bx)\, dx &= 2^\nu \Gamma(\nu+1) a^{\nu+\mu+1} b^{-1-\mu} S_{\mu-\nu,\mu+\nu+1}(ab) \\ &\quad\quad \left[ \operatorname{Re} a > 0, \quad \operatorname{Re} b > 0, \quad \operatorname{Re} \nu > -1 \right] \\ &\quad\quad \text{ET II 128(8)} \end{aligned}$$
