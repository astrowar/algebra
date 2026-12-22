# Elliptic and pseudo-elliptic integrals
**197** ... **2.586**

2. $$\int \frac{a + \sin x}{\Delta}\, dx = a F(x, k) + \frac{1}{2k} \ln \frac{\Delta - k \cos x}{\Delta + k \cos x}$$

3. $$\int \frac{(a + \sin x)^2}{\Delta}\, dx = \frac{1 + k^2 a^2}{k^2} F(x, k) - \frac{1}{k^2} E(x, k) + \frac{a}{k} \ln \frac{\Delta - k \cos x}{\Delta + k \cos x}$$

4.$^{6}$ $$\int \frac{dx}{(a + \sin x)\, \Delta} = \frac{1}{a} \Pi\left(x, \frac{1}{a^2}, k\right) - \int \frac{\sin x\, dx}{\left(a^2 - \sin^2 x\right) \Delta},$$

where

5. $$\int \frac{\sin x\, dx}{\left(a^2 - \sin^2 x\right) \Delta} = \frac{-1}{2\sqrt{(1 - a^2)\left(1 - a^2 k^2\right)}} \ln \frac{\sqrt{1 - a^2}\, \Delta - \sqrt{1 - k^2 a^2} \cos x}{\sqrt{1 - a^2}\, \Delta + \sqrt{1 - k^2 a^2} \cos x}$$

**2.586**

1. $$\begin{aligned} \int \frac{dx}{(a + \sin x)^n\, \Delta} = \frac{1}{(n - 1)\left(1 - a^2\right)\left(1 - a^2 k^2\right)} \Biggl[ & - \frac{\cos x\, \Delta}{(a + \sin x)^{n-1}} \\ & - (2n - 3)\left(1 + k^2 - 2a^2 k^2\right) a \int \frac{dx}{(a + \sin x)^{n-1}\, \Delta} \\ & - (n - 2)\left(6a^2 k^2 - k^2 - 1\right) \int \frac{dx}{(a + \sin x)^{n-2}\, \Delta} \\ & - (10 - 4n) a k^2 \int \frac{dx}{(a + \sin x)^{n-3}\, \Delta} - (n - 3) k^2 \int \frac{dx}{(a + \sin x)^{n-4}\, \Delta} \Biggr] \\ & \quad \left[ n \neq 1, \quad a \neq \pm 1, \quad a \neq \pm \frac{1}{k} \right] \end{aligned}$$

This integral can be reduced to the integrals:

2. $$\begin{aligned} \int \frac{dx}{(a + \sin x)^2\, \Delta} = \frac{1}{\left(1 - a^2\right)\left(1 - a^2 k^2\right)} \Biggl[ & - \frac{\cos x\, \Delta}{a + \sin x} - a\left(1 + k^2 - 2a^2 k^2\right) \int \frac{dx}{(a + \sin x)\, \Delta} \\ & - 2a k^2 \int \frac{(a + \sin x)\, dx}{\Delta} + k^2 \int \frac{(a + \sin x)^2\, dx}{\Delta} \Biggr] \end{aligned}$$

(see **2.585** 2, 3, 4)

3. $$\begin{aligned} \int \frac{dx}{(a + \sin x)^3\, \Delta} = \frac{1}{2\left(1 - a^2\right)\left(1 - a^2 k^2\right)} \Biggl[ & - \frac{\cos x\, \Delta}{(a + \sin x)^2} - 3a\left(1 + k^2 - 2a^2 k^2\right) \int \frac{dx}{(a + \sin x)^2\, \Delta} \\ & - \left(6a^2 k^2 - k^2 - 1\right) \int \frac{dx}{(a + \sin x)\, \Delta} + 2a k^2 F(x, k) \Biggr] \end{aligned}$$

(see **2.585** 4 and **2.586** 2)

For $a = \pm 1$, we have:

4. $$\begin{aligned} \int \frac{dx}{(1 \pm \sin x)^n\, \Delta} = \frac{1}{(2n - 1) {k'}^2} \Biggl[ & \mp \frac{\cos x\, \Delta}{(1 \pm \sin x)^n} + (n - 1)\left(1 - 5k^2\right) \int \frac{dx}{(1 \pm \sin x)^{n-1}\, \Delta} \\ & + 2(2n - 3) k^2 \int \frac{dx}{(1 \pm \sin x)^{n-2}\, \Delta} - (n - 2) k^2 \int \frac{dx}{(1 \pm \sin x)^{n-3}\, \Delta} \Biggr] \end{aligned}$$

GU (241)(6a)

This integral can be reduced to the following integrals:
