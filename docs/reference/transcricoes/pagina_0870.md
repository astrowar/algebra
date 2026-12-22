# Confluent hypergeometric functions and powers
**821** ... **7.613**

6. $$\int_0^\infty x^{\rho-1}\, W_{k,\mu}(x)\, W_{-k,\mu}(x)\, dx = \frac{\Gamma(\rho+1)\,\Gamma\left(\frac{1}{2}\rho+\frac{1}{2}+\mu\right)\Gamma\left(\frac{1}{2}\rho+\frac{1}{2}-\mu\right)}{2\,\Gamma\left(1+\frac{1}{2}\rho+k\right)\Gamma\left(1+\frac{1}{2}\rho-k\right)}$$
$$[\operatorname{Re}\rho > 2|\operatorname{Re}\mu| - 1]$$ ET II 409(41)

7.$^{11}$ $$\int_0^\infty x^{\rho-1}\, W_{k,\mu}(x)\, W_{\lambda,\nu}(x)\, dx$$
$$\begin{aligned} =\;& \frac{\Gamma(1-\mu+\nu+\rho)\,\Gamma(1+\mu+\nu+\rho)\,\Gamma(-2\nu)}{\Gamma\left(\frac{1}{2}-\lambda-\nu\right)\Gamma\left(\frac{3}{2}-k+\nu+\rho\right)} \\ &\times\; {}_3F_2\left(1-\mu+\nu+\rho,\; 1+\mu+\nu+\rho,\; \frac{1}{2}-\lambda+\nu;\; 1+2\nu,\; \frac{3}{2}-k+\nu+\rho;\; 1\right) \\ &+\; \frac{\Gamma(1+\mu-\nu+\rho)\,\Gamma(1-\mu-\nu+\rho)\,\Gamma(2\nu)}{\Gamma\left(\frac{1}{2}-\lambda+\nu\right)\Gamma\left(\frac{3}{2}-k-\nu+\rho\right)} \\ &\times\; {}_3F_2\left(1+\mu-\nu+\rho,\; 1-\mu-\nu+\rho,\; \frac{1}{2}-\lambda-\nu;\; 1-2\nu,\; \frac{3}{2}-k-\nu+\rho;\; 1\right) \end{aligned}$$
$$[|\operatorname{Re}\mu| + |\operatorname{Re}\nu| < \operatorname{Re}\rho + 1]$$ ET II 410(42)

**7.612**

1. $$\int_0^\infty t^{b-1}\, {}_1F_1(a;c;-t)\, dt = \frac{\Gamma(b)\,\Gamma(c)\,\Gamma(a-b)}{\Gamma(a)\,\Gamma(c-b)}$$
$$[0 < \operatorname{Re} b < \operatorname{Re} a]$$ EH I 285(10)

2. $$\int_0^\infty t^{b-1}\,\Psi(a,c;t)\, dt = \frac{\Gamma(b)\,\Gamma(a-b)\,\Gamma(b-c+1)}{\Gamma(a)\,\Gamma(a-c+1)}$$
$$[0 < \operatorname{Re} b < \operatorname{Re} a \quad \operatorname{Re} c < \operatorname{Re} b + 1]$$ EH I 285(11)

**7.613**

1. $$\int_0^t x^{\gamma-1}(t-x)^{c-\gamma-1}\, {}_1F_1(a;\gamma;x)\, dx = t^{c-1}\,\frac{\Gamma(\gamma)\,\Gamma(c-\gamma)}{\Gamma(c)}\, {}_1F_1(a;c;t)$$
$$[\operatorname{Re} c > \operatorname{Re} \gamma > 0]$$ BU 9(16)a, EH I 271(16)

2. $$\int_0^t x^{\beta-1}(t-x)^{\gamma-1}\, {}_1F_1(t;\beta;x)\, dx = \frac{\Gamma(\beta)\,\Gamma(\gamma)}{\Gamma(\beta+\gamma)}\, t^{\beta+\gamma-1}\, {}_1F_1(t;\beta+\gamma;t)$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0]$$ ET II 401(1)

3. $$\int_0^1 x^{\lambda-1}(1-x)^{2\mu-\lambda}\, {}_1F_1\left(\frac{1}{2}+\mu-\nu;\;\lambda;\;xz\right) dx = \operatorname{B}(\lambda,\,1+2\mu-\lambda)\, e^{\frac{1}{2}z}\, z^{-\frac{1}{2}-\mu}\, M_{\nu,\mu}(z)$$
$$[\operatorname{Re} \lambda > 0, \quad \operatorname{Re}(2\mu-\lambda) > -1]$$ BU 14(14)

4. $$\int_0^t x^{\beta-1}(t-x)^{\delta-1}\, {}_1F_1(t;\beta;x)\, {}_1F_1(\gamma;\delta;t-x)\, dx = \frac{\Gamma(\beta)\,\Gamma(\delta)}{\Gamma(\beta+\delta)}\, t^{\beta+\delta-1}\, {}_1F_1(t+\gamma;\beta+\delta;t)$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \delta > 0]$$ ET II 402(2), EH I 271(15)

5. $$\int_0^t x^{\mu-\frac{1}{2}}(t-x)^{\nu-\frac{1}{2}}\, M_{k,\mu}(x)\, M_{\lambda,\nu}(t-x)\, dx = \frac{\Gamma(2\mu+1)\,\Gamma(2\nu+1)}{\Gamma(2\mu+2\nu+2)}\, t^{\mu+\nu}\, M_{k+\lambda,\,\mu+\nu+\frac{1}{2}}(t)$$
$$\left[\operatorname{Re} \mu > -\frac{1}{2}, \quad \operatorname{Re} \nu > -\frac{1}{2}\right]$$ BU 128(14), ET II 402(7)
