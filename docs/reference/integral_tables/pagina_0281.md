# Trigonometric Functions
**232** ... **2.673**

**2.673**

1. $$\begin{aligned}
&\int \sinh^{2m}(ax+b)\sin^{2n}(cx+d)\,dx \\
&\quad = \frac{(-1)^m}{2^{2m+2n}}\binom{2m}{m}\binom{2n}{n}x + \frac{(-1)^{m+n}}{2^{2m+2n-1}}\binom{2m}{m}\sum_{k=0}^{n-1}\frac{(-1)^k}{(2n-2k)c}\binom{2n}{k}\sin[(2n-2k)(cx+d)] \\
&\quad\quad + \frac{(-1)^n}{2^{2m+2n-2}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^{j+k}\binom{2m}{j}\binom{2n}{k}}{(2m-2j)^2a^2+(2n-2k)^2c^2} \\
&\quad\quad \times \{(2m-2j)a\sinh[(2m-2j)(ax+b)]\cos[(2n-2k)(cx+d)]\} \\
&\quad\quad + (2-2k)c\cosh[(2m-2j)(ax+b)]\sin[(2n-2k)(cx+d)]
\end{aligned}$$

GU (354)(3a)

2. $$\begin{aligned}
&\int \sinh^{2m}(ax+b)\sin^{2n-1}(cx+d)\,dx \\
&\quad = \frac{(-1)^{m+n}}{2^{2m+2n-2}}\binom{2m}{m}\sum_{k=0}^{n-1}\frac{(-1)^k}{(2n-2k-1)c}\binom{2n-1}{k}\cos[(2n-2k-1)(cx+d)] \\
&\quad\quad + \frac{(-1)^{n-1}}{2^{2m+2n-3}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^{j+k}\binom{2m}{j}\binom{2n-1}{k}}{(2m-2j)^2a^2+(2n-2k-1)^2c^2} \\
&\quad\quad \times \{(2m-2j)a\sinh[(2m-2j)(ax+b)]\sin[(2n-2k-1)(cx+d)]\} \\
&\quad\quad - (2n-2k-1)c\cosh[(2m-2j)(ax+b)]\cos[(2n-2k-1)(cx+d)]
\end{aligned}$$

GU (354)(3b)

3. $$\begin{aligned}
&\int \sinh^{2m-1}(ax+b)\sin^{2n}(cx+d)\,dx \\
&\quad = \frac{\binom{2n}{n}}{2^{2m+2n-2}}\sum_{j=0}^{m-1}\frac{(-1)^j\binom{2m-1}{j}}{(2m-2j-1)a}\cosh[(2m-2j-1)(ax+d)] \\
&\quad\quad + \frac{(-1)^n}{2^{2m+2n-3}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^{j+k}\binom{2m-1}{j}\binom{2n}{k}}{(2m-2j-1)^2a^2+(2n-2k)^2c^2} \\
&\quad\quad \times \{(2m-2j-1)a\cosh[(2m-2j-1)(ax+b)]\cos[(2n-2k)(cx+d)]\} \\
&\quad\quad + (2n-2k)c\sinh[(2m-2j-1)(ax+b)]\sin[(2n-2k)(cx+d)]
\end{aligned}$$

GU (354)(3c)
