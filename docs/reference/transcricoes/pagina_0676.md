# The exponential integral function and powers
**627** ... **5.221**

## 5.2 The Exponential Integral Function

### 5.21 The exponential integral function

**5.211** $$\begin{aligned} \int_{x}^{\infty} \operatorname{Ei}(-\beta x) \operatorname{Ei}(-\gamma x) \, dx &= \left(\frac{1}{\beta} + \frac{1}{\gamma}\right) \operatorname{Ei}[-(\beta + \gamma)x] \\ &\quad - x \operatorname{Ei}(-\beta x) \operatorname{Ei}(-\gamma x) - \frac{e^{-\beta x}}{\beta} \operatorname{Ei}(-\gamma x) - \frac{e^{-\gamma x}}{\gamma} \operatorname{Ei}(-\beta x) \end{aligned}$$
$$[\operatorname{Re}(\beta + \gamma) > 0]$$
NT 53(2)

## 5.22 Combinations of the exponential integral function and powers

### 5.221

1. $$\begin{aligned} \int_{x}^{\infty} \frac{\operatorname{Ei}[-a(x+b)]}{x^{n+1}} \, dx &= \left[ \frac{1}{x^n} - \frac{(-1)^n}{b^n} \right] \frac{\operatorname{Ei}[-a(x+b)]}{n} + \frac{e^{-ab}}{n} \sum_{k=0}^{n-1} \frac{(-1)^{n-k-1}}{b^{n-k}} \int_{x}^{\infty} \frac{e^{-ax}}{x^{k+1}} \, dx \end{aligned}$$
$$[a > 0, \quad b > 0]$$
NT 52(3)

2. $$\begin{aligned} \int_{x}^{\infty} \frac{\operatorname{Ei}[-a(x+b)]}{x^2} \, dx &= \left(\frac{1}{x} + \frac{1}{b}\right) \operatorname{Ei}[-a(x+b)] - \frac{e^{-ab} \operatorname{Ei}(-ax)}{b} \end{aligned}$$
$$[a > 0, b > 0]$$
NT 52(4)

3.$^*$ $$\int x \operatorname{Ei}(-ax) \, dx = \frac{x^2}{2} \operatorname{Ei}(-ax) + \frac{1}{2a^2}e^{-ax} + \frac{xe^{-ax}}{2a} \quad [a > 0]$$

4.$^*$ $$\begin{aligned} \int x^n \operatorname{Ei}(-ax) \, dx &= \frac{x^{n+1}}{n+1} \operatorname{Ei}(-ax) + \frac{n! e^{-ax}}{(n+1)a^{n+1}} \sum_{k=0}^{\infty} \frac{(ax)^k}{k!} \end{aligned}$$
$$[a > 0]$$

5.$^*$ $$\begin{aligned} \int x \operatorname{Ei}(-ax)e^{-bx} \, dx &= \frac{1}{b^2} \operatorname{Ei}[-(a+b)x] - \frac{1}{b^2} \operatorname{Ei}(-ax)e^{-bx} - \frac{x}{b} \operatorname{Ei}(-ax)e^{-bx} - \frac{1}{b(a+b)}e^{-(a+b)x} \end{aligned}$$
$$[a > 0, \quad b > 0]$$

6.$^*$ $$\begin{aligned} \int \operatorname{Ei}^2(-ax) \, dx &= x \operatorname{Ei}^2(-ax) + \frac{2}{a} \left[ \operatorname{Ei}(-ax)e^{-ax} - \operatorname{Ei}(-2ax) \right] \end{aligned}$$
$$[a > 0]$$

7.$^*$ $$\begin{aligned} \int x \operatorname{Ei}^2(-ax) \, dx &= \frac{x^2}{2} \operatorname{Ei}^2(-ax) + \left(\frac{1}{a^2} + \frac{x}{a}\right) \operatorname{Ei}(-ax)e^{-ax} - \frac{1}{a^2} \operatorname{Ei}(-2ax) + \frac{1}{a^2}e^{-2ax} \end{aligned}$$
$$[a > 0]$$

8.$^*$ $$\int_{0}^{u} \operatorname{Ei}(-ax) \, dx = u \operatorname{Ei}(-au) + \frac{e^{-au} - 1}{a} \quad [a > 0]$$

9.$^*$ $$\begin{aligned} \int_{0}^{\infty} x \operatorname{Ei}\left(-\frac{x}{a}\right) \operatorname{Ei}\left(-\frac{x}{b}\right) \, dx &= \left(\frac{a^2+b^2}{2}\right) \ln(a+b) - \frac{a^2}{2} \ln a - \frac{b^2}{2} \ln b - \frac{ab}{2} \end{aligned}$$
$$[a > 0, \quad b > 0]$$
