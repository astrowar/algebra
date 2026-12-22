# Integration by substitution
**23** ... **0.440**

2. $$\begin{aligned} \frac{d^n}{dx^n} e^{ax^2} = (2ax)^n e^{ax^2} &\left[ 1 + \frac{n(n-1)}{1!\,(4ax^2)} + \frac{n(n-1)(n-2)(n-3)}{2!\,(4ax^2)^2} \right. \\ &\left. + \frac{n(n-1)(n-2)(n-3)(n-4)(n-5)}{3!\,(4ax^2)^3} + \cdots \right] \end{aligned}$$

AD (7363.2)

3. $$\begin{aligned} \frac{d^n}{dx^n} (1+ax^2)^p &= \frac{p(p-1)(p-2)\ldots(p-n+1)(2ax)^n}{(1+ax^2)^{n-p}} \\ &\quad \times \left\{ 1 + \frac{n(n-1)}{1!(p-n+1)} \frac{1+ax^2}{4ax^2} + \frac{n(n-1)(n-2)(n-3)}{2!(p-n+1)(p-n+2)} \left( \frac{1+ax^2}{4ax^2} \right)^2 + \cdots \right\}, \end{aligned}$$

AD (7363.3)

4. $$\frac{d^{m-1}}{dx^{m-1}} (1-x^2)^{m-\frac{1}{2}} = (-1)^{m-1} \frac{(2m-1)!!}{m} \sin{(m \arccos x)}$$

AD (7363.4)

5. $$(-1)^n \frac{\partial^n}{\partial a^n} \left( \frac{a}{a^2+b^2} \right) = n! \left( \frac{a}{a^2+b^2} \right)^{n+1} \sum_{0 \le 2k \le n+1} (-1)^k \binom{n+1}{2k} \left( \frac{b}{a} \right)^{2k}$$

(3.944.12)

6. $$(-1)^n \frac{\partial^n}{\partial a^n} \left( \frac{b}{a^2+b^2} \right) = n! \left( \frac{a}{a^2+b^2} \right)^{n+1} \sum_{0 \le 2k \le n} (-1)^k \binom{n+1}{2k+1} \left( \frac{b}{a} \right)^{2k+1}$$

(3.944.11)

**0.433**

1. $$\frac{d^n}{dx^n} F\left(\sqrt{x}\right) = \frac{F^{(n)}(\sqrt{x})}{(2\sqrt{x})^n} - \frac{n(n-1)}{1!} \frac{F^{(n-1)}(\sqrt{x})}{(2\sqrt{x})^{n+1}} + \frac{(n+1)n(n-1)(n-2)}{2!} \frac{F^{(n-2)}(\sqrt{x})}{(2\sqrt{x})^{n+2}} - \cdots$$

AD (7364.1)

2. $$\frac{d^n}{dx^n} (1+a\sqrt{x})^{2n-1} = \frac{(2n-1)!!}{2^n} \frac{a}{\sqrt{x}} \left( a^2 - \frac{1}{x} \right)^{n-1}$$

AD (7364.2)

**0.434** $$\frac{d^n}{dx^n} y^p = p \binom{n-p}{n} \left\{ -\binom{n}{1} \frac{1}{p-1} y^{p-1} \frac{d^n y}{dx^n} + \binom{n}{2} \frac{1}{p-2} y^{p-2} \frac{d^n (y^2)}{dx^n} - \cdots \right\}$$

AD (737.1)

**0.435** $$\frac{d^n}{dx^n} \ln y = \left\{ \binom{n}{1} \frac{1}{1 \cdot y} \frac{d^n y}{dx^n} - \binom{n}{2} \frac{1}{2 \cdot y^2} \frac{d^n (y^2)}{dx^n} + \frac{d^n (y^3)}{dx^n} x^n - \cdots \right\}$$

AD (737.2)

**0.44 Integration by substitution**

**0.440**$^{11}$ Let $f(g(x))$ and $g(x)$ be continuous in $[a, b]$. Further, let $g'(x)$ exist and be continuous there.
Then $$\int_a^b f[g(x)] g'(x) \, dx = \int_{g(a)}^{g(b)} f(u) \, du$$
