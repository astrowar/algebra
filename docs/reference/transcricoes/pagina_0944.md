# Functional relations involving the gamma function
**895** ... **8.331**

**8.326**

1. $$\frac{\frac{[\Gamma(x)]^2}{\Gamma(2x)}}{\mathrm{B}(x+iy,\, x-iy)} = \left|\frac{\Gamma(x)}{\Gamma(x-iy)}\right|^2 = \prod_{k=0}^{\infty} \left(1 + \frac{y^2}{(x+k)^2}\right)$$
$[x, y \text{ are real}, \quad x \neq 0, -1, -2, \ldots]$
LO V, NH 63(4)

2.$^{11}$ $$\frac{\Gamma(x+iy)}{\Gamma(x)} = \frac{x e^{-iCy}}{x+iy} \prod_{n=1}^{\infty} \frac{\exp\left(\frac{iy}{n}\right)}{1 + \frac{iy}{x+n}}$$
$[x, y \text{ are real}, \quad x \neq 0, -1, -2, \ldots]$
MO 2

**8.327** Asymptotic representation for large arguments:

1.* $$\Gamma(z) \sim z^{z-\frac{1}{2}} e^{-z} \sqrt{2\pi} \left\{1 + \frac{1}{12z} + \frac{1}{288z^2} - \frac{139}{51840z^3} - \frac{571}{2488320z^4} + O\left(z^{-5}\right)\right\}$$
$[|\arg z| < \pi]$
WH

For $z$ real and positive, the remainder of the series is less than the last term that is retained.

2.* $n! \sim \sqrt{2\pi n} \left(\frac{n}{e}\right)^n$ or equivalently $\Gamma(n+1) \sim \sqrt{2\pi n} \left(\frac{n}{e}\right)^n$
$[\text{Stirling's asymptotic formula for } n \gg 0]$
AS 6.1.38

3.* $$\ln \Gamma(z) \sim \left(z - \frac{1}{2}\right) \ln z - z + \frac{1}{2} \ln(2\pi) + \frac{1}{12z} - \frac{1}{360z^3} + \frac{1}{1260z^5} - \frac{1}{1680z^7} + \cdots$$
$[z \to \infty, \quad |\arg z| < \pi]$
AS 6.1.38

**8.328**

1. $$\lim_{|y| \to \infty} |\Gamma(x+iy)| e^{\frac{\pi}{2}|y|} |y|^{\frac{1}{2}-x} = \sqrt{2\pi}$$
$[x \text{ and } y \text{ are real}]$
MO 6

2. $$\lim_{|z| \to \infty} \frac{\Gamma(z+a)}{\Gamma(z)} e^{-a \ln z} = 1$$
MO 6

**8.33 Functional relations involving the gamma function**

**8.331**

1. $$\Gamma(x+1) = x \Gamma(x)$$

2.* $$\begin{aligned} \Gamma(x+a) &= (x+a-1)\Gamma(x+a-1) \\ &= \frac{\Gamma(x+a+1)}{(x+a)} \end{aligned}$$

3.* $$\begin{aligned} \Gamma(x-a) &= (x-a-1)\Gamma(x-a-1) \\ &= \frac{\Gamma(x-a+1)}{(x-a)} \end{aligned}$$
