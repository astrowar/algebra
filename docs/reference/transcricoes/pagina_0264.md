# Trigonometric functions and powers
**215** ... **2.633**

4. $$\int x^n \sin^{2m} x \, dx = \binom{2m}{m} \frac{x^{n+1}}{2^{2m}(n+1)} + \frac{(-1)^m}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^k \binom{2m}{k} \int x^n \cos(2m-2k)x \, dx$$

(see **2.633** 2) TI 333

5. $$\int x^n \sin^{2m+1} x \, dx = \frac{(-1)^m}{2^{2m}} \sum_{k=0}^{m} (-1)^k \binom{2m+1}{k} \int x^n \sin(2m-2k+1)x \, dx$$

(see **2.633** 1) TI 333

6. $$\int x^n \cos^{2m} x \, dx = \binom{2m}{m} \frac{x^{n+1}}{2^{2m}(n+1)} + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \int x^n \cos(2m-2k)x \, dx$$

(see **2.633** 2) TI 333

7. $$\int x^n \cos^{2m+1} x \, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \int x^n \cos(2m-2k+1)x \, dx$$

(see **2.633** 2) TI 333

**2.632**

1. $$\int x^{\mu-1} \sin \beta x \, dx = \frac{i}{2} (i\beta)^{-\mu} \gamma(\mu, i\beta x) - \frac{i}{2} (-i\beta)^{-\mu} \gamma(\mu, -i\beta x)$$

$$[\operatorname{Re} \mu > -1, \quad x > 0]$$ ET I 317(2)

2. $$\int x^{\mu-1} \sin ax \, dx = -\frac{1}{2a^{\mu}} \left\{ \exp\left[\frac{\pi i}{2}(\mu-1)\right] \Gamma(\mu, -iax) + \exp\left[\frac{\pi i}{2}(1-\mu)\right] \Gamma(\mu, iax) \right\}$$

$$[\operatorname{Re} \mu < 1, \quad a > 0, \quad x > 0]$$ ET I 317(3)

3. $$\int x^{\mu-1} \cos \beta x \, dx = \frac{1}{2} \left\{ (i\beta)^{-\mu} \gamma(\mu, i\beta x) + (-i\beta)^{-\mu} \gamma(\mu, -i\beta x) \right\}$$

$$[\operatorname{Re} \mu > 0, \quad x > 0]$$ ET I 319(22)

4. $$\int x^{\mu-1} \cos ax \, dx = -\frac{1}{2a^{\mu}} \left\{ \exp\left(i\mu \frac{\pi}{2}\right) \Gamma(\mu, -iax) + \exp\left(-i\mu \frac{\pi}{2}\right) \Gamma(\mu, iax) \right\}$$ ET I 319(23)

**2.633**

1. $$\int x^n \sin ax \, dx = -\sum_{k=0}^{n} k! \binom{n}{k} \frac{x^{n-k}}{a^{k+1}} \cos\left(ax + \frac{1}{2}k\pi\right)$$ TI (487)

2.$^{8}$ $$\int x^n \cos ax \, dx = \sum_{k=0}^{n} k! \binom{n}{k} \frac{x^{n-k}}{a^{k+1}} \sin\left(ax + \frac{1}{2}k\pi\right)$$ TI (486)

3. $$\int x^{2n} \sin x \, dx = (2n)! \left\{ \sum_{k=0}^{n} (-1)^{k+1} \frac{x^{2n-2k}}{(2n-2k)!} \cos x + \sum_{k=0}^{n-1} (-1)^k \frac{x^{2n-2k-1}}{(2n-2k-1)!} \sin x \right\}$$
