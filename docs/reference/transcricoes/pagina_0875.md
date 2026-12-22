# Confluent Hypergeometric Functions
**826** ... **7.625**

**7.625**

1. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[-\frac{1}{2}(\alpha+\beta)x\right] M_{k,\mu}(\alpha x)\; W_{\lambda,\nu}(\beta x)\; dx \\ = \frac{\Gamma(1+\mu+\nu+\rho)\,\Gamma(1+\mu-\nu+\rho)}{\Gamma\left(\frac{3}{2}-\lambda+\mu+\rho\right)}\, \alpha^{\mu+\frac{1}{2}} \beta^{-\mu-\rho-\frac{1}{2}} \\ \times\; {}_3F_2\left(\frac{1}{2}+k+\mu,\; 1+\mu+\nu+\rho,\; 1+\mu-\nu+\rho;\; 2\mu+1,\; \frac{3}{2}-\lambda+\mu+\rho;\; -\frac{\alpha}{\beta}\right) \\ [\operatorname{Re}\alpha > 0,\quad \operatorname{Re}\beta > 0,\quad \operatorname{Re}(\rho+\mu) > |\operatorname{Re}\nu| - 1] \quad \text{ET II 410(43)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[-\frac{1}{2}(\alpha+\beta)x\right] W_{k,\mu}(\alpha x)\; W_{\lambda,\nu}(\beta x)\; dx \\ = \beta^{-\rho} \left[\Gamma\left(\frac{1}{2}-k+\mu\right) \Gamma\left(\frac{1}{2}-k-\mu\right) \Gamma\left(\frac{1}{2}-\lambda+\nu\right) \Gamma\left(\frac{1}{2}-\lambda-\nu\right)\right]^{-1} \\ \times\; G_{33}^{33}\left(\frac{\beta}{\alpha} \left|\begin{matrix} \frac{1}{2}+\mu,\; \frac{1}{2}-\mu,\; 1+\lambda+\rho \\ \frac{1}{2}+\nu+\rho,\; \frac{1}{2}-\nu+\rho,\; -k \end{matrix}\right.\right) \\ \left[|\operatorname{Re}\mu| + |\operatorname{Re}\nu| < \operatorname{Re}\rho + 1,\quad \operatorname{Re}(k+\lambda+\rho) < 0\right] \quad \text{ET II 410(44)a} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[-\frac{1}{2}(\alpha+\beta)x\right] W_{k,\mu}(\alpha x)\; W_{\lambda,\nu}(\beta x)\; dx = \beta^{-\rho} G_{33}^{22}\left(\frac{\beta}{\alpha} \left|\begin{matrix} \frac{1}{2}+\mu,\; \frac{1}{2}-\nu,\; 1-\lambda+\rho \\ \frac{1}{2}+\nu+\rho,\; \frac{1}{2}-\nu+\rho,\; k \end{matrix}\right.\right) \\ \text{ET II 411(46)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty x^{\rho-1} \exp\left[-\frac{1}{2}(\alpha-\beta)x\right] W_{k,\mu}(\alpha x)\; W_{\lambda,\nu}(\beta x)\; dx \\ = \beta^{-\rho} \left[\Gamma\left(\frac{1}{2}-\lambda+\nu\right) \Gamma\left(\frac{1}{2}-\lambda-\nu\right)\right]^{-1} G_{33}^{23}\left(\frac{\beta}{\alpha} \left|\begin{matrix} \frac{1}{2}+\mu,\; \frac{1}{2}-\mu,\; 1+\lambda+\rho \\ \frac{1}{2}+\nu+\rho,\; \frac{1}{2}-\nu+\rho,\; k \end{matrix}\right.\right) \\ [\operatorname{Re}\alpha > 0,\quad |\operatorname{Re}\mu| + |\operatorname{Re}\nu| < \operatorname{Re}\rho + 1] \quad \text{ET II 411(45)} \end{aligned}$$

**7.626**

1. $$\begin{aligned} \int_0^1 \left[\frac{k}{x} - \frac{1}{4}(\xi+\eta)\exp\left[-\frac{1}{2}(\xi+\eta)x\right] x^c\right] {}_1F_1(a; c; \xi x)\; {}_1F_1(a; c; \eta x)\; dx \\ = 0 \quad [\xi \neq \eta,\quad \operatorname{Re} c > 0] \\ = \frac{a}{\xi} e^{-\xi}\left[{}_1F_1(a+1; c; \xi)\right]^2 \quad [\xi = \eta,\quad \operatorname{Re} c > 0] \\ [\text{where } \xi \text{ and } \eta \text{ are any two zeros of the function } {}_1F_1(a; c; x)] \quad \text{EH I 285} \end{aligned}$$

2. $$\begin{aligned} \int_1^\infty \left[\frac{k}{x} - \frac{1}{4}(\xi+\eta)\right] e^{-\frac{1}{2}(\xi+\eta)x} x^c \Psi(a, c; \xi x)\; \Psi(a, c; \eta x)\; dx = 0 \quad [\xi \neq \eta]; \\ = -\xi^{-1} e^{-\xi}[\Psi(a-1, c; \xi)]^2 \quad [\xi = \eta] \\ [\text{where } \xi \text{ and } \eta \text{ are any two zeros of the function } \Psi(a, c; x)] \quad \text{EH I 286} \end{aligned}$$
