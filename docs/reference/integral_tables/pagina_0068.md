# Fourier series
**19** ... **0.323**

**0.319** The Taylor series of functions of several variables:

$$\begin{aligned} f(x,y) = f(\xi,\eta) &+ (x-\xi)\frac{\partial f(\xi,\eta)}{\partial x} + (y-\eta)\frac{\partial f(\xi,\eta)}{\partial y} \\ &+ \frac{1}{2!}\left\{ (x-\xi)^2\frac{\partial^2 f(\xi,\eta)}{\partial x^2} + 2(x-\xi)(y-\eta)\frac{\partial^2 f(\xi,\eta)}{\partial x\,\partial y} + (y-\eta)^2\frac{\partial^2 f(\xi,\eta)}{\partial y^2} \right\} + \cdots \end{aligned}$$

**0.32 Fourier series**

**0.320** Suppose that $f(x)$ is a *periodic* function of period $2l$ and that it is absolutely integrable (possibly improperly) over the interval $(-l,l)$. The following trigonometric series is called the *Fourier series* of $f(x)$:

1. $$\frac{a_0}{2} + \sum_{k=1}^{\infty}\left(a_k \cos\frac{k\pi x}{l} + b_k \sin\frac{k\pi x}{l},\right)$$

the coefficients of which (the Fourier coefficients) are given by the formulas

2. $$a_k = \frac{1}{l}\int_{-l}^{l} f(t)\cos\frac{k\pi t}{l}\,dt = \frac{1}{l}\int_{\alpha}^{\alpha+2l} f(t)\cos\frac{k\pi t}{l}\,dt \quad (k=0,1,2,\ldots)$$

3.$^{11}$ $$b_k = \frac{1}{l}\int_{-l}^{l} f(t)\sin\frac{k\pi t}{l}\,dt = \frac{1}{l}\int_{\alpha}^{\alpha+2l} f(t)\sin\frac{k\pi t}{l}\,dt \quad (k=1,2,\ldots)$$

**Convergence tests**

**0.321** The Fourier series of a function $f(x)$ at a point $x_0$ converges to the number

$$\frac{f(x_0+0) + f(x_0-0)}{2},$$

if, for some $h > 0$, the integral

$$\int_{0}^{h} \frac{|f(x_0+t) + f(x_0-t) - f(x_0+0) - f(x_0-0)|}{t}\,dt$$

exists. Here, it is assumed that the function $f(x)$ either is continuous at the point $x_0$ or has a discontinuity of the first kind (a *saltus*) at that point and that both one-sided limits $f(x_0+0)$ and $f(x_0-0)$ exist. (Dini) FI III 524

**0.322** The Fourier series of a periodic function $f(x)$ that satisfies the Dirichlet conditions on the interval $[a,b]$ converges at every point $x_0$ to the value $\frac{1}{2}\left[f(x_0+0) + f(x_0-0)\right]$. (Dirichlet)

We say that a function $f(x)$ satisfies the Dirichlet conditions on the interval $[a,b]$ if it is bounded on that interval and if the interval $[a,b]$ can be partitioned into a finite number of subintervals inside each of which the function $f(x)$ is continuous and monotonic.

**0.323** The Fourier series of a function $f(x)$ at a point $x_0$ converges to $\frac{1}{2}\left[f(x_0+0) + f(x_0-0)\right]$ if $f(x)$ is of bounded variation in some interval $(x_0-h, x_0+h)$ with center at $x_0$. (Jordan–Dirichlet) FI III 528

The definition of a function of bounded variation. Suppose that a function $f(x)$ is defined on some interval $[a,b]$, where $z < b$. Let us partition this interval in an arbitrary manner into subintervals with the dividing points

$$a = x_0 < x_1 < x_2 < \ldots < x_{n-1} < x_n = b$$

and let us form the sum
