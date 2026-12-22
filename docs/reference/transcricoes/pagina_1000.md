# Recursion relations for the coefficients $A_{2r}^{(2n)}$, $A_{2r+1}^{(2n+1)}$, $B_{2r+1}^{(2n+1)}$, $B_{2r+2}^{(2n+2)}$
**951** ... **8.621**

## 8.61 Periodic Mathieu functions

**8.610** In general, Mathieu's equation **8.60** does not have periodic solutions. If $k$ is a real number, there exist infinitely many *eigenvalues* $a$, not identically equal to zero, corresponding to the periodic solutions
$$y(z) = y(2\pi + z).$$
If $k$ is nonzero, there are no other linearly independent periodic solutions. Periodic solutions of Mathieu's equations are called *Mathieu's periodic functions* or *Mathieu functions of the first kind*, or, more simply, *Mathieu functions*.

**8.611** Mathieu's equation has four series of distinct periodic solutions:

1. $$\operatorname{ce}_{2n}(z,q) = \sum_{r=0}^{\infty} A_{2r}^{(2n)} \cos 2rz$$ MA

2. $$\operatorname{ce}_{2n+1}(z,q) = \sum_{r=0}^{\infty} A_{2r+1}^{(2n+1)} \cos(2r+1)z$$ MA

3. $$\operatorname{se}_{2n+1}(z,q) = \sum_{r=0}^{\infty} B_{2r+1}^{(2n+1)} \sin(2r+1)z$$ MA

4. $$\operatorname{se}_{2n+2}(z,q) = \sum_{r=0}^{\infty} B_{2r+2}^{(2n+2)} \sin(2r+2)z$$ MA

5. The coefficients $A$ and $B$ depend on $q$. The eigenvalues $a$ of the functions $\operatorname{ce}_{2n}$, $\operatorname{ce}_{2n+1}$, $\operatorname{se}_{2n}$, $\operatorname{se}_{2n+1}$ are denoted by $a_{2n}$, $a_{2n+1}$, $b_{2n}$, $b_{2n+1}$.

**8.612** The solutions of Mathieu's equation are normalized so that
$$\int_{0}^{2\pi} y^2 \, dx = \pi$$ MO 65

**8.613**

1. $$\lim_{q \to 0} \operatorname{ce}_{0}(x) = \frac{1}{\sqrt{2}}$$

2. $$\lim_{q \to 0} \operatorname{ce}_{n}(x) = \cos nx$$ $[n \neq 0]$

3. $$\lim_{q \to 0} \operatorname{se}_{n}(x) = \sin nx$$ MO 65

## 8.62 Recursion relations for the coefficients $A_{2r}^{(2n)}$, $A_{2r+1}^{(2n+1)}$, $B_{2r+1}^{(2n+1)}$, $B_{2r+2}^{(2n+2)}$

**8.621**

1. $$a A_{0}^{(2n)} - q A_{2}^{(2n)} = 0$$ MA

2. $$(a-4) A_{2}^{(2n)} - q \left(A_{4}^{(2n)} + 2 A_{0}^{(2n)}\right) = 0$$ MA

3. $$\left(a - 4r^2\right) A_{2r}^{(2n)} - q \left(A_{2r+2}^{(2n)} + A_{2r-2}^{(2n)}\right) = 0$$ $[r \geq 2]$ MA
