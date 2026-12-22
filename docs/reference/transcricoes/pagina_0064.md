# Definitions and theorems
**15** ... **0.303**

3.* $$\frac{\pi}{2} = \left(\frac{1}{2}\right)^{1/2} \left(\frac{2^2}{1\cdot 3}\right)^{1/4} \left(\frac{2^3\cdot 4}{1\cdot 3^3}\right)^{1/8} \left(\frac{2^4\cdot 4^4}{1\cdot 3^6\cdot 5}\right)^{1/16} \cdots$$

where the $n^{\text{th}}$ factor is the $(n+1)^{\text{th}}$ root of the product $\prod_{k=0}^{n}(k+1)^{(-1)^{k+1}}\binom{n}{k}$.

**0.264**

1. $$e^C = \prod_{k=1}^{\infty} \frac{\sqrt[k]{e}}{1 + \frac{1}{k}}$$ FI II 402

2.* $$e^C = \left(\frac{2}{1}\right)^{1/2} \left(\frac{2^2}{1\cdot 3}\right)^{1/3} \left(\frac{2^3\cdot 4}{1\cdot 3^3}\right)^{1/4} \left(\frac{2^4\cdot 4^4}{1\cdot 3^6\cdot 5}\right)^{1/5} \cdots$$

where the $n^{\text{th}}$ factor is the $(n+1)^{\text{th}}$ root of the product $\prod_{k=0}^{n}(k+1)^{(-1)^{k+1}}\binom{n}{k}$. Here $\boldsymbol{C}$ is the Euler constant, denoted in other works by $\gamma$.

**0.265** $$\frac{2}{\pi} = \sqrt{\frac{1}{2}} \cdot \sqrt{\frac{1}{2} + \frac{1}{2}\sqrt{\frac{1}{2}}} \cdot \sqrt{\frac{1}{2} + \frac{1}{2}\sqrt{\frac{1}{2} + \frac{1}{2}\sqrt{\frac{1}{2}}}} \cdots$$ FI II 402

**0.266**$^8$ $$\prod_{k=0}^{\infty} \left(1 + x^{2^k}\right) = \frac{1}{1-x}$$ $[0 < x < 1]$ FI II 401

**0.3 Functional Series**

**0.30 Definitions and theorems**

**0.301** The series

1. $$\sum_{k=1}^{\infty} f_k(x),$$

the terms of which are functions, is called a *functional series*. The set of values of the independent variable $x$ for which the series **0.301** 1 converges constitutes what is called the *region of convergence* of that series.

**0.302** A series that converges for all values of $x$ in a region $M$ is said to *converge uniformly* in that region if, for every $\varepsilon \geq 0$, there exists a number $N$ such that, for $n > N$, the inequality

$$\left| \sum_{k=n+1}^{\infty} f_k(x) \right| < \varepsilon$$

holds for *all* $x$ in $M$.

**0.303** If the terms of the functional series **0.301** 1 satisfy the inequalities:

$$|f_k(x)| < u_k \quad (k = 1, 2, 3, \ldots),$$

throughout the region $M$, where the $u_k$ are the terms of some *convergent* numerical series

$$\sum_{k=1}^{\infty} u_k = u_1 + u_2 + \ldots + u_k + \ldots,$$

the series **0.301** 1 converges uniformly in $M$. (Weierstrass)
