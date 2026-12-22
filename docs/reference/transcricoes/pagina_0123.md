# Rational Functions
**74** ... **2.134**

**2.134**

1. $$\int \frac{dx}{z_4^2} = \frac{x}{4az_4} + \frac{3}{4a}\int \frac{dx}{z_4}$$ (see **2.132** 1)

2. $$\int \frac{x\,dx}{z_4^2} = \frac{x^2}{4az_4} + \frac{1}{2a}\int \frac{x\,dx}{z_4}$$ (see **2.132** 2)

3. $$\int \frac{x^2\,dx}{z_4^2} = \frac{x^3}{4az_4} + \frac{1}{4a}\int \frac{x^2\,dx}{z_4}$$ (see **2.132** 3)

4. $$\int \frac{x^3\,dx}{z_4^2} = \frac{x^4}{4az_4} = -\frac{1}{4bz_4}$$

**2.135** $$\int \frac{dx}{x^n z_4^m} = -\frac{1}{(n-1)ax^{n-1}z_4^{m-1}} - \frac{b(4m+n-5)}{(n-1)a}\int \frac{dx}{x^{n-4}z_4^m}$$

For $n=1$
$$\int \frac{dx}{xz_4^m} = \frac{1}{a}\int \frac{dx}{xz_4^{m-1}} - \frac{b}{a}\int \frac{dx}{x^{-3}z_4^m}$$

**2.136**

1. $$\int \frac{dx}{xz_4} = \frac{\ln x}{a} - \frac{\ln z_4}{4a} = \frac{1}{4a}\ln \frac{x^4}{z_4}$$

2. $$\int \frac{dx}{x^2 z_4} = -\frac{1}{ax} - \frac{b}{a}\int \frac{x^2\,dx}{z_4}$$ (see **2.132** 3)

**2.14 Forms containing the binomial $1 \pm x^n$**

**2.141**

1. $$\int \frac{dx}{1+x} = \ln(1+x)$$

2.$^{11}$ $$\int \frac{dx}{1+x^2} = \arctan x = -\arctan\left(\frac{1}{x}\right)$$ (see also **2.124** 1)

3. $$\int \frac{dx}{1+x^3} = \frac{1}{3}\ln \frac{1+x}{\sqrt{1-x+x^2}} + \frac{1}{\sqrt{3}}\arctan \frac{x\sqrt{3}}{2-x}$$ (see also **2.126** 1)

4. $$\int \frac{dx}{1+x^4} = \frac{1}{4\sqrt{2}}\ln \frac{1+x\sqrt{2}+x^2}{1-x\sqrt{2}+x^2} + \frac{1}{2\sqrt{2}}\arctan \frac{x\sqrt{2}}{1-x^2}$$

(see also **2.132** 1)

**2.142** $$\int \frac{dx}{1+x^n} = -\frac{2}{n}\sum_{k=0}^{\frac{n}{2}-1} P_k \cos\left(\frac{2k+1}{n}\pi\right) + \frac{2}{n}\sum_{k=0}^{\frac{n}{2}-1} Q_k \sin\left(\frac{2k+1}{n}\pi\right)$$

for $n$ a positive even number
TI (43)a

$$= \frac{1}{n}\ln(1+x) - \frac{2}{n}\sum_{k=0}^{\frac{n-3}{2}} P_k \cos\left(\frac{2k+1}{n}\pi\right) + \frac{2}{n}\sum_{k=0}^{\frac{n-3}{2}} Q_k \sin\left(\frac{2k+1}{n}\pi\right)$$

for $n$ a positive odd number
TI (45)
