# Multiple Integrals
**612** ... **4.622**

**4.622**

1. $$\int_0^\pi \int_0^\pi \int_0^\pi \frac{dx\, dy\, dz}{1 - \cos x \cos y \cos z} = 4\pi \boldsymbol{K}^2\left(\frac{\sqrt{2}}{2}\right)$$ MO 137

2. $$\int_0^\pi \int_0^\pi \int_0^\pi \frac{dx\, dy\, dz}{3 - \cos y \cos z - \cos x \cos z - \cos x \cos y} = \sqrt{3}\pi \boldsymbol{K}^2\left(\sin \frac{\pi}{12}\right)$$ MO 137

3. $$\int_0^\pi \int_0^\pi \int_0^\pi \frac{dx\, dy\, dz}{3 - \cos x - \cos y - \cos z} = 4\pi\left[18 + 12\sqrt{2} - 10\sqrt{3} - 7\sqrt{6}\right] \boldsymbol{K}^2\left[(2 - \sqrt{3})\left(\sqrt{3} - \sqrt{2}\right)\right]$$ MO 137

**4.623**$^3$ $$\int_0^\infty \int_0^\infty \varphi\left(a^2 x^2 + b^2 y^2\right)\, dx\, dy = \frac{\pi}{2ab} \int_0^\infty \varphi\left(x^2\right) x\, dx$$

**4.624** $$\begin{aligned} \int_0^\pi \int_0^{2\pi} f\left(\alpha \cos \theta + \beta \sin \theta \cos \psi + \gamma \sin \theta \sin \psi\right) \sin \theta\, d\theta\, d\psi \\ = 2\pi \int_0^\pi f\left(R \cos p\right) \sin p\, dp = 2\pi \int_{-1}^1 f(Rt)\, dt \\ \left[R = \sqrt{\alpha^2 + \beta^2 + \gamma^2}\right] \end{aligned}$$

**4.625**$^8$ $$p_l(a,b) = \int_0^a dx \int_0^b dy\, (x^2 + y^2 + 1)^{-3/2}\, P_l\left(1/\sqrt{x^2 + y^2 + 1}\right)$$

Then, for even and odd subscripts:

• $$\begin{aligned} p_{2l}(a,b) = \frac{1}{l(2l+1)2^{2l}} \frac{ab}{\sqrt{a^2 + b^2 + 1}} \sum_{k=0}^{l-1} \frac{(-1)^{l-k-1} 2^{2k} \binom{2l+2k}{l+k} \binom{l+k}{l-k-1}}{\binom{2k}{k} (2k+1)} \\ \times (2l + 2k + 1) \sum_{j=0}^{k} \frac{\binom{2j}{j}}{2^{2j}} \frac{1}{(a^2 + b^2 + 1)^j} \left(\frac{1}{(a^2+1)^{k-j+1}} + \frac{1}{(b^2+1)^{k-j+1}}\right) \end{aligned}$$

• $$\begin{aligned} p_{2l+1}(a,b) = \frac{1}{2^{2l+1}(2l+1)} \sum_{k=0}^{l} \frac{(-1)^{l+k}}{2^{2k}} \binom{l}{k} \binom{l+k+1}{k} \binom{2l+2k+1}{l+k} \\ \times \left\{\frac{1}{(b^2+1)^k} \frac{b}{\sqrt{b^2+1}} \arctan^{-1} \frac{a}{\sqrt{b^2+1}} + \frac{1}{(a^2+1)^k} \frac{a}{\sqrt{a^2+1}} \arctan^{-1} \frac{b}{\sqrt{a^2+1}} \right. \\ \left. + ab \sum_{j=1}^{k} \frac{2^{2j-1}}{j} \binom{2j}{j} \cdot \frac{1}{(a^2+b^2+1)^j} \left(\frac{1}{(a^2+1)^{k-j+1}} + \frac{1}{(b^2+1)^{k-j+1}}\right)\right\} \end{aligned}$$

**4.63–4.64 Multiple integrals**

**4.631** $$\int_p^x dt_{n-1} \int_p^{t_{n-1}} dt_{n-2} \dots \int_p^{t_1} f(t)\, dt = \frac{1}{(n-1)!} \int_p^x (x-t)^{n-1} f(t)\, dt,$$

where $f(t)$ is continuous on the interval $[p,q]$ and $p \le x \le q$. FI II 692
