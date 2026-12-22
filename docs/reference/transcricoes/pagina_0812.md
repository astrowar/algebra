# Mathieu, hyperbolic, and trigonometric functions
**763** ... **6.921**

**6.875**

1. $$\int_0^\infty e^{-\beta x}\left[\ker\left(2\sqrt{x}\right) - \frac{1}{2}\ln x\,\operatorname{ber}\left(2\sqrt{x}\right)\right]\,dx = \frac{1}{\beta}\left[\ln\beta\cos\frac{1}{\beta} + \frac{\pi}{4}\sin\frac{1}{\beta}\right]$$ MI 50

2. $$\int_0^\infty e^{-\beta x}\left[\operatorname{kei}\left(2\sqrt{x}\right) - \frac{1}{2}\ln x\,\operatorname{bei}\left(2\sqrt{x}\right)\right]\,dx = \frac{1}{\beta}\left[\ln\beta\sin\frac{1}{\beta} - \frac{\pi}{4}\cos\frac{1}{\beta}\right]$$ MI 50

**6.876**

1. $$\int_0^\infty x\,\operatorname{kei}x\,J_1(ax)\,dx = -\frac{1}{2a}\arctan a^2 \qquad [a>0]$$ ET II 21(32)

2. $$\int_0^\infty x\,\operatorname{ker}x\,J_1(ax)\,dx = \frac{1}{2a}\ln\sqrt{(1+a^4)} \qquad [a>0]$$ ET II 21(33)

## 6.9 Mathieu Functions

**Notation:** $k^2 = q$. For definition of the coefficients $A_p^{(m)}$ and $B_p^{(m)}$, see section 8.6.

### 6.91 Mathieu functions

**6.911**

1. $$\int_0^{2\pi} \operatorname{ce}_m(z,q)\,\operatorname{ce}_p(z,q)\,dz = 0 \qquad [m\neq p]$$ MA

2. $$\int_0^{2\pi} \left[\operatorname{ce}_{2n}(z,q)\right]^2\,dz = 2\pi\left[A_0^{(2n)}\right]^2 + \pi\sum_{r=1}^\infty \left[A_{2r}^{(2n)}\right]^2 = \pi$$ MA

3. $$\int_0^{2\pi} \left[\operatorname{ce}_{2n+1}(z,q)\right]^2\,dz = \pi\sum_{r=0}^\infty \left[A_{2r+1}^{(2n+1)}\right]^2 = \pi$$ MA

4. $$\int_0^{2\pi} \operatorname{se}_m(z,q)\,\operatorname{se}_p(z,q)\,dz = 0 \qquad [m\neq p]$$ MA

5. $$\int_0^{2\pi} \left[\operatorname{se}_{2n+1}(z,q)\right]^2\,dz = \pi\sum_{r=0}^\infty \left[B_{2r+1}^{(2n+1)}\right]^2 = \pi$$ MA

6. $$\int_0^{2\pi} \left[\operatorname{se}_{2n+2}(z,q)\right]^2\,dz = \pi\sum_{r=0}^\infty \left[B_{2r+2}^{(2n+2)}\right]^2 = \pi$$ MA

7. $$\int_0^{2\pi} \operatorname{se}_m(z,q)\,\operatorname{ce}_p(z,q)\,dz = 0 \qquad [m=1,2,\ldots;\quad p=1,2,\ldots]$$ MA

### 6.92 Combinations of Mathieu, hyperbolic, and trigonometric functions

**6.921**

1. $$\int_0^\pi \cosh\left(2k\cos u\sinh z\right)\operatorname{ce}_{2n}(u,q)\,du = \frac{\pi A_0^{(2n)}}{\operatorname{ce}_{2n}\left(\frac{\pi}{2},q\right)}(-1)^n\,\operatorname{Ce}_{2n}(z,-q)$$

$$[q>0]$$ MA
