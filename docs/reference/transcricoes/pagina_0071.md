# Certain Formulas from Differential Calculus
**22** ... **0.430**

**0.42 The $n^{\text{th}}$ derivative of a product (Leibniz's rule)**

Suppose that $u$ and $v$ are $n$-times-differentiable functions of $x$. Then,

$$\frac{d^n(uv)}{dx^n} = u\frac{d^n v}{dx^n} + \binom{n}{1}\frac{du}{dx}\frac{d^{n-1}v}{dx^{n-1}} + \binom{n}{2}\frac{d^2 u}{dx^2}\frac{d^{n-2}v}{dx^{n-2}} + \binom{n}{3}\frac{d^3 u}{dx^3}\frac{d^{n-3}v}{dx^{n-3}} + \cdots + v\frac{d^n u}{dx^n}$$

or, symbolically,

$$\frac{d^n(uv)}{dx^n} = (u+v)^{(n)}$$

FI I 272

**0.43 The $n^{\text{th}}$ derivative of a composite function**

**0.430** If $f(x) = F(y)$ and $y = \varphi(x)$, then

1. $$\frac{d^n}{dx^n}f(x) = \frac{U_1}{1!}F'(y) + \frac{U_2}{2!}F''(y) + \frac{U_3}{3!}F'''(y) + \ldots + \frac{U_n}{n!}F^{(n)}(y),$$

where

$$U_k = \frac{d^n}{dx^n}y^k - \frac{k}{1!}y\frac{d^n}{dx^n}y^{k-1} + \frac{k(k-1)}{2!}y^2\frac{d^n}{dx^n}y^{k-2} - \ldots + (-1)^{k-1}ky^{k-1}\frac{d^n y}{dx^n}$$

AD (7361) GO

2. $$\frac{d^n}{dx^n}f(x) = \sum \frac{n!}{i!j!h!\ldots k!}\frac{d^m F}{dy^m}\left(\frac{y'}{1!}\right)^i\left(\frac{y''}{2!}\right)^j\left(\frac{y'''}{3!}\right)^h\ldots\left(\frac{y^{(l)}}{l!}\right)^k,$$

Here, the symbol $\sum$ indicates summation over all solutions in non-negative integers of the equation $i + 2j + 3h + \ldots + lk = n$ and $m = i + j + h + \ldots + k$.

**0.431**

1. $$\begin{aligned}(-1)^n \frac{d^n}{dx^n}F\left(\frac{1}{x}\right) &= \frac{1}{x^{2n}}F^{(n)}\left(\frac{1}{x}\right) + \frac{n-1}{x^{2n-1}}\frac{n}{1!}F^{(n-1)}\left(\frac{1}{x}\right)\\ &\quad + \frac{(n-1)(n-2)}{x^{2n-2}}\frac{n(n-1)}{2!}F^{(n-2)}\left(\frac{1}{x}\right) + \ldots\end{aligned}$$

AD (7362.1)

2. $$\begin{aligned}(-1)^n \frac{d^n}{dx^n}e^{\frac{a}{x}} &= \frac{1}{x^n}e^{\frac{a}{x}}\left[\left(\frac{a}{x}\right)^n + (n-1)\binom{n}{1}\left(\frac{a}{x}\right)^{n-1} + (n-1)(n-2)\binom{n}{2}\left(\frac{a}{x}\right)^{n-2}\right.\\ &\quad\left. + (n-1)(n-2)(n-3)\binom{n}{3}\left(\frac{a}{x}\right)^{n-3} + \ldots\right]\end{aligned}$$

AD (7362.2)

**0.432**

1. $$\begin{aligned}\frac{d^n}{dx^n}F\left(x^2\right) &= (2x)^n F^{(n)}\left(x^2\right) + \frac{n(n-1)}{1!}(2x)^{n-2}F^{(n-1)}\left(x^2\right)\\ &\quad + \frac{n(n-1)(n-2)(n-3)}{2!}(2x)^{n-4}F^{(n-2)}\left(x^2\right) +\\ &\quad + \frac{n(n-1)(n-2)(n-3)(n-4)(n-5)}{3!}(2x)^{n-6}F^{(n-3)}\left(x^2\right) + \ldots\end{aligned}$$

AD (7363.1)
