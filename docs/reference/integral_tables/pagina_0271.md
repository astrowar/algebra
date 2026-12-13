# Trigonometric Functions
**222** ... **2.644**

7. $$\int \frac{x^n \, dx}{\sin^2 x} = -x^n \cot x + \frac{n}{n-1} x^{n-1} + n \sum_{k=1}^{\infty} (-1)^k \frac{2^{2k} x^{n+2k-1}}{(n+2k-1)(2k)!} B_{2k}$$
$$[|x| < \pi, \quad n > 1]$$ GU (333)(8c)

8. $$\begin{aligned} \int \frac{dx}{x^n \sin^2 x} ={}& -\frac{\cot x}{x^n} + \frac{n}{(n+1)x^{n+1}} - [1 - (-1)^n] (-1)^{\frac{n+1}{2}} \frac{2^n n}{(n+1)!} B_{n+1} \ln x \\ &- \frac{n}{2^{n+1}} \sum_{\substack{k=1 \\ k \neq \frac{n+1}{2}}}^{\infty} \frac{(-1)^k (2x)^{2k}}{(2k - n - 1)(2k)!} B_{2k} \end{aligned}$$
$$[|x| < \pi]$$ GU (333)(9c)

9. $$\int \frac{x^n \, dx}{\cos^2 x} = x^n \tan x + n \sum_{k=1}^{\infty} (-1)^k \frac{2^{2k} (2^{2k} - 1) x^{n+2k-1}}{(n+2k-1) \cdot (2k)!} B_{2k}$$
$$\left[ n > 1, \quad |x| < \frac{\pi}{2} \right]$$ GU (333)(10c)

10. $$\begin{aligned} \int \frac{dx}{x^n \cos^2 x} ={}& \frac{\tan x}{x^n} - [1 - (-1)^n] (-1)^{\frac{n+1}{2}} \frac{2^n n}{(n+1)!} (2^{n+1} - 1) B_{n+1} \ln x \\ &- \frac{n}{x^{n+1}} \sum_{\substack{k=1 \\ k \neq \frac{n+1}{2}}}^{\infty} \frac{(-1)^k (2^{2k} - 1) (2x)^{2k}}{(2k - n - 1)(2k)!} B_{2k} \end{aligned}$$
$$\left[ |x| < \frac{\pi}{2} \right]$$ GU (333)(11c)

**2.644**

1. $$\begin{aligned} \int \frac{x \, dx}{\sin^{2n} x} ={}& -\sum_{k=0}^{n-1} \frac{(2n-2)(2n-4)\ldots(2n-2k+2)}{(2n-1)(2n-3)\ldots(2n-2k+3)} \frac{\sin x + (2n-2k)x \cos x}{(2n-2k+1)(2n-2k) \sin^{2n-2k+1} x} \\ &+ \frac{2^{n-1}(n-1)!}{(2n-1)!!} (\ln \sin x - x \cot x) \end{aligned}$$

2. $$\begin{aligned} \int \frac{x \, dx}{\sin^{2n+1} x} ={}& -\sum_{k=0}^{n-1} \frac{(2n-1)(2n-3)\ldots(2n-2k+1)}{2n(2n-2)\ldots(2n-2k+2)} \frac{\sin x + (2n-2k-1)x \cos x}{(2n-2k)(2n-2k-1) \sin^{2n-2k} x} \\ &+ \frac{(2n-1)!!}{2^n n!} \int \frac{x \, dx}{\sin x} \end{aligned}$$
(see **2.644 5**)

3. $$\begin{aligned} \int \frac{x \, dx}{\cos^{2n} x} ={}& \sum_{k=0}^{n-1} \frac{(2n-2)(2n-4)\ldots(2n-2k+2)}{(2n-1)(2n-3)\ldots(2n-2k+3)} \frac{(2n-2k)x \sin x - \cos x}{(2n-2k+1)(2n-2k) \cos^{2n-2k+1} x} \\ &+ \frac{2^{n-1}(n-1)!}{(2n-1)!!} (x \tan x + \ln \cos x) \end{aligned}$$

4. $$\begin{aligned} \int \frac{x \, dx}{\cos^{2n+1} x} ={}& \sum_{k=0}^{n-1} \frac{(2n-1)(2n-3)\ldots(2n-2k+1)}{2n(2n-2)\ldots(2n-2k+2)} \frac{(2n-2k+1)x \sin x - \cos x}{(2n-2k)(2n-2k-1) \cos^{2n-2k} x} \\ &+ \frac{(2n-1)!!}{2^n n!} \int \frac{x \, dx}{\cos x} \end{aligned}$$
(see **2.644 6**)
