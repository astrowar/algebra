# Mellin transform
**1129** ... **17.41**

| *continued from previous page* |  |
| --- | --- |
| $f(x)$ | $F_c(\xi)$ |
| **35** $x (x^2 + b^2)^{-1} J_0(ax)$,<br>$a > 0, \quad \operatorname{Re} b > 0$ | $(2/\pi)^{1/2} \cosh(b\xi) K_0(ab)$,<br>$0 < \xi < a$ ET I 45(15) |

In deriving results for the preceding table from ET I, account has been taken of the fact that the normalization factor $\sqrt{2/\pi}$ employed in our definition of $F_c$ has not been used in those tables.

**17.35 Relationships between transforms**

The following relationships exist between transforms, and they may be used to derive further transform pairs from among the results given in Sections 17.13–17.34. The appropriate sections of the main body of the tables may also be used to extend the list of transform pairs.

**17.351**

*Fourier cosine transform and Laplace transform relationship*

$$\mathcal{F}_c[f(x); \xi] = \frac{1}{\sqrt{2\pi}} \mathcal{L}[f(x); i\xi] + \frac{1}{\sqrt{2\pi}} \mathcal{L}[f(x); -i\xi].$$

**17.352**

*Fourier sine transform and Laplace transform relationship*

$$\mathcal{F}_s[f(x); \xi] = \frac{i}{\sqrt{2\pi}} \mathcal{L}[f(x); i\xi] - \frac{i}{\sqrt{2\pi}} \mathcal{L}[f(x); -i\xi].$$

**17.353**

*Exponential Fourier transform and Laplace transform relationship*

$$\mathcal{F}[f(x); \xi] = \sqrt{2\pi} \mathcal{L}[f(x); -i\xi] + \sqrt{2\pi} \mathcal{L}[f(-x); i\xi].$$

**17.41$^{10}$ Mellin transform**

The **Mellin transform** of the function $f(x)$, denoted by $f^*(s)$, is defined by the integral

$$f^*(s) = \int_0^\infty f(x) x^{s-1} dx.$$

The functions $f(x)$ and $f^*(s)$ are called a **Mellin transform pair**, and knowledge of either one enables the other to be recovered.

The transform exists, provided the integral

$$\int_0^\infty |f(x)| x^{k-1} dx$$

is bounded for some $k > 0$, and then the inversion of the Mellin transform is accomplished by means of the **inversion integral**
