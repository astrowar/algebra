# Euler's Integrals of the First and Second Kinds
**896** ... **8.332**

**8.332**

1. $$|\Gamma(iy)|^2 = \frac{\pi}{y \sinh \pi y}$$ $[y \text{ is real}]$ MO 3

2. $$\left|\Gamma\left(\frac{1}{2}+iy\right)\right|^2 = \frac{\pi}{\cosh \pi y}$$ $[y \text{ is real}]$

3. $$\Gamma(1+ix)\,\Gamma(1-ix) = \frac{\pi x}{\sinh x\pi}$$ $[x \text{ is real}]$ LO V

4. $$\Gamma(1+x+iy)\,\Gamma(1-x+iy)\,\Gamma(1+x-iy)\,\Gamma(1-x-iy) = \frac{2\pi^2\left(x^2+y^2\right)}{\cosh 2y\pi - \cos 2x\pi}$$ $[x \text{ and } y \text{ are real}]$ LO V

**8.333** $$[\Gamma(n+1)]^n = G(n+1) \prod_{k=1}^{n} k^k,$$

where $n$ is a natural number and

$$G(z+1) = (2\pi)^{\frac{z}{2}} \exp\left[-\frac{z(z+1)}{2} - \frac{C}{2}z^2\right] \prod_{n=1}^{\infty} \left\{\left(1+\frac{z}{n}\right)^n \exp\left(-z+\frac{z^2}{2n}\right)\right\}$$ WH

**8.334**

1. $$\prod_{k=1}^{n} \frac{1}{\Gamma\left(-z \exp \frac{2\pi k i}{n}\right)} = -z^n \prod_{k=1}^{\infty} \left[1-\left(\frac{z}{k}\right)^n\right]$$ $[n = 2,3,3\ldots]$ MO 2

2. $$\Gamma\left(\frac{1}{2}+x\right)\Gamma\left(\frac{1}{2}-x\right) = \frac{\pi}{\cos \pi x}$$

3. $$\Gamma(1-x)\,\Gamma(x) = \frac{\pi}{\sin \pi x}$$ FI II 430

**Special cases**

**8.335**$^7$ $$\Gamma(nx) = (2\pi)^{\frac{1-n}{2}} n^{nx-\frac{1}{2}} \prod_{k=0}^{n-1} \Gamma\left(x+\frac{k}{n}\right)$$ [product theorem] FI II 782a, WH

1. $$\Gamma(2x) = \frac{2^{2x-1}}{\sqrt{\pi}}\,\Gamma(x)\,\Gamma\left(x+\frac{1}{2}\right)$$ [doubling formula]

2. $$\Gamma(3x) = \frac{3^{3x-\frac{1}{2}}}{2\pi}\,\Gamma(x)\,\Gamma\left(x+\frac{1}{3}\right)\Gamma\left(x+\frac{2}{3}\right)$$

3. $$\prod_{k=1}^{n-1} \Gamma\left(\frac{k}{n}\right)\Gamma\left(1-\frac{k}{n}\right) = \frac{(2\pi)^{n-1}}{n}$$ WH

4.$^{10}$ $$\sum_{n=0}^{\infty} \frac{\Gamma^2\left(n-\frac{1}{2}\right)}{4\,(n!)^2\,\Gamma^2\left(-\frac{1}{2}\right)} = \frac{1}{4}+\frac{1}{16}+\frac{1}{256}+\frac{1}{1024}+\frac{25}{65536}+\cdots = \frac{1}{\pi}$$

**8.336** $$\Gamma\left(-\frac{yz+xi}{2y}\right)\Gamma(1-z) = (2i)^{z+1} y\, \Gamma\left(1+\frac{yz-xi}{2y}\right) \int_0^{\infty} e^{-tx} \sin^z(ty)\, dt$$

$[\operatorname{Re}(yi) > 0,\quad \operatorname{Re}(x-yzi) > 0]$

NH 133(10)
