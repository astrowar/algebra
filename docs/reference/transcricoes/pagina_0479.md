# Trigonometric Functions
**430** ... **3.737**

**3.737**

1.$^8$
$$\begin{aligned}
\int_0^\infty \frac{\cos(ax)\,dx}{(b^2+x^2)^n} &= \frac{\pi e^{-ab}}{(2b)^{2n-1}(n-1)!} \sum_{k=0}^{n-1} \frac{(2n-k-2)!\,(2ab)^k}{k!\,(n-k-1)!} \\
&= \frac{(-1)^{n-1}\pi}{2b^{2n-1}(n-1)!} \left[ \frac{d^{n-1}}{dp^{n-1}} \left( \frac{e^{-ab\sqrt{p}}}{\sqrt{p}} \right) \right]_{p=1} \\
&= \frac{(-1)^{n-1}\pi}{2b^{2n-1}(n-1)!} \left[ \frac{d^{n-1}}{dp^{n-1}} \left( \frac{e^{-abp}}{(1+p)^n} \right) \right]_{p=1} \\
&\qquad [a>0,\quad b>0] \quad \text{GW(333)(67b), WA 209, WA 192}
\end{aligned}$$

2.
$$\begin{aligned}
\int_0^\infty \frac{x\sin(ax)\,dx}{(x^2+\beta^2)^{n+1}} &= \frac{\pi a e^{-a\beta}}{2^{2n}n!\,\beta^{2n-1}} \sum_{k=0}^{n-1} \frac{(2n-k-2)!\,(2a\beta)^k}{k!\,(n-k-1)!} \\
&= \frac{\pi}{2} e^{-a\beta} \\
&\qquad [n=0,\quad \beta \ge 0] \\
&\qquad [a>0,\quad \operatorname{Re}\beta > 0] \quad \text{GW (333)(66c)}
\end{aligned}$$

3.
$$\begin{aligned}
\int_0^\infty \frac{\sin(ax)\,dx}{x\,(\beta^2+x^2)^{n+1}} &= \frac{\pi}{2\beta^{2n+2}} \left[ 1 - \frac{e^{-a\beta}}{2^n n!} F_n(a\beta) \right] \\
&\quad [a>0,\quad \operatorname{Re}\beta > 0,\quad F_0(z)=1,\quad F_1(z)=z+2,\ldots, F_n(z)=(z+2n)F_{n-1}(z)-zF_{n-1}'(z)] \\
&\qquad \text{GW (333)(66e)}
\end{aligned}$$

4.
$$\int_0^\infty \frac{x\sin(ax)\,dx}{(b^2+x^2)^3} = \frac{\pi a}{16b^3}(1+ab)e^{-ab} \qquad [a>0,\quad b>0] \quad \text{BI(170)(5), ET I 67(35)a}$$

5.
$$\int_0^\infty \frac{x\sin(ax)\,dx}{(b^2+x^2)^4} = \frac{\pi a}{96b^5}\left(3+3ab+a^2b^2\right)e^{-ab} \qquad [a>0,\quad b>0] \quad \text{BI(170)(6), ET I 67(35)a}$$

6.
$$\begin{aligned}
\int_0^\infty \frac{x^3 \sin ax}{(x^2+\beta^2)^{n+1}}\,dx &= \frac{\pi e^{-a\beta}}{2^{2n}n!\,\beta^{2n-2}} \left[ 2^{n-1}(2n-3)!!\,(2-\beta a) \right. \\
&\quad \left. - \sum_{k=1}^{n-1} \frac{(2n-k-2)!\,2^k(\beta a)^{k-1}}{k!\,(n-k-1)!} \left[ k(k+1)-2(k+1)\beta a + \beta^2 a^2 \right] \right]
\end{aligned}$$

**3.738**

1.
$$\begin{aligned}
\int_0^\infty \frac{x^{m-1}\sin(ax)}{x^{2n}+\beta^{2n}}\,dx &= -\frac{\pi \beta^{m-2n}}{2n} \sum_{k=1}^{n} \exp\left[ -a\beta \sin \frac{(2k-1)\pi}{2n} \right] \\
&\quad \times \cos\left\{ \frac{(2k-1)m\pi}{2n} + a\beta \cos \frac{(2k-1)\pi}{2n} \right\} \\
&\quad [m \text{ is even}], \quad \left[ a>0,\quad |\arg\beta| < \frac{\pi}{2n}, \quad 0 < m \le 2n \right] \quad \text{ET I 67(38)}
\end{aligned}$$

2.
$$\begin{aligned}
\int_0^\infty \frac{x^{m-1}\cos(ax)}{x^{2n}+\beta^{2n}}\,dx &= \frac{\pi \beta^{m-2n}}{2n} \sum_{k=1}^{n} \exp\left[ -a\beta \sin \frac{(2k-1)\pi}{2n} \right] \\
&\quad \times \sin\left\{ \frac{(2k-1)m\pi}{2n} + a\beta \cos \frac{(2k-1)\pi}{2n} \right\} \\
&\quad [m \text{ is odd}], \quad \left[ a>0,\quad |\arg\beta| < \frac{\pi}{2n}, \quad 0 < m < 2n+1 \right] \quad \text{BI(160)(29)a, ET I 10(29)}
\end{aligned}$$
