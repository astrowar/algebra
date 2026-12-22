# Trigonometric Functions
**402** ... **3.643**

**3.643**

1. $$\int_0^{\pi/2} \frac{\cos^p x \cos px \, dx}{1 - 2a \cos 2x + a^2} = \frac{\pi}{2^{p+1}} \cdot \frac{(1+a)^{p-1}}{1-a} \qquad [a^2 < 1, \quad p > -1] \qquad \text{GW (332)(33c)}$$

2. $$\begin{aligned} \int_0^{\pi/2} \frac{\sin^{2n} x \cos^{\mu} x \cos \beta x}{(1 - 2a \cos 2x + a^2)^m} \, dx &= \frac{(-1)^n \pi (1-a)^{2n-2m+1}}{2^{2m-\beta-1} (1+a)^{2m+\beta+1}} \sum_{k=0}^{m-1} \sum_{l=0}^{m-k-1} \binom{\beta}{k} \binom{2n}{l} \\ &\quad \times \binom{2m-k-l-2}{m-1(-2)^l} (a-1)^k \end{aligned}$$

$$[a^2 < 1, \quad \beta = 2m - 2n - \mu - 2, \quad \mu > -1] \qquad \text{GW (332)(33)}$$

**3.644**

1. $$\int_0^{\pi} \frac{\sin^m x}{p + q \cos x} \, dx = 2^{m-2} \frac{p}{q^2} \sum_{\nu=1}^{k} \left( \frac{p^2 - q^2}{-4q^2} \right)^{\nu-1} \mathrm{B}\left( \frac{m+1-2\nu}{2}, \frac{m+1-2\nu}{2} \right) + \left( \frac{p^2 - q^2}{-q^2} \right)^k A$$

where $A = \begin{cases} \dfrac{\pi p}{q^2} \left( 1 - \sqrt{1 - \dfrac{q^2}{p^2}} \right) & \text{if } m = 2k+2 \\[2ex] \dfrac{1}{q} \ln \dfrac{p+q}{p-q} & \text{if } m = 2k+1 \end{cases}$

$$[k \ge 1, \quad q \ne 0, \quad p^2 - q^2 \ge 0]$$

2. $$\int_0^{\pi} \frac{\sin^m x}{1 + \cos x} \, dx = 2^{m-1} \mathrm{B}\left( \frac{m-1}{2}, \frac{m+1}{2} \right) \qquad [m \ge 2]$$

3. $$\int_0^{\pi} \frac{\sin^m x}{1 - \cos x} \, dx = 2^{m-1} \mathrm{B}\left( \frac{m-1}{2}, \frac{m+1}{2} \right) \qquad [m \ge 2]$$

4. $$\int_0^{\pi} \frac{\sin^2 x}{p + q \cos x} \, dx = \frac{p\pi}{q^2} \left( 1 - \sqrt{1 - \frac{q^2}{p^2}} \right)$$

5. $$\int_0^{\pi} \frac{\sin^3 x}{p + q \cos x} \, dx = 2\frac{p}{q^2} + \frac{1}{q} \left( 1 - \frac{p^2}{q^2} \right) \ln \frac{p+q}{p-q}$$

**3.645**

$$\int_0^{\pi} \frac{\cos^n x \, dx}{(a + b \cos x)^{n+1}} = \frac{\pi}{2^n (a+b)^n \sqrt{a^2 - b^2}} \sum_{k=0}^{n} (-1)^k \frac{(2n-2k-1)!! (2k-1)!!}{(n-k)! \, k!} \left( \frac{a+b}{a-b} \right)^k$$

$$[a^2 > b^2] \qquad \text{LI (64)(16)}$$

**3.646**

1. $$\int_0^{\pi/2} \frac{\cos^n x \sin nx \sin 2x}{1 - 2a \cos 2x + a^2} \, dx = \frac{\pi}{4a} \left[ \left( \frac{1+a}{2} \right)^n - \frac{1}{2^n} \right] \qquad [a^2 < 1] \qquad \text{BI (50)(6)}$$

2. $$\int_0^{\pi/2} \frac{1 - a \cos 2nx}{1 - 2a \cos 2nx + a^2} \cos^m x \cos mx \, dx = \frac{\pi}{2^{m+2}} \sum_{k=1}^{\infty} \binom{m}{kn} a^k + \frac{\pi}{2^{m+1}}$$

$$[a^2 < 1] \qquad \text{LI (50)(7)}$$

**3.647**

$$\int_0^{\pi/2} \frac{\cos^p x \cos px \, dx}{a^2 \sin^2 x + b^2 \cos^2 x} = \frac{\pi}{2b} \cdot \frac{a^{p-1}}{(a+b)^p} \qquad [p > -1, \quad a > 0, \quad b > 0] \qquad \text{BI (47)(20)}$$
