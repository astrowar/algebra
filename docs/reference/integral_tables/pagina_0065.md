# Functional Series
**16** ... **0.304**

**0.304** Suppose that the series **0.301** 1 converges uniformly in a region $M$ and that a set of functions $g_k(x)$ constitutes (for each $x$) a monotonic sequence, and that these functions are uniformly bounded; that is, suppose that a number $L$ exists such that the inequalities

1. $$\left|g_n(x)\right| \leq L$$

hold for all $n$ and $x$. Then, the series

2. $$\sum_{k=1}^{\infty} f_k(x) g_k(x)$$

converges uniformly in the region $M$. (Abel)

FI II 451

**0.305** Suppose that the partial sums of the series **0.301** 1 are uniformly bounded; that is, suppose that, for some $L$ and for all $n$ and $x$ in $M$, the inequalities

$$\left|\sum_{k=1}^{n} f_k(x)\right| < L$$

hold. Suppose also that for each $x$ the functions $g_n(x)$ constitute a monotonic sequence that approaches zero uniformly in the region $M$. Then, the series **0.304** 2 converges uniformly in the region $M$. (Dirichlet)

FI II 451

**0.306**$^{6}$ If the functions $f_k(x)$ (for $k = 1, 2, 3, \ldots$) are integrable on the interval $[a, b]$ and if the series **0.301** 1 made up of these functions converges uniformly on that interval, this series may be integrated *termwise*; that is,

$$\int_{a}^{b} \left(\sum_{k=1}^{\infty} f_k(x)\right) dx = \sum_{k=1}^{\infty} \int_{a}^{b} f_k(x) \, dx \qquad [a \leq x \leq b]$$

FI II 459

**0.307** Suppose that the functions $f_k(x)$ (for $k = 1, 2, 3, \ldots$) have continuous derivatives $f_k'(x)$ on the interval $[a, b]$. If the series **0.301** 1 converges on this interval and if the series $\sum_{k=1}^{\infty} f_k'(x)$ of these derivatives converges uniformly, the series **0.301** 1 may be differentiated termwise; that is,

$$\left\{\sum_{k=1}^{\infty} f_k(x)\right\}' = \sum_{k=1}^{\infty} f_k'(x)$$

FI II 460

## 0.31 Power series

**0.311** A functional series of the form

1. $$\sum_{k=0}^{\infty} a_k (x - \xi)^k = a_0 + a_1 (x - \xi) + a_2 (x - \xi)^2 + \ldots$$

is called a *power series*. The following is true of any power series: if it is not everywhere convergent, the region of convergence is a circle with its center at the point $\xi$ and a radius equal to $R$; at every interior point of this circle, the power series **0.311** 1 converges absolutely, and outside this circle, it diverges. This circle is called the *circle of convergence*, and its radius is called the *radius of convergence*. If the series converges at all points of the complex plane, we say that the radius of convergence is infinite ($R = +\infty$).
