# Mathieu Functions
**952** ... **8.622**

**8.622**

1. $$\left(a-1-q\right)A_{1}^{(2n+1)}-qA_{3}^{(2n+1)}=0$$ MA

2. $$\left[a-(2r+1)^{2}\right]A_{2r+1}^{(2n+1)}-q\left(A_{2r+3}^{(2n+1)}+A_{2r-1}^{(2n+1)}\right)=0 \quad [r\geq 1]$$ MA

**8.623**

1. $$\left(a-1+q\right)B_{1}^{(2n+1)}-qB_{3}^{(2n+1)}=0$$ MA

2. $$\begin{aligned} \left[a-(2r+1)^{2}\right]B_{2r+1}^{(2n+1)}-q\left(B_{2r+3}^{(2n+1)}+B_{2r-1}^{(2n+1)}\right)=0 \\ [r\geq 1] \end{aligned}$$ MA

**8.624**

1. $$\left(a-4\right)B_{2}^{(2n+2)}-qB_{4}^{(2n+2)}=0$$ MA

2.$^{11}$ $$\left(a-4r^{2}\right)B_{2r}^{(2n+2)}-q\left(B_{2r+2}^{(2n+2)}+B_{2r-2}^{(2n+2)}\right)=0 \quad [r\geq 2]$$ MA

**8.625** We can determine the coefficients $A$ and $B$ from equations **8.612**, **8.613** and **8.621**-**8.624** provided $a$ is known. Suppose, for example, that we need to determine the coefficients $A_{2r}^{(2n)}$ for the function $\mathrm{ce}_{2n}(z,q)$. From the recursion formulas, we have

1. $$\begin{vmatrix} a & -q & 0 & 0 & 0 & \ldots \\ -2q & a-4 & -q & 0 & 0 & \ldots \\ 0 & -q & a-16 & -q & 0 & \ldots \\ 0 & 0 & -q & a-36 & -q \\ 0 & 0 & 0 & -q & a-64 \\ \vdots & \vdots & \vdots & & & \ddots \end{vmatrix} = 0$$ ST

For given $q$ in equation **8.625** 1, we may determine the eigenvalues

2. $$a=A_{0},\,A_{2},\,A_{4},\ldots \quad \left[\left|A_{0}\right|\leq\left|A_{2}\right|\leq\left|A_{4}\right|\leq\ldots\right]$$

If we now set $a=A_{2n}$, we can determine the coefficients $A_{2r}^{(2n)}$ from the recursion formulas **8.621** up to a proportionality coefficient. This coefficient is determined from the formula

3. $$2\left[A_{0}^{(2n)}\right]^{2}+\sum_{r=1}^{\infty}\left[A_{2r}^{(2n)}\right]^{2}=1,$$ MA

which follows from the conditions of normalization.

**8.63** Mathieu functions with a purely imaginary argument

**8.630** If, in equation **8.60**, we replace $z$ with $iz$, we arrive at the differential equation

1.$^{11}$ $$\frac{d^{2}y}{dz^{2}}+(-a+2q\cosh 2z)\,y=0$$

We can find the solutions of this equation if we replace the argument $z$ with $iz$ in the functions $\mathrm{ce}_{n}(z,q)$ and $\mathrm{se}_{n}(z,q)$. The functions obtained in this way are called *associated Mathieu functions of the first kind* and are denoted as follows:
