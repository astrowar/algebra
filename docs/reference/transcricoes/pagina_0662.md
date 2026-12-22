# Multiple integrals
**613** ... **4.635**

**4.632**

1. $$\int\int\cdots\int\limits_{\substack{x_1\geq0,x_2\geq0,\ldots,x_n\geq0\\ x_1+x_2+\cdots+x_n\leq h}} dx_1\,dx_2\cdots dx_n = \frac{h^n}{n!}$$

[the volume of an $n$-dimensional simplex] FI III 472

2. $$\int\int\cdots\int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq R^2} dx_1\,dx_2\cdots dx_n = \frac{\sqrt{\pi^n}}{\Gamma\left(\frac{n}{2}+1\right)}R^n$$

[the volume of an $n$-dimensional sphere]

FI III 473

**4.633** $$\int\int\cdots\int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq1} \frac{dx_1\,dx_2\cdots dx_n}{\sqrt{1-x_1^2-x_2^2-\cdots-x_n^2}} = \frac{\pi^{(n+1)/2}}{\Gamma\left(\frac{n+1}{2}\right)} \quad [n>1]$$

[half-area of the surface of an $(n+1)$-dimensional sphere $x_1^2+x_2^2+\cdots+x_{n+1}^2=1$] FI III 474

**4.634**$^{8}$

$$\begin{aligned}\int\int\cdots\int\limits_{\substack{x_1\geq0,x_2\geq0,\ldots,x_n\geq0\\ \left(\frac{x_1}{q_1}\right)^{\alpha_1}+\left(\frac{x_2}{q_2}\right)^{\alpha_2}+\cdots+\left(\frac{x_n}{q_n}\right)^{\alpha_n}\leq1}} x_1^{p_1-1}x_2^{p_2-1}\cdots x_n^{p_n-1}\,dx_1\,dx_2\,\ldots\,dx_n\\ =\frac{q_1^{p_1}q_2^{p_2}\cdots q_n^{p_n}}{\alpha_1\alpha_2\cdots\alpha_n}\,\frac{\Gamma\left(\frac{p_1}{\alpha_1}\right)\Gamma\left(\frac{p_2}{\alpha_2}\right)\cdots\Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}+1\right)}\end{aligned}$$

$[\alpha_i>0,\quad p_i>0,\quad q_i>0,\quad i=1,2,\ldots,n]$ FI III 477

**4.635**

1.$^{8}$

$$\begin{aligned}\int\int\cdots\int\limits_{\substack{x_1\geq0,x_2\geq0,\ldots,x_n\geq0\\ \left(\frac{x_1}{q_1}\right)^{\alpha_1}+\left(\frac{x_2}{q_2}\right)^{\alpha_2}+\cdots+\left(\frac{x_n}{q_n}\right)^{\alpha_n}\geq1}} f\left[\left(\frac{x_1}{q_1}\right)^{\alpha_1}+\left(\frac{x_2}{q_2}\right)^{\alpha_2}+\cdots+\left(\frac{x_n}{q_n}\right)^{\alpha_n}\right]\\ &\times x_1^{p_1-1}x_2^{p_2-1}\cdots x_n^{p_n-1}\,dx_1\,dx_2\cdots dx_n\\ &=\frac{q_1^{p_1}q_2^{p_2}\cdots q_n^{p_n}}{\alpha_1\alpha_2\cdots\alpha_n}\,\frac{\Gamma\left(\frac{p_1}{\alpha_1}\right)\Gamma\left(\frac{p_2}{\alpha_2}\right)\cdots\Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}\right)}\int_1^\infty f(x)x^{\frac{p_1}{\alpha_1}+\frac{p_2}{\alpha_2}+\cdots+\frac{p_n}{\alpha_n}-1}\,dx\end{aligned}$$

under the assumption that the integral on the right converges absolutely. FI III 487
