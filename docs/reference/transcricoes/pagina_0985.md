# Bessel Functions and Functions Associated with Them
**936** ... **8.519**

4. $$\sum_{k=1}^{\infty} (-1)^{k-1} J_k'(kx)\, k = \frac{1}{2(1+x)^2} \qquad [0 \le x < 1] \qquad \text{MO 58}$$

**The series** $\sum A_k J_0(kx)$

**8.519** If, on the interval $[0 \le x \le \pi]$, a function $f(x)$ possesses a continuous derivative with respect to $x$ that is of bounded variation, then

1. $$f(x) = \frac{a_0}{2} + \sum_{k=1}^{\infty} a_k\, J_0(kx) \qquad [0 < x < \pi]$$

where

2. $$a_0 = 2f(0) + \frac{2}{\pi} \int_0^{\pi} du \int_0^{\pi/2} u f'(u \sin \varphi)\, d\varphi$$

3. $$a_n = \frac{2}{\pi} \int_0^{\pi} du \int_0^{\pi/2} u f'(u \sin \varphi) \cos nu\, d\varphi \qquad \text{WH}$$

**8.521** Examples:

1. $$\sum_{k=1}^{\infty} J_0(kx) = -\frac{1}{2} + \frac{1}{x} + 2 \sum_{m=1}^{n} \frac{1}{\sqrt{x^2 - 4m^2\pi^2}} \qquad [2n\pi < x < 2(n+1)\pi] \qquad \text{MO 59}$$

2. $$\sum_{k=1}^{\infty} (-1)^{k+1} J_0(kx) = \frac{1}{2} \qquad [0 < x < \pi] \qquad \text{KU 124(12)}$$

3. $$\begin{aligned} \sum_{k=1}^{\infty} \frac{1}{(2k-1)^2} J_0\{(2k-1)x\} \qquad \frac{\pi^2}{8} - \frac{|x|}{2} \qquad [-\pi < x < \pi] \qquad \text{KU 124} \\ = \frac{\pi^2}{8} + \sqrt{x^2 - \pi^2} - \frac{x}{2} - \pi \arccos \frac{\pi}{x} \qquad [\pi < x < 2\pi] \qquad \text{MO 59} \end{aligned}$$

4. $$\begin{aligned} \sum_{k=1}^{\infty} e^{-kz} J_0\left(k\sqrt{x^2 + y^2}\right) \\ = \frac{1}{r} - \frac{1}{2} + \sum_{k=1}^{\infty} \left\{ \frac{1}{\sqrt{(2ki\pi + z)^2 + x^2 + y^2}} - \frac{1}{\sqrt{(2ki\pi - z)^2 + x^2 + y^2}} \right\} \\ = \frac{1}{r} - \frac{1}{2} + \sum_{k=1}^{\infty} \frac{1}{(2k)!} B_{2k} r^{2k-1} P_{2k-1}\left(\frac{z}{r}\right) \qquad [0 < r < 2\pi] \qquad \text{MO 59} \end{aligned}$$

where $r = \sqrt{x^2 + y^2 + z^2}$ and where the radical indicates the square root with a positive real part. In formula **8.521** 4, the first equation holds when $x$ and $y$ are real and $\operatorname{Re} z > 0$; the second equation holds when $x$, $y$, and $z$ are all real.
