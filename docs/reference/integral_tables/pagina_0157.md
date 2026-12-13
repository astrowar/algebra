# The Exponential Function
**108** ... **2.326**

13.* $$\int e^{(ax^2+2bx+c)}\,dx = \frac{1}{2}\sqrt{\frac{\pi}{a}}\,\exp\left(\frac{ac-b^2}{a}\right)\operatorname{erfi}\left(\sqrt{a}x + \frac{b}{\sqrt{a}}\right)$$

$[a \neq 0]$

**2.326** $$\int \frac{xe^{ax}\,dx}{(1+ax)^2} = \frac{e^{ax}}{a^2(1+ax)}$$

$[a \neq 0]$

**2.33**

1.$^8$ $$\int e^{-(ax^2+2bx+c)}\,dx = \frac{1}{2}\sqrt{\frac{\pi}{a}}\,\exp\left(\frac{b^2-ac}{a}\right)\operatorname{erf}\left(\sqrt{a}x + \frac{b}{\sqrt{a}}\right)$$

$[a \neq 0]$

2.* $$\int e^{ax^2}\,dx = \frac{1}{2}\sqrt{\frac{\pi}{a}}\,\operatorname{erfi}\left(\sqrt{a}x\right)$$ where $\operatorname{erfi}(z) = \frac{\operatorname{erf}(iz)}{i}$ $\quad [a \neq 0]$

3.* $$\int e^{ax^2+bx+c}\,dx = \frac{1}{2}\sqrt{\frac{\pi}{a}}\,\exp\left(\frac{ac-b^2}{a}\right)\operatorname{erfi}\left(\sqrt{a}x + \frac{b}{\sqrt{a}}\right)$$

where $\operatorname{erfi}(z) = \frac{\operatorname{erf}(iz)}{i}$ $\quad [a \neq 0]$

4.* $$\int x^m e^{\pm ax^n}\,dx = \pm\frac{x^{m+1-n}}{na} \mp \frac{m+1-n}{na}\int x^{m-n}e^{\pm ax^n}\,dx$$

$[a \neq 0,\quad n \neq 0]$

5.* $$\int x^m e^{ax^n}\,dx = \frac{e^{ax^n}}{n}\left[(\gamma-1)!\sum_{k=0}^{\gamma-1}(-1)^{k+1-\gamma}\,\frac{x^{nk}}{k!\,a^{\gamma-k}}\right]$$

$\left[a \neq 0,\quad \gamma = \frac{m+1}{n} = 1,2,\ldots\right]$

6.* $$\int x^m e^{ax^n}\,dx = \frac{e^{ax^n}}{na}$$ $\left[a \neq 0,\quad \gamma = \frac{m+1}{n} = 1\right]$

7.* $$\int x^m e^{ax^n}\,dx = \frac{e^{ax^n}}{n}\left(\frac{x^n}{a} - \frac{1}{a^2}\right)$$ $\left[a \neq 0,\quad \gamma = \frac{m+1}{n} = 2\right]$

8.* $$\int x^m e^{ax^n}\,dx = \frac{e^{ax^n}}{n}\left(\frac{x^{2n}}{a} - \frac{2x^n}{a^2} + \frac{2}{a^3}\right)$$ $\left[a \neq 0,\quad \gamma = \frac{m+1}{n} = 3\right]$

9.* $$\int x^m e^{ax^n}\,dx = \frac{e^{ax^n}}{n}\left(\frac{x^{3n}}{a} - \frac{3x^{2n}}{a^2} + \frac{6x^n}{a^3} - \frac{6}{a^4}\right)$$ $\left[a \neq 0,\quad \gamma = \frac{m+1}{n} = 4\right]$

10.* $$\int x^m e^{-\beta x^n}\,dx = -\frac{\Gamma(\gamma,\beta x^n)}{n\beta^\gamma}$$ for $\Gamma(\alpha,x)$ see 8.350.2

$$= -\frac{1}{n\beta^\gamma}\int_{\beta x^n}^{\infty} t^{\gamma-1}e^{-t}\,dx$$ $\left[\gamma = \frac{m+1}{n},\quad \beta \neq 0,\quad n \neq 0\right]$

11.* $$\int x^m \exp\left(-\beta x^n\right)\,dx = -\frac{(\gamma-1)!}{n}\exp\left(-\beta x^n\right)\left[\sum_{k=0}^{\gamma-1}\frac{x^{nk}}{k!\,\beta^{\gamma-k}}\right]$$

$\left[\gamma = \frac{m+1}{n} = 1,2,\ldots\right]$
