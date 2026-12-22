# Euler's Integrals of the First and Second Kinds
**894** ... **8.321**

3. $$\frac{1}{\Gamma(z)} = a^{1-z} \frac{e^a}{\pi} \int_0^{\pi/2} \cos{(a \tan \theta - z\theta)} \cos^{z-2} \theta \, d\theta \qquad [\operatorname{Re} z > 1] \qquad \text{NH 157(14)}$$

See also **3.324** 2, **3.326**, **3.328**, **3.381** 4, **3.382** 2, **3.389** 2, **3.433**, **3.434**, **3.478** 1, **3.551** 1, 2, **3.827** 1, **4.267** 7, **4.272**, **4.353** 1, **4.369** 1, **6.214**, **6.223**, **6.246**, **6.281**.

## 8.32 Representation of the gamma function as series and products

**8.321** Representation in the form of a series:

1.<sup>6</sup> $$\begin{aligned} \Gamma(z+1) &= \sum_{k=0}^{\infty} c_k z^k \\ &\quad \left[ c_0 = 1, \quad c_{n+1} = \frac{\sum_{k=0}^{n} (-1)^{k+1} s_{k+1} c_{n-k}}{n+1}; \quad s_1 = \boldsymbol{C}, \quad s_n = \zeta(n) \ \text{for}\ n \geq 2, \quad |z| < 1 \right] \qquad \text{NH 40(1, 3)} \end{aligned}$$

2.<sup>11</sup> $$\begin{aligned} \frac{1}{\Gamma(z+1)} &= \sum_{k=0}^{\infty} d_k z^k \\ &\quad \left[ d_0 = 1, \quad d_{n+1} = \frac{\sum_{k=0}^{n} (-1)^k s_{k+1} d_{n-k}}{n+1}; \quad s_1 = \boldsymbol{C}, \quad s_n = \zeta(n) \ \text{for}\ n \geq 2 \right] \qquad \text{NH 41(4, 6)} \end{aligned}$$

**Infinite-product representation**

**8.322**<sup>11</sup> $$\begin{aligned} \Gamma(z) &= e^{-Cz} \frac{1}{z} \prod_{k=1}^{\infty} \frac{e^{z/k}}{1 + \frac{z}{k}} && [\operatorname{Re} z > 0] && \text{SM 269} \\ &= \frac{1}{z} \prod_{k=1}^{\infty} \frac{\left(1 + \frac{1}{k}\right)^z}{1 + \frac{z}{k}} && [\operatorname{Re} z > 0] && \text{WH} \\ &= \lim_{n\to\infty} \frac{n^z}{z} \prod_{k=1}^{n} \frac{k}{z+k} && [\operatorname{Re} z > 0] && \text{SM 267(130)} \end{aligned}$$

**8.323**<sup>7</sup> $$\Gamma(z) = 2 z^z e^{-z} \prod_{k=1}^{\infty} \sqrt[2^k]{\mathrm{B}\left(2^{k-1} z, \frac{1}{2}\right)} \qquad \text{NH 98(12)}$$

**8.324**<sup>7</sup> $$\Gamma(1+z) = 4^z \prod_{k=1}^{\infty} \frac{\Gamma\left(\frac{1}{2} + \frac{z}{2^k}\right)}{\sqrt{\pi}} \qquad \text{MO 3}$$

**8.325**

1. $$\frac{\Gamma(\alpha)\Gamma(\beta)}{\Gamma(\alpha+\gamma)\Gamma(\beta-\gamma)} = \prod_{k=0}^{\infty} \left[ \left(1 + \frac{\gamma}{\alpha+k}\right)\left(1 - \frac{\gamma}{\beta+k}\right) \right] \qquad \text{NH 62(2)}$$

2.<sup>11</sup> $$\frac{e^{Cx}\Gamma(z+1)}{\Gamma(z-x+1)} = \prod_{k=1}^{\infty} \left[ \left(1 - \frac{x}{z+k}\right) e^{x/k} \right] \qquad [z \neq 0, -1, -2, \ldots; \quad \operatorname{Re} z > 0, \quad \operatorname{Re}(z-x) > 0]$$

3.<sup>7</sup> $$\frac{\sqrt{\pi}}{\Gamma\left(1+\frac{z}{2}\right)\Gamma\left(\frac{1}{2}-\frac{z}{2}\right)} = \prod_{k=1}^{\infty} \left(1 - \frac{z}{2k-1}\right)\left(1 + \frac{z}{2k}\right) \qquad \text{MO 2}$$
