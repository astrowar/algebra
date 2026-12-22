# Multiple Integrals
**616** ... **4.639**

**4.639**

1. $$\begin{aligned} \int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq 1}\int\int\cdots\int &(p_1x_1+p_2x_2+\cdots+p_nx_n)^{2m}\; dx_1\, dx_2\, \ldots\, dx_n \\ &= \frac{(2m-1)!!}{2^m}\,\frac{\sqrt{\pi^n}}{\Gamma\left(\frac{n}{2}+m+1\right)}\,\left(p_1^2+p_2^2+\cdots+p_n^2\right)^m \end{aligned}$$

FI III 482

2. $$\int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq 1}\int\int\cdots\int (p_1x_1+p_2x_2+\cdots+p_nx_n)^{2m+1}\; dx_1\, dx_2\, \ldots\, dx_n = 0$$

FI III 483

**4.641**

1.$^{11}$ $$\begin{aligned} \int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq 1}\int\int\cdots\int &e^{p_1x_1+p_2x_2+\cdots+p_nx_n}\; dx_1\, dx_2\, \ldots\, dx_n \\ &= \sqrt{\pi^n}\sum_{k=0}^{\infty}\frac{1}{k!\,\Gamma\left(\frac{n}{2}+k+1\right)}\left(\frac{p_1^2+p_2^2+\cdots+p_n^2}{4}\right)^k \end{aligned}$$

FI III 483

2. $$\int\limits_{x_1^2+x_2^2+\cdots+x_{2n}^2\leq 1}\int\int\cdots\int e^{p_1x_1p_2x_2+\cdots+p_{2n}x_{2n}}\; dx_1\, dx_2\, \ldots\, dx_{2n} = \frac{(2\pi)^n\, I_n\left(\sqrt{p_1^2+p_2^2+\cdots+p_{2n}^2}\right)}{(p_1^2+p_2^2+\cdots+p_{2n}^2)^{n/2}}$$

FI III 483a

**4.642** $$\int\limits_{x_1^2+x_2^2+\cdots+x_n^2\leq R^2}\int\int\cdots\int f\left(\sqrt{x_1^2+x_2^2+\cdots+x_n^2}\right)\; dx_1\, dx_2\, \ldots\, dx_n = \frac{2\sqrt{\pi^n}}{\Gamma\left(\frac{n}{2}\right)}\int_0^R x^{n-1}f(x)\, dx,$$

where $f(x)$ is a function that is continuous on the interval $(0,R)$.

FI III 485

**4.643** $$\begin{aligned} \int_0^1\int_0^1\ldots\int_0^1 &f(x_1x_2\cdots x_n)(1-x_1)^{p_1-1}(1-x_2)^{p_2-1}\ldots(1-x_n)^{p_n-1} \\ &\times x_2^{p_1}x_3^{p_1+p_2}\ldots x_n^{p_1+p_2+\cdots+p_{n-1}}\; dx_1\, dx_2\, \ldots\, dx_n \\ &= \frac{\Gamma\left(p_1\right)\Gamma\left(p_2\right)\ldots\Gamma\left(p_n\right)}{\Gamma\left(p_1+p_2+\cdots+p_n\right)}\int_0^1 f(x)(1-x)^{p_1+p_2+\cdots+p_n-1}\, dx \end{aligned}$$

under the assumption that the integral on the right converges absolutely.

FI III 488

**4.644** $$\begin{aligned} \overbrace{\int\limits_{x_1^2+x_2^2+\cdots+x_n^2=1}\int\int\cdots\int}^{n-1} &f(p_1x_1+p_2x_2+\cdots+p_nx_n)\,\frac{dx_1\, dx_2\, \ldots\, dx_{n-1}}{|x_n|} \\ &= 2\int\limits_{x_1^2+x_2^2+\cdots+x_{n-1}^2\leq 1}\int\int\cdots\int f(p_1x_1+p_2x_2+\cdots+p_nx_n)\,\frac{dx_1\, dx_2\, \cdots\, dx_{n-1}}{\sqrt{1-x_1^2-x_2^2-\cdots-x_{n-1}^2}} \\ &= \frac{2\sqrt{\pi^{n-1}}}{\Gamma\left(\frac{n-1}{2}\right)}\int_0^{\pi} f\left(\sqrt{p_1^2+p_2^2+\cdots+p_n^2}\cos x\right)\sin^{n-2}x\; dx \qquad [n\geq 3] \end{aligned}$$

where $f(x)$ is continuous on the interval $\left\{-\sqrt{p_1^2+p_2^2+\cdots+p_n^2},\ \sqrt{p_1^2+p_2^2+\cdots+p_n^2}\right\}$.

FI III 489
