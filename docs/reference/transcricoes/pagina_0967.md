# Bessel Functions and Functions Associated with Them
**918** ... **8.433**

See also **3.383** 3, **3.387** 3, 6, **3.388** 2, **3.389** 4, **3.391**, **3.395** 1, **3.471** 9, **3.483**, **3.547** 2, **3.856**, **3.871** 3, 4, **7.141** 5.

8.433 $$K_{\frac{1}{3}}\left(\frac{2x\sqrt{x}}{3\sqrt{3}}\right) = \frac{3}{\sqrt{x}}\int_0^\infty \cos\left(t^3 + xt\right)\, dt$$ KU 98(31), WA 211(2)

For an integral representation of $K_0(z)$, see **3.754** 2, **3.864**, **4.343**, **4.356**, **4.367**.

**8.44 Series representation**

**The function $J_\nu(z)$**

8.440 $$J_\nu(z) = \left(\frac{z}{2}\right)^\nu \sum_{k=0}^\infty \frac{(-1)^k}{k!\,\Gamma(\nu+k+1)}\left(\frac{z}{2}\right)^{2k}$$ $[|\arg z| < \pi]$ WH 358 a

8.441 Special cases:

1. $$J_0(z) = \sum_{k=0}^\infty (-1)^k \frac{z^{2k}}{2^{2k}\,(k!)^2}$$

2. $$J_1(z) = -J_0'(z) = \frac{z}{2}\sum_{k=0}^\infty \frac{(-1)^k z^{2k}}{2^{2k}\,k!\,(k+1)!}$$

3. $$J_{\frac{1}{3}}(z) = \frac{1}{\Gamma\left(\frac{4}{3}\right)}\sqrt[3]{\frac{z}{2}}\sum_{k=0}^\infty (-1)^k \frac{\left(z\sqrt{3}\right)^{2k}}{2^{2k}\,k!\cdot 1\cdot 4\cdot 7\cdots(3k+1)}$$

4. $$J_{-\frac{1}{3}}(z) = \frac{1}{\Gamma\left(\frac{2}{3}\right)}\sqrt[3]{\frac{2}{z}}\left\{1 + \sum_{k=1}^\infty (-1)^k \frac{\left(z\sqrt{3}\right)^{2k}}{2^{2k}\,k!\cdot 2\cdot 5\cdot 8\cdots(3k-1)}\right\}$$

For the expansion of $J_\nu(z)$ in Laguerre polynomials, see **8.975** 3.

8.442

1.$^7$ $$J_\nu(z)\,J_\mu(z) = \sum_{m=0}^\infty \frac{(-1)^m\,\left(\frac{1}{2}z\right)^{\mu+\nu+2m}\,(\mu+\nu+m+1)_m}{m!\,\Gamma(\mu+m+1)\,\Gamma(\nu+m+1)}$$

2.$^8$ $$J_\nu(az)\,J_\mu(bz) = \frac{\left(\frac{az}{2}\right)^\nu \left(\frac{bz}{2}\right)^\mu}{\Gamma(\mu+1)}\sum_{k=0}^\infty \frac{(-1)^k\,\left(\frac{az}{2}\right)^{2k}\,F\left(-k, -\nu-k; \mu-1; \frac{b^2}{a^2}\right)}{k!\,\Gamma(\nu+k+1)}$$ MO 28

**The function $Y_\nu(z)$**

8.443$^{11}$ $$\begin{aligned} Y_\nu(z) = \frac{1}{\sin\nu\pi}\Bigg\{ &\cos\nu\pi\,\left(\frac{z}{2}\right)^\nu \sum_{k=0}^\infty (-1)^k \frac{z^{2k}}{2^{2k}\,k!\,\Gamma(\nu+k+1)} \\ &- \left(\frac{z}{2}\right)^{-\nu} \sum_{k=0}^\infty (-1)^k \frac{z^{2k}}{2^{2k}\,k!\,\Gamma(k-\nu+1)} \Bigg\} \end{aligned}$$

$[\nu \neq \text{an integer}]$ (cf. **8.403** 1)

For $\nu+1$ a natural number, see **8.403** 2.; for $\nu$ a negative integer, see **8.404** 1
