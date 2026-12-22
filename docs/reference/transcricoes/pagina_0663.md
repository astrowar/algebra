# Multiple Integrals
**614** ... **4.636**

2.$^{8}$
$$\begin{aligned} &\int\int\cdots\int_{\substack{x_1\geq0,x_2\geq0,\cdots,x_n\geq0\\ \left(\frac{x_1}{q_1}\right)^{\alpha_1}+\left(\frac{x_2}{q_2}\right)^{\alpha_2}+\cdots+\left(\frac{x_n}{q_n}\right)^{\alpha_n}\leq1}} f\left[\left(\frac{x_1}{q_1}\right)^{\alpha_1} + \left(\frac{x_2}{q_2}\right)^{\alpha_2} + \cdots + \left(\frac{x_n}{q_n}\right)^{\alpha_n}\right] \\ &\qquad \times x_1^{p_1-1}x_2^{p_2-1}\ldots x_n^{p_n-1}\,dx_1\,dx_2\cdots\,dx_n \\ &= \frac{q_1^{p_1}q_2^{p_2}\ldots q_n^{p_n}}{\alpha_1\alpha_2\ldots\alpha_n} \frac{\Gamma\left(\frac{p_1}{\alpha_1}\right)\Gamma\left(\frac{p_2}{\alpha_2}\right)\cdots\Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(\frac{p_1}{\alpha_1} + \frac{p_2}{\alpha_2} + \cdots + \frac{p_n}{\alpha_n}\right)} \int_0^1 f(x)x^{\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}-1}\,dx \end{aligned}$$

under the assumptions that the one-dimensional integral on the right converges absolutely and that the numbers $q_i, \alpha_i$, and $p_i$ are positive.
FI III 479

In particular,

3.
$$\begin{aligned} &\int\int\cdots\int_{\substack{x_1\geq0,x_2\geq0,\ldots,x_n\geq0\\ x_1+x_2+\cdots+x_n\leq1}} x_1^{p_1-1}x_2^{p_2-1}\ldots x_n^{p_n-1}e^{-q(x_1+x_2+\cdots+x_n)}\,dx_1\,dx_2\ldots\,dx_n \\ &= \frac{\Gamma(p_1)\,\Gamma(p_2)\ldots\Gamma(p_n)}{\Gamma(p_1+p_2+\cdots+p_n)}\int_0^1 x^{p_1+p_2+\cdots+p_n-1}e^{-qx}\,dx \\ &\qquad [n>0,\quad p_1>0,\quad p_2>0,\ldots,p_n>0] \end{aligned}$$

4.$^{8}$
$$\begin{aligned} &\int\int\cdots\int_{\substack{x_1\geq0,x_2\geq0,\cdots,x_n\geq0\\ x_1^{\alpha_1}+x_2^{\alpha_2}+\cdots+x_n^{\alpha_n}\leq1}} \frac{x_1^{p_1-1}x_2^{p_2-1}\ldots x_n^{p_n-1}}{(1-x_1^{\alpha_1}-x_2^{\alpha_2}-\cdots-x_n^{\alpha_n})^{\mu}}\,dx_1\,dx_2\ldots\,dx_n \\ &= \frac{\Gamma(1-\mu)}{\alpha_1\alpha_2\ldots\alpha_n} \frac{\Gamma\left(\frac{p_1}{\alpha_1}\right)\Gamma\left(\frac{p_2}{\alpha_2}\right)\ldots\Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(1-\mu+\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}\right)} \\ &\qquad [p_1>0,\quad p_2>0,\ldots,p_n>0,\quad \mu<1] \end{aligned}$$
FI III 480

**4.636**

1.$^{8}$
$$\begin{aligned} &\int\int\cdots\int_{\substack{x_1\geq0,x_2\geq0,\ldots,x_n\geq0\\ x_1^{\alpha_1}+x_2^{\alpha_2}+\cdots+x_n^{\alpha_n}\geq1}} \frac{x_1^{p_1-1}x_2^{p_2-1}\ldots x_n^{p_n-1}}{(x_1^{\alpha_1}+x_2^{\alpha_2}+\cdots+x_n^{\alpha_n})^{\mu}}\,dx_1\,dx_2\ldots\,dx_n \\ &= \frac{1}{\alpha_1\alpha_2\ldots\alpha_n\left(\mu-\frac{p_1}{\alpha_1}-\frac{p_2}{\alpha_2}-\cdots-\frac{p_n}{\alpha_n}\right)} \frac{\Gamma\left(\frac{p_1}{\alpha_1}\right)\Gamma\left(\frac{p_2}{\alpha_2}\right)\ldots\Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}\right)} \\ &\qquad \left[p_1>0,\quad p_2>0,\ldots,p_n>0;\quad \mu>\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}\right] \end{aligned}$$
FI III 488
