# Forms containing the binomial $a + b x^k$ and $\sqrt{x}$
**85** ... **2.225**

2. $$\int \frac{x \, dx}{\sqrt{z}} = \left(\frac{1}{3}z - a\right) \frac{2\sqrt{z}}{b^2}$$

3. $$\int \frac{x^2 \, dx}{\sqrt{z}} = \left(\frac{1}{5}z^2 - \frac{2}{3}az + a^2\right) \frac{2\sqrt{z}}{b^3}$$

**2.223**

1. $$\int \frac{dx}{\sqrt{z^3}} = -\frac{2}{b\sqrt{z}}$$

2. $$\int \frac{x \, dx}{\sqrt{z^3}} = (z+a) \frac{2}{b^2\sqrt{z}}$$

3. $$\int \frac{x^2 \, dx}{\sqrt{z^3}} = \left(\frac{z^2}{3} - 2az - a^2\right) \frac{2}{b^3\sqrt{z}}$$

**2.224**

1. $$\int \frac{z^m \, dx}{x^n \sqrt{z}} = -\frac{z^m \sqrt{z}}{(n-1)ax^{n-1}} + \frac{2m-2n+3}{2(n-1)} \frac{b}{a} \int \frac{z^m \, dx}{x^{n-1}\sqrt{z}}$$

2. $$\int \frac{z^m \, dx}{x^n \sqrt{z}} = -z^m \sqrt{z} \Bigg\{ \frac{1}{(n-1)ax^{n-1}}$$
$$+ \sum_{k=1}^{n-2} \frac{(2m-2n+3)(2m-2n+5) \dots (2m-2n+2k+1)}{2^k(n-1)(n-2)\dots(n-k-1)x^{n-k-1}} \frac{b^k}{a^{k+1}} \Bigg\}$$
$$+ \frac{(2m-2n+3)(2m-2n+5) \dots (2m-3)(2m-1)}{2^{n-1}(n-1)!x} \frac{b^{n-1}}{a^{n-1}} \int \frac{z^m \, dx}{x\sqrt{z}}$$

For $n = 1$

3. $$\int \frac{z^m}{x\sqrt{z}} \, dx = \frac{2z^m}{(2m-1)\sqrt{z}} + a \int \frac{z^{m-1}}{x\sqrt{z}} \, dx$$

4. $$\int \frac{z^m}{x\sqrt{z}} \, dx = \sum_{k=1}^{m} \frac{2a^{m-k}z^k}{(2k-1)\sqrt{z}} + a^m \int \frac{dx}{x\sqrt{z}}$$

5.$^6$ $$\begin{aligned}\int \frac{dx}{x\sqrt{z}} &= \frac{1}{\sqrt{a}} \ln \left| \frac{\sqrt{z} - \sqrt{a}}{\sqrt{z} + \sqrt{a}} \right| & [a > 0] \\ &= \frac{2}{\sqrt{-a}} \arctan \frac{\sqrt{z}}{\sqrt{-a}} & [a < 0] \end{aligned}$$

**2.225**

1. $$\int \frac{\sqrt{z} \, dx}{x} = 2\sqrt{z} + a \int \frac{dx}{x\sqrt{z}}$$ (see **2.224** 4)

2. $$\int \frac{\sqrt{z} \, dx}{x^2} = -\frac{\sqrt{z}}{x} + \frac{b}{2} \int \frac{dx}{x\sqrt{z}}$$ (see **2.224** 4)

3. $$\int \frac{\sqrt{z} \, dx}{x^3} = -\frac{\sqrt{z^3}}{2ax^2} + \frac{b\sqrt{z}}{4ax} - \frac{b^2}{8a} \int \frac{dx}{x\sqrt{z}}$$ (see **2.224** 4)
