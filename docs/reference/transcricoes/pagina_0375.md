# Power and Algebraic Functions
**326** ... **3.252**

4. $$\int_0^\infty \frac{x\,dx}{(ax^2+2bx+c)^n}$$
$$\begin{aligned}
=\; &\frac{(-1)^n}{(n-1)!}\,\frac{\partial^{n-2}}{\partial c^{n-2}}\left\{\frac{1}{2\,(ac-b^2)}-\frac{b}{2\,(ac-b^2)^{\frac{3}{2}}}\operatorname{arccot}\frac{b}{\sqrt{ac-b^2}}\right\} &&\text{for } ac>b^2;\\[2pt]
=\; &\frac{(-1)^n}{(n-1)!}\,\frac{\partial^{n-2}}{\partial c^{n-2}}\left\{\frac{1}{2\,(ac-b^2)}+\frac{b}{4\,(b^2-ac)^{\frac{3}{2}}}\ln\frac{b+\sqrt{b^2-ac}}{b-\sqrt{b^2-ac}}\right\} &&\text{for } b^2>ac>0;\\[2pt]
=\; &\frac{a^{n-2}}{2(n-1)(2n-1)b^{2n-2}} &&\text{for } ac=b^2
\end{aligned}$$
$$[a>0,\quad b>0,\quad n\ge 2]\quad\text{GW (141)(5)}$$

5. $$\int_{-\infty}^\infty \frac{x\,dx}{(ax^2+2bx+c)^n}=-\frac{(2n-3)!!\,\pi\, b\, a^{n-2}}{(2n-2)!!\,(ac-b^2)^{\frac{2n-1}{2}}}\quad [ac>b^2,\quad a>0,\quad n\ge 2]$$
$$\text{GW (141)(6)}$$

6. $$\int_{-\infty}^\infty \frac{x^m\,dx}{(ax^2+2bx+c)^n}=\frac{(-1)^m\,\pi\, a^{n-m-1} b^m}{(2n-2)!!\,(ac-b^2)^{n-\frac{1}{2}}}$$
$$\times\sum_{k=0}^{[m/2]}\binom{m}{2k}(2k-1)!!\,(2n-2k-3)!!\left(\frac{ac-b^2}{b^2}\right)^k$$
$$[ac>b^2,\quad 0\le m\le 2n-2]\quad\text{GW (141)(17)}$$

7. $$\int_0^\infty \frac{x^n\,dx}{(ax^2+2bx+c)^{n+\frac{3}{2}}}=\frac{n!}{(2n+1)!!\,\sqrt{c}\,(\sqrt{ac}+b)^{n+1}}$$
$$[a\ge 0,\quad c>0,\quad b>-\sqrt{ac}]$$
$$\text{GW (213)(5a)}$$

8. $$\int_0^\infty \frac{x^{n+1}\,dx}{(ax^2+2bx+c)^{n+\frac{3}{2}}}=\frac{n!}{(2n+1)!!\,\sqrt{a}\,(\sqrt{ac}+b)^{n+1}}$$
$$[a>0,\quad c\ge 0,\quad b>-\sqrt{ac}]$$
$$\text{GW (213)(5b)}$$

9. $$\int_0^\infty \frac{x^{n+\frac{1}{2}}\,dx}{(ax^2+2bx+c)^{n+1}}=\frac{(2n-1)!!\,\pi}{2^{2n+\frac{1}{2}}\,(b+\sqrt{ac})^{n+\frac{1}{2}}\,n!\,\sqrt{a}}$$
$$[a>0,\quad c>0,\quad b+\sqrt{ac}>0]$$
$$\text{LI (21)(19)}$$

10.$^{6}$ $$\int_0^\infty \frac{x^{\mu-1}\,dx}{(1+2x\cos t+x^2)^\nu}=2^{\nu-\frac{1}{2}}\,(\sin t)^{\frac{1}{2}-\nu}\,t\,\Gamma\left(\nu+\frac{1}{2}\right)\operatorname{B}(\mu,2\nu-\mu)\,P_{\mu-\nu-\frac{1}{2}}^{\frac{1}{2}-\nu}(\cos t)$$
$$[0<t<\pi,\quad 0<\operatorname{Re}\mu<\operatorname{Re}2\nu]$$
$$\text{ET I 310(22)}$$
