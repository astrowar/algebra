# Sines and cosines of multiple angles and functions of the argument
**165** ... **2.537**

3. $$\int \sin^p x \cos 2nx \, dx$$

$$= \int \sin^p x \, dx + \sum_{k=1}^{n} (-1)^k \frac{4n^2 \cdot (4n^2 - 2^2) \dots [4n^2 - (2k-2)^2]}{(2k)!} \int \sin^{2k+p} x \, dx$$

TI (300)

$$= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p}{2} + n + 1\right)} \left\{ \sum_{k=0}^{n-1} \left[ \frac{(-1)^k \Gamma\left(\frac{p}{2} + n - 2k\right)}{2^{2k+1} \Gamma(p-2k+1)} \sin^{p-2k} x \sin(2n-2k)x \right.$$

$$\left. + \frac{(-1)^k \Gamma\left(\frac{p}{2} + n - 2k - 1\right)}{2^{2k+2} \Gamma(p-2k)} \sin^{p-2k-1} x \cos(2n-2k-1)x \right]$$

$$\left. + \frac{(-1)^n \Gamma\left(\frac{p}{2} - n + 1\right)}{2^{2n} \Gamma(p-2n+1)} \int \sin^{p-2n} x \, dx \right\}$$

GU (332)(6c)

**2.537**

1. $$\int \cos^p x \sin ax \, dx = \frac{1}{p+a} \left\{ -\cos^p x \cos ax + p \int \cos^{p-1} x \sin(a-1)x \, dx \right\}$$

GU (332)(7a)

2. $$\int \cos^p x \sin(2n+1)x \, dx$$

$$= (-1)^{n+1} \left\{ \frac{\cos^{p+1} x}{p+1} \right.$$

$$\left. + \sum_{k=1}^{n} (-1)^k \frac{[(2n+1)^2 - 1^2] \, [(2n+1)^2 - 3^2] \dots [(2n+1)^2 - (2k-1)^2]}{(2k)! (2k+p+1)} \cos^{2k+p+1} x \right\}$$

TI (295)

$$= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p+3}{2} + n\right)} \left\{ -\sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p+1}{2} + n - k\right)}{2^{2k+1} \Gamma(p-2k+1)} \cos^{p-k} x \cos(2n-k+1)x \right.$$

$$\left. + \frac{\Gamma\left(\frac{p+3}{2}\right)}{2^n \Gamma(p-n+1)} \int \cos^{p-n} x \sin(n+1)x \, dx \right\}$$

$$[p \text{ is not equal to } -3, -5, \dots, -(2n+1)]$$

GU (332)(7b)a
