# Trigonometric Functions
**164** ... **2.536**

3. $$\int \sin^p x \sin 2nx \, dx = 2n \left\{ \frac{\sin^{p+2} x}{p+2} \right.$$
$$\left. + \sum_{k=1}^{n-1} (-1)^k \frac{(4n^2 - 2^2)(4n^2 - 4^2) \dots [4n^2 - (2k)^2]}{(2k+1)!(2k+p+2)} \sin^{2k+p+2} x \right\}$$
TI (303)
$$= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p}{2} + n + 1\right)} \left\{ \sum_{k=0}^{n-1} \frac{(-1)^{k-1} \Gamma\left(\frac{p}{2} + n - 2k\right)}{2^{2k+1} \Gamma(p - 2k + 1)} \sin^{p-2k} x \cos(2n - 2k)x \right.$$
$$\left. - \frac{(-1)^k \Gamma\left(\frac{p}{2} + n - 2k - 1\right)}{2^{2k+2} \Gamma(p - 2k)} \sin^{p-2k-1} x \sin(2n - 2k - 1)x \right\}$$
$[p \text{ is not equal to } -2, -4, \dots, -2n]$
GU (332)(5c)

**2.536**

1. $$\int \sin^p x \cos ax \, dx = \frac{1}{p+1} \left\{ \sin^p x \sin ax - p \int \sin^{p-1} x \sin(a-1)x \, dx \right\}$$
GU (332)(6a)

2. $$\int \sin^p x \cos(2n+1)x \, dx$$
$$= \frac{\sin^{p+1} x}{p+1} + \sum_{k=1}^{n} (-1)^k \frac{[(2n+1)^2 - 1^2][(2n+1)^2 - 3^2] \dots [(2n+1)^2 - (2k-1)^2]}{(2k)!(2k+p+1)}$$
$$\times \sin^{2k+p+1} x$$
TI (301)
$$= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p+3}{2} + n\right)} \left\{ \sum_{k=0}^{n-1} \left[ \frac{(-1)^k \Gamma\left(\frac{p+1}{2} + n - 2k\right)}{2^{2k+1} \Gamma(p - 2k + 1)} \sin^{p-2k} x \sin(2n - 2k + 1)x \right.$$
$$\left. + \frac{(-1)^k \Gamma\left(\frac{p-1}{2} + n - 2k\right)}{2^{2k+2} \Gamma(p - 2k)} \sin^{p-2k-1} x \cos(2n - 2k)x \right]$$
$$\left. + \frac{(-1)^n \Gamma\left(\frac{p+3}{2} - n\right)}{2^{2n} \Gamma(p - 2n + 1)} \int \sin^{p-2n} x \cos x \, dx \right\}$$
$[p \text{ is not equal to } -3, -5, \dots, -(2n+1)]$
GU (332)(6c)
