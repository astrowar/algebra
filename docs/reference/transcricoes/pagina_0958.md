# The beta function (Euler's integral of the first kind): B(x,y)
**909** ... **8.384**

**8.381**

1. $$\int_{-\infty}^{\infty} \frac{dt}{(a+it)^x (b-it)^y} = \frac{2\pi (a+b)^{1-x-y}}{(x+y-1)\, \mathrm{B}(x,y)}$$
$$[a > 0, \quad b > 0; \quad x \text{ and } y \text{ are real}, \quad x+y > 1] \quad \text{MO 7}$$

2. $$\int_{-\infty}^{\infty} \frac{dt}{(a-it)^x (b-it)^y} = 0$$
$$[a > 0, \quad b > 0; \quad x \text{ and } y \text{ are real}, \quad x+y > 1] \quad \text{MO 7}$$

3. $$\mathrm{B}(x+iy, x-iy) = 2^{1-2x} \alpha e^{-2i\gamma y} \int_{-\infty}^{\infty} \frac{e^{2i\alpha y t}\, dt}{\cosh^{2x}(\alpha t - \gamma)}$$
$$[y, \alpha, \gamma \text{ are real}, \quad \alpha > 0; \quad \operatorname{Re} x > 0] \quad \text{MI 8a}$$

For an integral representation of $\ln \mathrm{B}(x,y)$, see **3.428** 7.

4. $$\begin{aligned} \frac{1}{\mathrm{B}(x,y)} &= \frac{2^{x+y-1}(x+y-1)}{\pi} \int_{0}^{\pi/2} \cos[(x-y)t] \cos^{x+y-2} t \, dt \\ &= \frac{2^{x+y-2}(x+y-1)}{\pi \cos\left[(x-y)\frac{\pi}{2}\right]} \int_{0}^{\pi} \cos[(x-y)t] \sin^{x+y-2} t \, dt \\ &= \frac{2^{x+y-2}(x+y-1)}{\pi \sin\left[(x-y)\frac{\pi}{2}\right]} \int_{0}^{\pi} \sin[(x-y)t] \sin^{x+y-2} t \, dt \end{aligned}$$
NH 158(5)a
NH 159(8)a
NH 159(9)a

**Series representation**

**8.382**

1. $$\mathrm{B}(x,y) = \frac{1}{y} \sum_{n=0}^{\infty} (-1)^n y \frac{(y-1)\dots(y-n)}{n!(x+n)}$$
$$[y > 0] \quad \text{WH}$$

2. $$\ln \mathrm{B}\left(\frac{1+x}{2}, \frac{1}{2}\right) = \ln \sqrt{2\pi} + \frac{1}{2}\left[\ln\left(\frac{\tan \frac{\pi x}{2}}{x}\right) - \ln\left(\frac{1+x}{1-x}\right)\right] + \sum_{k=0}^{\infty} \frac{1 - (1-2^{-2k})\zeta(2k+1)}{2k+1} x^{2k+1}$$
$$[|x| < 2] \quad \text{NH 39(17)}$$

3. $$\mathrm{B}\left(z, \frac{1}{2}\right) = \sum_{k=1}^{\infty} \frac{(2k-1)!!}{2^k k!} \frac{1}{z+k} + \frac{1}{z}$$
(see also **8.384** and **8.380** 9) $\quad$ WH

**8.383** Infinite-product representation:

$$(x+y+1)\, \mathrm{B}(x+1, y+1) = \prod_{k=1}^{\infty} \frac{k(x+y+k)}{(x+k)(y+k)}$$
$$[x, \quad y \neq -1, \quad -2, \dots] \quad \text{MO 2}$$

**8.384** Functional relations involving the beta function:

1. $$\mathrm{B}(x,y) = \frac{\Gamma(x)\, \Gamma(y)}{\Gamma(x+y)} = \mathrm{B}(y,x)$$
FI II 779

2. $$\mathrm{B}(x,y)\, \mathrm{B}(x+y, z) = \mathrm{B}(y,z)\, \mathrm{B}(y+z, x)$$
MO 6
