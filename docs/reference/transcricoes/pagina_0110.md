# Series representations
**61** ... **1.645**

**1.642**

1. $$\operatorname{arcsinh} x = \ln 2x + \frac{1}{2}\frac{1}{2x^2} - \frac{1\cdot 3}{2\cdot 4}\frac{1}{4x^4} + \ldots$$
$$= \ln 2x + \sum_{k=1}^{\infty} (-1)^{k+1} \frac{(2k)!\, x^{-2k}}{2^{2k}\, (k!)^2\, 2k} \qquad [x \geq 1]$$

AD (6480.2)a

2. $$\operatorname{arccosh} x = \ln 2x - \sum_{k=1}^{\infty} \frac{(2k)!\, x^{-2k}}{2^{2k}\, (k!)^2\, 2k} \qquad [x \geq 1]$$

AD (6480.3)a

**1.643**

1. $$\arctan x = x - \frac{x^3}{3} + \frac{x^5}{5} - \frac{x^7}{7} + \ldots$$
$$= \sum_{k=0}^{\infty} \frac{(-1)^k x^{2k+1}}{2k+1} \qquad [x^2 \leq 1]$$

FI II 479

2. $$\operatorname{arctanh} x = x + \frac{x^3}{3} + \frac{x^5}{5} + \cdots = \sum_{k=0}^{\infty} \frac{x^{2k+1}}{2k+1} \qquad [x^2 < 1]$$

AD (6480.4)

**1.644**

1. $$\arctan x = \frac{x}{\sqrt{1+x^2}} \sum_{k=0}^{\infty} \frac{(2k)!}{2^{2k}\, (k!)^2\, (2k+1)} \left( \frac{x^2}{1+x^2} \right)^k$$
$$= \frac{x}{\sqrt{1+x^2}}\, F\left( \frac{1}{2}, \frac{1}{2}, \frac{3}{2}; \frac{x^2}{1+x^2} \right) \qquad [x^2 < \infty]$$

AD (641.3)

2. $$\arctan x = \frac{\pi}{2} - \frac{1}{x} + \frac{1}{3x^3} - \frac{1}{5x^5} + \frac{1}{7x^7} - \cdots = \frac{\pi}{2} - \sum_{k=0}^{\infty} (-1)^k \frac{1}{(2k+1) x^{2k+1}}$$

AD (641.4)

**1.645**

1. $$\operatorname{arcsec} x = \frac{\pi}{2} - \frac{1}{x} - \frac{1}{2\cdot 3 x^3} - \frac{1\cdot 3}{2\cdot 4\cdot 5 x^5} - \cdots = \frac{\pi}{2} - \sum_{k=0}^{\infty} \frac{(2k)!\, x^{-(2k+1)}}{(k!)^2\, 2^{2k} (2k+1)}$$
$$= \frac{\pi}{2} - \frac{1}{x}\, F\left( \frac{1}{2}, \frac{1}{2}, \frac{3}{2}; \frac{1}{x^2} \right) \qquad [x^2 > 1]$$

AD (641.5)

2. $$(\arcsin x)^2 = \sum_{k=0}^{\infty} \frac{2^{2k}\, (k!)^2\, x^{2k+2}}{(2k+1)!\, (k+1)} \qquad [x^2 \leq 1]$$

AD (642.2), GI III (152)a

3. $$(\arcsin x)^3 = x^3 + \frac{3!}{5!} 3^2 \left( 1 + \frac{1}{3^2} \right) x^5 + \frac{3!}{7!} 3^2 \cdot 5^2 \left( 1 + \frac{1}{3^2} + \frac{1}{5^2} \right) x^7 + \ldots$$
$$[x^2 \leq 1]$$

BR* 188, AD (642.2), GI III (153)a
