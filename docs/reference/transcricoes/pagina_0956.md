# The function $\beta(x)$
**907** ... **8.377**

**Series representation**

**8.372**

1.$^{7}$ $$\beta(x) = \sum_{k=0}^{\infty} \frac{(-1)^k}{x+k} \qquad [-x \notin \mathbb{N}] \qquad \text{NH 37, 101(1)}$$

2.$^{7}$ $$\beta(x) = \sum_{k=0}^{\infty} \frac{1}{(x+2k)(x+2k+1)} \qquad [-x \notin \mathbb{N}] \qquad \text{NH 101(2)}$$

3.$^{8}$ $$\beta(x) = \frac{1}{2} \sum_{k=0}^{\infty} \frac{k!}{x(x+1)\ldots(x+k)} \frac{1}{2^k} \qquad [-x \notin \mathbb{N}]$$

$[\beta$ has simple poles at $x = -n$ with residue $(-1)^n]$ NH 246(7)

**8.373**

1.$^{6}$ $$\beta(x+1) = \ln 2 + \sum_{k=1}^{\infty} (-1)^k (1 - 2^{-k}) \zeta(k+1) x^k \qquad [|x| < 1] \qquad \text{NH 37(5)}$$

2.$^{6}$ $$\beta(x+1) = \ln 2 - 1 + \frac{1}{2x} - \frac{\pi}{2 \sin \pi x} + \frac{1}{1-x^2} - \sum_{k=1}^{\infty} \left[1 - (1 - 2^{-2k}) \zeta(2k+1)\right] x^{2k}$$

$[0 < |x| < 2; \quad x \neq \pm 1]$ NH 38(11)

**8.374** $$\frac{d^n}{dx^n} \beta(x) = (-1)^n n! \sum_{k=0}^{\infty} \frac{(-1)^k}{(x+k)^{n+1}} \qquad [-x \in \mathbb{N}] \qquad \text{NH 37(2)}$$

**8.375** Representation in the form of a finite sum:

1.$^{6}$ $$\beta\left(\frac{p}{q}\right) = \frac{\pi}{2 \sin \frac{p\pi}{q}} - \sum_{k=0}^{\lfloor \frac{q-1}{2} \rfloor} \cos \frac{p(2k+1)\pi}{q} \ln \sin \frac{(2k+1)\pi}{2q}$$

$[q = 2, 3, \ldots, p = 1, 2, 3, \ldots, q-1]$ (see also **8.362** 5–7) NH 23(9)

2. $$\beta(n) = (-1)^{n+1} \ln 2 + \sum_{k=1}^{n-1} \frac{(-1)^{k+n+1}}{k}$$

**Functional relations**

**8.376** $$\sum_{k=0}^{2n} (-1)^k \beta\left(\frac{x+k}{2n+1}\right) = (2n+1) \beta(x) \qquad \text{NH 19}$$

**8.377** $$\sum_{k=1}^{n} \beta(2^k x) = \psi(2^n x) - \psi(x) - n \ln 2 \qquad \text{NH 20(10)}$$
