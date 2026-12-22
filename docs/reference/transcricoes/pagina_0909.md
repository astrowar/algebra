# Elliptic Integrals and Functions
**860** ... **8.112**

2. The elliptic integral of the first kind:

$$F(\varphi, k) = \int_0^{\varphi} \frac{d\alpha}{\sqrt{1 - k^2 \sin^2 \alpha}} = \int_0^{\sin \varphi} \frac{dx}{\sqrt{(1 - x^2)(1 - k^2 x^2)}}$$

3. The elliptic integral of the second kind:

$$E(\varphi, k) = \int_0^{\varphi} \sqrt{1 - k^2 \sin^2 \alpha}\, d\alpha = \int_0^{\sin \varphi} \frac{\sqrt{1 - k^2 x^2}}{\sqrt{1 - x^2}}\, dx$$

FI II 135

4.$^{11}$ The elliptic integral of the third kind:

$$\Pi(\varphi, n, k) = \int_0^{\varphi} \frac{d\alpha}{(1 - n \sin^2 \alpha)\sqrt{1 - k^2 \sin^2 \alpha}} = \int_0^{\sin \varphi} \frac{dx}{(1 - n x^2)\sqrt{(1 - x^2)(1 - k^2 x^2)}}$$

BY (110.04)

5. $$D(\varphi, k) = \frac{F(\varphi, k) - E(\varphi, k)}{k^2} = \int_0^{\varphi} \frac{\sin^2 \alpha\, d\alpha}{\sqrt{1 - k^2 \sin^2 \alpha}} = \int_0^{\sin \varphi} \frac{x^2\, dx}{\sqrt{(1 - x^2)(1 - k^2 x^2)}}$$

6.* $$\int_0^{\pi/2} \frac{dx}{\sqrt{a^2 + \sin^2 x}} \arctan\left(\frac{b}{\sqrt{a^2 + \sin^2 x}}\right) = \frac{\pi}{2|a|} F\left(\arcsin\left(\frac{b}{\sqrt{a^2 + b^2 + 1}}\right), \frac{i}{a}\right)$$

$[a$ and $b$ are real$]$

**8.112** Complete elliptic integrals

1. $$\boldsymbol{K}(k) = F\left(\frac{\pi}{2}, k\right) = \boldsymbol{K}'(k')$$

2. $$\boldsymbol{E}(k) = E\left(\frac{\pi}{2}, k\right) = \boldsymbol{E}'(k')$$

3. $$\boldsymbol{K}'(k) = F\left(\frac{\pi}{2}, k'\right) = \boldsymbol{K}(k')$$

4. $$\boldsymbol{E}'(k) = E\left(\frac{\pi}{2}, k'\right) = \boldsymbol{E}(k')$$

5. $$\boldsymbol{D} = D\left(\frac{\pi}{2}, k\right) = \frac{\boldsymbol{K} - \boldsymbol{E}}{k^2}$$

In writing complete elliptic integrals, the modulus $k$, which acts as an independent variable, is often omitted, and we write

$$\boldsymbol{K}\,(\equiv \boldsymbol{K}(k)), \quad \boldsymbol{K}'\,(\equiv \boldsymbol{K}'(k)), \quad \boldsymbol{E}\,(\equiv \boldsymbol{E}(k)), \quad \boldsymbol{E}'\,(\equiv \boldsymbol{E}'(k)).$$

**Series representations**

**8.113**

1. $$\boldsymbol{K} = \frac{\pi}{2} \left\{1 + \left(\frac{1}{2}\right)^2 k^2 + \left(\frac{1 \cdot 3}{2 \cdot 4}\right)^2 k^4 + \cdots + \left(\frac{(2n - 1)!!}{2^n n!}\right)^2 k^{2n} + \cdots\right\} = \frac{\pi}{2} F\left(\frac{1}{2}, \frac{1}{2}; 1; k^2\right)$$

FI II 487, WH 499
