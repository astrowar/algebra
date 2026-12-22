# Use of the Tables
**xxxvii** ...

These functions satisfy the differential equations

$$\frac{d^2 H_n}{dx^2} - 2x\,\frac{d H_n}{dx} + 2n\, H_n = 0$$

and

$$\frac{d^2 He_n}{dx^2} - x\,\frac{d He_n}{dx} + n\, He_n = 0.$$

They obey the recurrence relations

$$H_{n+1} = 2x\, H_n - 2n\, H_{n-1}$$

and

$$He_{n+1} = x\, He_n - n\, He_{n-1}.$$

The first six orthogonal polynomials $He_n$ are

$$He_0 = 1,\quad He_1 = x,\quad He_2 = x^2 - 1,\quad He_3 = x^3 - 3x,\quad He_4 = x^4 - 6x^2 + 3,\quad He_5 = x^5 - 10x^3 + 15x.$$

Sometimes the Chebyshev polynomial $U_n(x)$ of the second kind is defined as a solution of the equation

$$\left(1 - x^2\right)\frac{d^2 y}{dx^2} - 3x\,\frac{dy}{dx} + n(n+2)\, y = 0.$$

**Bessel Functions**

A variety of different notations for Bessel functions are in use. Some common ones involve the replacement of $Y_n(z)$ by $N_n(z)$ and the introduction of the symbol

$$\Lambda_n(z) = \left(\frac{1}{2} z\right)^{-n} \Gamma(n+1)\, J_n(z).$$

In the book by Gray, Mathews, and MacRobert, the symbol $Y_n(z)$ is used to denote $\frac{1}{2}\pi\, Y_n(z) + (\ln 2 - \mathbf{C})\, J_n(z)$ while Neumann uses the symbol $Y^{(n)}(z)$ for the identical quantity.

The Hankel functions $H_\nu^{(1)}(z)$ and $H_\nu^{(2)}(z)$ are sometimes denoted by $Hs_\nu(z)$ and $Hi_\nu(z)$, and some authors write $G_\nu(z) = \left(\frac{1}{2}\right)\pi i\, H_\nu^{(1)}(z)$.

The Neumann polynomial $O_n(t)$ is a polynomial of degree $n+1$ in $1/t$, with $O_0(t) = 1/t$. The polynomials $O_n(t)$ are defined by the generating function

$$\frac{1}{t - z} = J_0(z)\, O_0(t) + 2 \sum_{k=1}^{\infty} J_k(z)\, O_k(t),$$

giving

$$O_n(t) = \frac{1}{4} \sum_{k=0}^{[n/2]} \frac{n(n - k - 1)!}{k!} \left(\frac{2}{t}\right)^{n-2k+1} \quad \text{for } n = 1, 2, \ldots,$$

where $[\frac{1}{2}n]$ signifies the integral part of $\frac{1}{2}n$. The following relationship holds between three successive polynomials:

$$(n - 1)\, O_{n+1}(t) + (n + 1)\, O_{n-1}(t) - \frac{2\left(n^2 - 1\right)}{t}\, O_n(t) = \frac{2n}{t}\, \sin^2 \frac{n\pi}{2}.$$
