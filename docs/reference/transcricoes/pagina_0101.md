# Trigonometric and Hyperbolic Functions
**52** ... **1.481**

2. $$\Pi(x) = \pi - \Pi(-x) \qquad [x < 0]$$ LO III 183, LOI 193

**1.481** Functional relations

1. $$\sin \Pi(x) = \frac{1}{\cosh x}$$ LO III 297
2. $$\cos \Pi(x) = \tanh x$$ LO III 297
3. $$\tan \Pi(x) = \frac{1}{\sinh x}$$ LO III 297
4. $$\cot \Pi(x) = \sinh x$$ LO III 297
5. $$\sin \Pi(x+y) = \frac{\sin \Pi(x) \sin \Pi(y)}{1 + \cos \Pi(x) \cos \Pi(y)}$$ LO III 297
6. $$\cos \Pi(x+y) = \frac{\cos \Pi(x) + \cos \Pi(y)}{1 + \cos \Pi(x) \cos \Pi(y)}$$ LO III 183

**1.482** Connection with the Gudermannian.
$$\operatorname{gd}(-x) = \Pi(x) - \frac{\pi}{2}$$
(Definite) integral of the angle of parallelism: cf. **4.581** and **4.561**.

**1.49 The hyperbolic amplitude (the Gudermannian) $\operatorname{gd} x$**

**1.490** Definition.

1. $$\operatorname{gd} x = \int_0^x \frac{dt}{\cosh t} = 2 \arctan e^x - \frac{\pi}{2}$$ JA
2. $$x = \int_0^{\operatorname{gd} x} \frac{dt}{\cos t} = \ln \tan \left( \frac{\operatorname{gd} x}{2} + \frac{\pi}{4} \right)$$ JA

**1.491** Functional relations.

1. $$\cosh x = \sec(\operatorname{gd} x)$$ AD (343.1), JA
2. $$\sinh x = \tan(\operatorname{gd} x)$$ AD (343.2), JA
3. $$e^x = \sec(\operatorname{gd} x) + \tan(\operatorname{gd} x) = \tan \left( \frac{\pi}{4} + \frac{\operatorname{gd} x}{2} \right) = \frac{1 + \sin(\operatorname{gd} x)}{\cos(\operatorname{gd} x)}$$ AD (343.5), JA
4. $$\tanh x = \sin(\operatorname{gd} x)$$ AD (343.3), JA
5. $$\tanh \frac{x}{2} = \tan \left( \frac{1}{2} \operatorname{gd} x \right)$$ AD (343.4), JA
6. $$\arctan(\tanh x) = \frac{1}{2} \operatorname{gd} 2x$$ AD (343.6a)

**1.492** If $\gamma = \operatorname{gd} x$, then $ix = \operatorname{gd} i\gamma$ JA

**1.493** Series expansion.

1. $$\frac{\operatorname{gd} x}{2} = \sum_{k=0}^{\infty} \frac{(-1)^k}{2k+1} \tanh^{2k+1} \frac{x}{2}$$ JA
