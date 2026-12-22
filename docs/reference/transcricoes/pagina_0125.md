# Rational Functions
**76** ... **2.146**

4. $$\int \frac{x\, dx}{1+x^4} = \frac{1}{2} \arctan x^2$$

5. $$\int \frac{x\, dx}{1-x} = -\ln(1-x) - x$$

6. $$\int \frac{x\, dx}{1-x^2} = -\frac{1}{2} \ln \left(1-x^2\right)$$

7. $$\int \frac{x\, dx}{1-x^3} = -\frac{1}{6} \ln \frac{(1-x)^2}{1+x+x^2} - \frac{1}{\sqrt{3}} \arctan \frac{2x+1}{\sqrt{3}} \quad (\text{see also } \mathbf{2.126}\ 2)$$

8. $$\int \frac{x\, dx}{1-x^4} = \frac{1}{4} \ln \frac{1+x^2}{1-x^2} \quad (\text{see also } \mathbf{2.132}\ 2)$$

**2.146** For $m$ and $n$ natural numbers.

1. $$\int \frac{x^{m-1}\, dx}{1+x^{2n}} = -\frac{1}{2n} \sum_{k=1}^{n} \cos \frac{m\pi(2k-1)}{2n} \ln \left\{ 1 - 2x \cos \frac{2k-1}{2n}\pi + x^2 \right\}$$
$$+ \frac{1}{n} \sum_{k=1}^{n} \sin \frac{m\pi(2k-1)}{2n} \arctan \frac{x - \cos \frac{2k-1}{2n}\pi}{\sin \frac{2k-1}{2n}\pi}$$
$$[m < 2n] \quad \text{TI (44)a}$$

2. $$\int \frac{x^{m-1}\, dx}{1+x^{2n+1}} = (-1)^{m+1} \frac{\ln(1+x)}{2n+1} - \frac{1}{2n+1} \sum_{k=1}^{n} \cos \frac{m\pi(2k-1)}{2n+1} \ln \left\{ 1 - 2x \cos \frac{2k-1}{2n+1}\pi + x^2 \right\}$$
$$+ \frac{2}{2n+1} \sum_{k=1}^{n} \sin \frac{m\pi(2k-1)}{2n+1} \arctan \frac{x - \cos \frac{2k-1}{2n+1}\pi}{\sin \frac{2k-1}{2n+1}\pi}$$
$$[m \le 2n] \quad \text{TI (46)a}$$

3.$^{11}$ $$\int \frac{x^{m-1}\, dx}{1-x^{2n}} = \frac{1}{2n} \left\{ (-1)^{m+1} \ln(1+x) - \ln(1-x) \right\} - \frac{1}{2n} \sum_{k=1}^{n-1} \cos \frac{km\pi}{n} \ln \left( 1 - 2x \cos \frac{k\pi}{n} + x^2 \right)$$
$$+ \frac{1}{n} \sum_{k=1}^{n-1} \sin \frac{km\pi}{n} \arctan \left( \frac{x - \cos \frac{k\pi}{n}}{\sin \frac{k\pi}{n}} \right)$$
$$[m < 2n] \quad \text{TI (48)}$$

4. $$\int \frac{x^{m-1}\, dx}{1-x^{2n+1}} = -\frac{1}{2n+1} \ln(1-x)$$
$$+ (-1)^{m+1} \frac{1}{2n+1} \sum_{k=1}^{n} \cos \frac{m\pi(2k-1)}{2n+1} \ln \left( 1 + 2x \cos \frac{2k-1}{2n+1}\pi + x^2 \right)$$
$$+ (-1)^{m+1} \frac{2}{2n+1} \sum_{k=1}^{n} \sin \frac{m\pi(2k-1)}{2n+1} \arctan \frac{x + \cos \frac{2k-1}{2n+1}\pi}{\sin \frac{2k-1}{2n+1}\pi}$$
$$[m \le 2n] \quad \text{TI (50)}$$

**2.147**

1. $$\int \frac{x^m\, dx}{1-x^{2n}} = \frac{1}{2} \int \frac{x^m\, dx}{1-x^n} + \frac{1}{2} \int \frac{x^m\, dx}{1+x^n}$$

2. $$\int \frac{x^m\, dx}{(1+x^2)^n} = -\frac{1}{2n-m-1} \cdot \frac{x^{m-1}}{(1+x^2)^{n-1}} + \frac{m-1}{2n-m-1} \int \frac{x^{m-2}\, dx}{(1+x^2)^n} \quad \text{LA 139 (28)}$$
