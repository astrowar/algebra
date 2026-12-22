# Trigonometric Functions
**470** ... **3.835**

2. $$\begin{aligned} \int_0^\infty \frac{\sin^{2m+1} x \cos^n x}{(1-2a\cos x + a^2)^p} \cdot \frac{dx}{x} \\ &= \frac{n!\,\pi}{2^{n+1}(2m+n+1)!(1+a)^{2p}} \sum_{k=0}^n \frac{(-1)^k (2m+2n-2k+1)!!\,(2m+2k-1)!!}{k!\,(n-k)!} \\ &\quad \times F\left(m+n-k+\frac{3}{2},\, p;\, 2m+n+2;\, \frac{4a}{(1+a)^2}\right) \\ &\quad [a \neq \pm 1] \end{aligned}$$ GW (333)(62)

**3.835**

1. $$\int_0^\infty \frac{\cos^{2m} x \cos 2mx \sin x}{a^2 \cos^2 x + b^2 \sin^2 x} \cdot \frac{dx}{x} = \frac{\pi}{2} \frac{b^{2m-1}}{a(a+b)^{2m}} \qquad [ab > 0]$$ BI (182)(31)a

2. $$\int_0^\infty \frac{\cos^{2m-1} x \cos 2mx \sin x}{a^2 \cos^2 x + b^2 \sin^2 x} \cdot \frac{dx}{x} = \frac{\pi}{2a} \frac{b^{2m-1}}{(a+b)^{2m}} \qquad [ab > 0]$$ LI (182)(32)a

**3.836**

1. $$\int_0^\infty \left(\frac{\sin x}{x}\right)^n \frac{\sin mx}{x}\, dx = \frac{\pi}{2} \qquad [m \ge n]$$ LI (159)(12)

2.$^{11}$ $$\int_0^\infty \left(\frac{\sin x}{x}\right)^n \cos mx\, dx = \frac{n\pi}{2^n} \sum_{k=0}^{\lfloor \frac{1}{2}(m+n) \rfloor} \frac{(-1)^k (n+m-2k)^{n-1}}{k!\,(n-k)!} \qquad [0 \le m < n]$$
$$= 0 \qquad [m \ge n \ge 2]$$
$$= \frac{\pi}{4} \qquad [m = n = 1]$$
GI(159)(14), ET I 20(11)

3. $$\int_0^\infty \left(\frac{\sin x}{x}\right)^{n-1} \sin nx \cos x \frac{dx}{x} = \frac{\pi}{2} \qquad [n \ge 1]$$ BI (159)(20)

4.$^{8}$ $$\int_0^\infty \left(\frac{\sin x}{x}\right)^n \frac{\sin(anx)}{x}\, dx = \frac{\pi}{2} \left[1 - \frac{1}{2^{n-1} n!} \sum_{k=0}^{\lfloor \frac{1}{2} n(1+a) \rfloor} (-1)^k \binom{n}{k} (n+an-2k)^n \right]$$
$$[\text{all real } a,\ n \ge 1]$$ ET I 20(11)

5.$^{10}$ $$I_n(b) = \frac{2}{\pi} \int_0^\infty \left(\frac{\sin x}{x}\right)^n \cos bx\, dx = n \left(2^{n-1} n!\right)^{-1} \sum_{k=0}^{[r]} (-1)^k \binom{n}{k} (n-b-2k)^{n-1}$$
where $0 \le b < n$, $n \ge 1$, $r = (n-b)/2$, and $[r]$ is the largest integer contained in $r$
LO V 340(14)

6.$^{11}$ $$\int_0^\infty \left(\frac{\sin x}{x}\right)^n \cos anx\, dx = 0 \qquad [a \le -1 \text{ or } a \ge 1,\quad n \ge 2;\quad \text{for } n=1 \text{ see } \textbf{3.741 2}]$$

**3.837**

1. $$\int_0^{\pi/2} \frac{x^2\, dx}{\sin^2 x} = \pi \ln 2$$ BI (206)(9)

2. $$\int_0^{\pi/4} \frac{x^2\, dx}{\sin^2 x} = -\frac{\pi^2}{16} + \frac{\pi}{4} \ln 2 + \boldsymbol{G} = 0.8435118417\ldots$$ BI (204)(10)
