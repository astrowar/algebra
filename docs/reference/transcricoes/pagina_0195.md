# Hyperbolic Functions
**146** ... **2.477**

10. $$\begin{aligned} \int \frac{dx}{x^n \cosh^2 x} =\ & \frac{\tanh x}{x^n} + [1 - (-1)^n] - \frac{2n\,(2^{n+1} - 1)\, n}{(n+1)!} B_{n+1} \ln x \\ &+ \frac{n}{x^{n+1}} \sum_{\substack{k=1 \\ k \neq \frac{n+1}{2}}}^{\infty} \frac{(2^{2k} - 1)\, B_{2k}}{(2k - n - 1)(2k)!} (2x)^{2k} \end{aligned}$$

$$\left[ |x| < \frac{\pi}{2} \right] \quad \text{GU (353)(11c)}$$

11. $$\begin{aligned} \int \frac{x}{\sinh^{2n} x}\, dx =\ & \sum_{k=1}^{n-1} (-1)^k \frac{(2n-2)(2n-4)\ldots(2n-2k+2)}{(2n-1)(2n-3)\ldots(2n-2k+1)} \\ &\times \left\{ \frac{x \cosh x}{\sinh^{2n-2k+1} x} + \frac{1}{(2n-2k) \sinh^{2n-2k} x} \right\} + (-1)^{n-1} \frac{(2n-2)!!}{(2n-1)!!} \int \frac{x\, dx}{\sinh^2 x} \end{aligned}$$

(see **2.477** 17) $\quad$ GU (353)(8e)

12. $$\begin{aligned} \int \frac{x}{\sinh^{2n-1} x}\, dx =\ & \sum_{k=1}^{n-1} (-1)^k \frac{(2n-3)(2n-5)\ldots(2n-2k+1)}{(2n-2)(2n-4)\ldots(2n-2k)} \\ &\times \left\{ \frac{x \cosh x}{\sinh^{2n-2k} x} + \frac{1}{(2n-2k-1) \sinh^{2n-2k-1} x} \right\} + (-1)^{n-1} \frac{(2n-3)!!}{(2n-2)!!} \int \frac{x\, dx}{\sinh x} \end{aligned}$$

(see **2.477** 15) $\quad$ GU (353)(8e)

13. $$\begin{aligned} \int \frac{x}{\cosh^{2n} x}\, dx =\ & \sum_{k=1}^{n-1} \frac{(2n-2)(2n-4)\ldots(2n-2k+2)}{(2n-1)(2n-3)\ldots(2n-2k+1)} \\ &\times \left\{ \frac{x \sinh x}{\cosh^{2n-2k+1} x} + \frac{1}{(2n-2k) \cosh^{2n-2k} x} \right\} + \frac{(2n-2)!!}{(2n-1)!!} \int \frac{x\, dx}{\cosh^2 x} \end{aligned}$$

(see **2.477** 18) $\quad$ GU (353)(10e)

14. $$\begin{aligned} \int \frac{x}{\cosh^{2n-1} x}\, dx =\ & \sum_{k=1}^{n-1} \frac{(2n-3)(2n-5)\ldots(2n-2k+1)}{(2n-2)(2n-4)\ldots(2n-2k)} \\ &\times \left\{ \frac{x \sinh x}{\cosh^{2n-2k} x} + \frac{1}{(2n-2k-1) \cosh^{2n-2k-1} x} \right\} + \frac{(2n-3)!!}{(2n-2)!!} \int \frac{x\, dx}{\cosh x} \end{aligned}$$

(see **2.477** 16) $\quad$ GU (353)(10e)

15. $$\int \frac{x\, dx}{\sinh x} = \sum_{k=0}^{\infty} \frac{2 - 2^{2k}}{(2k+1)(2k)!} B_{2k} x^{2k+1} \qquad |x| < \pi \qquad \text{GU (353)(8b)a}$$

16. $$\int \frac{x\, dx}{\cosh x} = \sum_{k=0}^{\infty} \frac{E_{2k} x^{2k+2}}{(2k+2)(2k)!} \qquad |x| < \frac{\pi}{2} \qquad \text{GU (353)(10b)a}$$

17. $$\int \frac{x\, dx}{\sinh^2 x} = -x \coth x + \ln \sinh x \qquad \text{MZ 257}$$

18. $$\int \frac{x\, dx}{\cosh^2 x} = x \tanh x - \ln \cosh x \qquad \text{MZ 262}$$

19. $$\int \frac{x\, dx}{\sinh^3 x} = -\frac{x \cosh x}{2 \sinh^2 x} - \frac{1}{2 \sinh x} - \frac{1}{2} \int \frac{x\, dx}{\sinh x} \qquad (\text{see } \mathbf{2.477}\ 15) \qquad \text{MZ 257}$$
