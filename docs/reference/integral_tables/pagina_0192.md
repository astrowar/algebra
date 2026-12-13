# Hyperbolic functions and powers
**143** ... **2.476**

5. $$\int \frac{\cosh x}{x^{2n}}\, dx = -\frac{1}{x(2n-1)!} \left\{ \sum_{k=0}^{n-2} \frac{(2k+1)!}{x^{2k+1}} \sinh x + \sum_{k=0}^{n-1} \frac{(2k)!}{x^{2k}} \cosh x \right\} + \frac{1}{(2n-1)!} \operatorname{shi}(x)$$

GU (353)(7b)

6. $$\int \frac{\cosh x}{x^{2n+1}}\, dx = -\frac{1}{(2n)!x} \left\{ \sum_{k=0}^{n-1} \frac{(2k)!}{x^{2k}} \sinh x + \sum_{k=0}^{n-1} \frac{(2k+1)!}{x^{2k+1}} \cosh x \right\} + \frac{1}{(2n)!} \operatorname{chi}(x)$$

GU (353)(7b)

7. $$\int \frac{\sinh^{2m} x}{x}\, dx = \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^k \binom{2m}{k} \operatorname{chi}(2m-2k)x + \frac{(-1)^m}{2^{2m}} \binom{2m}{m} \ln x$$

GU (353)(6c)

8. $$\int \frac{\sinh^{2m+1} x}{x}\, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} (-1)^k \binom{2m+1}{k} \operatorname{shi}(2m-2k+1)x$$

GU (353)(6d)

9. $$\int \frac{\cosh^{2m} x}{x}\, dx = \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \operatorname{chi}(2m-2k)x + \frac{1}{2^{2m}} \binom{2m}{m} \ln x$$

GU (353)(7c)

10. $$\int \frac{\cosh^{2m+1} x}{x}\, dx = \frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \operatorname{chi}(2m-2k+1)x$$

GU (353)(7c)

11. $$\begin{aligned} \int \frac{\sinh^{2m} x}{x^2}\, dx &= \frac{(-1)^{m-1}}{2^{2m}x} \binom{2m}{m} \\ &\quad + \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^{k+1} \binom{2m}{k} \left\{ \frac{\cosh(2m-2k)x}{x} - (2m-2k) \operatorname{shi}(2m-2k)x \right\} \end{aligned}$$

12. $$\begin{aligned} \int \frac{\sinh^{2m+1} x}{x^2}\, dx &= \frac{1}{2^{2m}} \sum_{k=0}^{m} (-1)^{k+1} \binom{2m+1}{k} \\ &\quad \times \left\{ \frac{\sinh(2m-2k+1)x}{x} - (2m-2k+1) \operatorname{chi}(2m-2k+1)x \right\} \end{aligned}$$

13. $$\begin{aligned} \int \frac{\cosh^{2m} x}{x^2}\, dx &= -\frac{1}{2^{2m}x} \binom{2m}{m} - \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \left\{ \frac{\cosh(2m-2k)x}{x} - (2m-2k) \operatorname{shi}(2m-2k)x \right\} \end{aligned}$$

14. $$\begin{aligned} \int \frac{\cosh^{2m+1} x}{x^2}\, dx &= -\frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \left\{ \frac{\cosh(2m-2k+1)x}{x} - (2m-2k+1) \operatorname{shi}(2m-2k+1)x \right\} \end{aligned}$$

**2.476**

1. $$\begin{aligned} \int \frac{\sinh kx}{a+bx}\, dx &= \frac{1}{b} \left[ \cosh \frac{ka}{b} \operatorname{shi}(u) - \sinh \frac{ka}{b} \operatorname{chi}(u) \right] \\ &= \frac{1}{2b} \left[ \exp\left(-\frac{ka}{b}\right) \operatorname{Ei}(u) - \exp\left(\frac{ka}{b}\right) \operatorname{Ei}(-u) \right] \quad \left[ u = \frac{k}{b}(a+bx) \right] \end{aligned}$$
