# Hyperbolic functions, exponentials, and powers
**389** ... **3.558**

3. $$\begin{aligned} \int_0^\infty \left[ e^{-x} \tan \frac{m}{2n}\pi - \frac{e^{-px} \sin \frac{m}{n}\pi}{\cosh x + \cos \frac{m}{n}\pi} \right] \cdot \frac{dx}{x} \\ = \tan \left( \frac{m}{2n}\pi \right) \ln(2n) + 2\sum_{k=1}^{n-1} (-1)^{k-1} \sin \left( \frac{km}{n}\pi \right) \ln \frac{\Gamma \left( \frac{p+n+k}{2n} \right)}{\Gamma \left( \frac{p+k}{2n} \right)} \quad [m+n \ \mathrm{odd}] \\ = \tan \left( \frac{m}{2n}\pi \right) \ln n + 2\sum_{k=1}^{\frac{n-1}{2}} (-1)^{k-1} \sin \left( \frac{km}{n}\pi \right) \ln \frac{\Gamma \left( \frac{p+n-k}{n} \right)}{\Gamma \left( \frac{p+k}{n} \right)} \quad [m+n \ \mathrm{even}] \end{aligned}$$

BI (96)(3)

4. $$\int_0^\infty \frac{1+e^{-x}}{\cosh x + \cos a} \cdot \frac{dx}{x^{1-p}} = 2\sec \frac{a}{2}\, \Gamma(p) \sum_{k=1}^\infty (-1)^{k-1} \frac{\cos \left( k-\frac{1}{2} \right) a}{k^p}$$
$$[p>0]$$

LI (96)(5)

5. $$\int_0^\infty \frac{x^q e^{-\frac{x}{2}} \cosh \frac{x}{2}}{\cosh x + \cos \lambda}\, dx = \frac{\Gamma(q+1)}{\cos \frac{\lambda}{2}} \sum_{k=1}^\infty (-1)^{k-1} \frac{\cos \left( k-\frac{1}{2} \right) \lambda}{k^{q+1}}$$
$$[q>-1]$$

LI (96)(5)a

6. $$\int_0^\infty x\, \frac{e^{-x} - \cos a}{\cosh x - \cos a}\, dx = |a|\pi - \frac{a^2}{2} - \frac{\pi^2}{3}$$

BI (88)(8)

7. $$\int_0^\infty x^{2m+1} \frac{e^{-x} - \cos a\pi}{\cosh x - \cos a\pi}\, dx = 2\cdot (2m+1)! \sum_{k=1}^\infty \frac{\cos ka\pi}{k^{2m+2}}$$

BI (88)(6)

**3.558**

1. $$\int_0^\infty x\, \frac{1-e^{-nx}}{\sinh^2 \frac{x}{2}}\, dx = \frac{2n\pi^2}{3} - 4\sum_{k=1}^{n-1} \frac{n-k}{k^2}$$

BI (85)(3)

2. $$\int_0^\infty x\, \frac{1-(-1)^n e^{-nx}}{\cosh^2 \frac{x}{2}}\, dx = \frac{n\pi^2}{3} + 4\sum_{k=1}^{n-1} (-1)^k \frac{n-k}{k^2}$$

LI (85)(1)

3. $$\int_0^\infty x^2 \frac{1-e^{-nx}}{\sinh^2 \frac{x}{2}}\, dx = 8n\, \zeta(3) - 8\sum_{k=1}^{n-1} \frac{n-k}{k^3}$$

BI (85)(5)

4. $$\int_0^\infty x^2 e^x \frac{1-e^{-2nx}}{\sinh^2 x}\, dx = 8n \sum_{k=1}^\infty \frac{1}{(2k-1)^3} - 8\sum_{k=1}^{n-1} \frac{n-k}{(2k-1)^3}$$

LI (85)(6)

5. $$\int_0^\infty x^2 \frac{1+(-1)^n e^{-nx}}{\cosh^2 \frac{x}{2}}\, dx = 6n\, \zeta(3) - 8\sum_{k=1}^{n-1} \frac{n-k}{k^3}$$

LI (85)(4)

6. $$\int_0^\infty x^3 \frac{1-e^{-nx}}{\sinh^2 \frac{x}{2}}\, dx = \frac{4}{15} n\pi^4 - 24\sum_{k=1}^{n-1} \frac{n-k}{k^4}$$

BI (85)(9)

7. $$\int_0^\infty x^3 \frac{1+(-1)^n e^{-nx}}{\cosh^2 \frac{x}{2}}\, dx = \frac{7}{30} n\pi^4 + 24\sum_{k=1}^{n-1} (-1)^k \frac{n-k}{k^4}$$

BI (85)(8)
