# Trigonometric functions and powers
**225** ... **2.654**

**2.648**

1. $$\int \frac{x + \sin x}{1 + \cos x} \, dx = x \tan \frac{x}{2}$$

2. $$\int \frac{x - \sin x}{1 - \cos x} \, dx = -x \cot \frac{x}{2}$$ GU (333)(16)

**2.649** $$\int \frac{x^2 \, dx}{[(ax - b) \sin x + (a + bx) \cos x]^2} = \frac{x \sin x + \cos x}{b \left[ (ax - b) \sin x + (a + bx) \cos x \right]}$$ GU (333)(17)

**2.651** $$\int \frac{dx}{[a + (ax + b) \tan x]^2} = \frac{\tan x}{a \left[ a + (ax + b) \tan x \right]}$$ GU (333)(18)

**2.652** $$\int \frac{x \, dx}{\cos(x + t) \cos(x - t)} = \operatorname{cosec} 2t \left\{ x \ln \frac{\cos(x - t)}{\cos(x + t)} - L(x + t) + L(x - t) \right\}$$
$$\left[ t \neq n\pi; \quad |x| < \left| \frac{\pi}{2} - |t_0| \right| \right],$$

where $t_0$ is the value of the argument $t$, which is reduced by multiples of the argument $\pi$ to lie in the interval $\left(-\frac{\pi}{2}, \frac{\pi}{2}\right)$. LO III 288

**2.653**

1. $$\int \frac{\sin x}{\sqrt{x}} \, dx = \sqrt{2\pi} \, S\left(\sqrt{x}\right)$$ (cf. **8.251** 21)

2. $$\int \frac{\cos x}{\sqrt{x}} \, dx = \sqrt{2\pi} \, C\left(\sqrt{x}\right)$$ (cf. **8.251** 3)

**2.654** Notation: $\Delta = \sqrt{1 - k^2 \sin^2 x}, \quad k' = \sqrt{1 - k^2}$:

1. $$\int \frac{x \sin x \cos x}{\Delta} \, dx = -\frac{x\Delta}{k^2} + \frac{1}{k^2} \, E(x, k)$$

2. $$\int \frac{x \sin^3 x \cos x}{\Delta} \, dx = -\frac{k'^2}{9k^4} \, F(x, k) + \frac{2k^2 + 5}{9k^4} \, E(x, k) - \frac{1}{9k^4} \left[ 3\left(3 - \Delta^2\right) x + k^2 \sin x \cos x \right] \Delta$$

3. $$\int \frac{x \sin x \cos^3 x}{\Delta} \, dx = -\frac{k'^2}{9k^4} \, F(x, k) + \frac{7k^2 - 5}{9k^4} \, E(x, k) - \frac{1}{9k^4} \left[ 3\left(\Delta^2 - 3k'^2\right) x - k^2 \sin x \cos x \right] \Delta$$

4. $$\int \frac{x \sin x \, dx}{\Delta^3} = -\frac{x \cos x}{k'^2 \Delta} + \frac{1}{kk'^2} \arcsin(k \sin x)$$

5. $$\int \frac{x \cos x \, dx}{\Delta^3} = \frac{x \sin x}{\Delta} + \frac{1}{k} \ln(k \cos x + \Delta)$$

6. $$\int \frac{x \sin x \cos x \, dx}{\Delta^3} = \frac{x}{k^2 \Delta} - \frac{1}{k^2} \, F(x, k)$$

7. $$\int \frac{x \sin^3 x \cos x \, dx}{\Delta^3} = x \frac{2 - k^2 \sin^2 x}{k^4 \Delta} - \frac{1}{k^4} \left[ E(x, k) + F(x, k) \right]$$

8. $$\int \frac{x \sin x \cos^3 x \, dx}{\Delta^3} = x \frac{k^2 \sin^2 x + k^2 - 2}{k^4 \Delta} + \frac{k'^2}{k^4} \, F(x, k) + \frac{1}{k^4} \, E(x, k)$$
