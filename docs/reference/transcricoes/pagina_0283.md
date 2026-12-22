# Trigonometric Functions
**234** ... **2.673**

7. $$\int \sinh^{2m-1}(ax+b)\cos^{2n}(cx+d)\, dx$$
$$
\begin{aligned}
&=\frac{\binom{2n}{n}}{2^{2m+2n-2}}\sum_{j=0}^{m-1}\frac{(-1)^j\binom{2m-1}{j}}{(2m-2j-1)a}\cosh[(2m-2j-1)(ax+d)]\\
&\quad+\frac{1}{2^{2m-2n-3}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^j\binom{2m}{j}\binom{2n}{k}}{(2m-2j-1)^2a^2+(2n-2k)^2c^2}\\
&\quad\times\{(2m-2j-1)a\cosh[(2m-2j-1)(ax+b)]\cos[(2n-2k)(cx+d)]\}\\
&\quad+(2n-2k)c\sinh[(2m-2j-1)(ax+b)]\sin[(2n-2k)(cx+d)]
\end{aligned}
$$
GU (354)(4b)

8. $$\int \sinh^{2m-1}(ax+b)\cos^{2n-1}(cx+d)\, dx$$
$$
\begin{aligned}
&=\frac{1}{2^{2m+2n-4}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^j\binom{2m-1}{j}\binom{2n-1}{k}}{(2m-2j-1)^2a^2+(2n-2k-1)^2c^2}\\
&\quad\times\{(2m-2j-1)a\cosh[(2m-2j-1)(ax+b)]\cos[(2n-2k-1)(cx+d)]\}\\
&\quad+(2n-2k-1)c\sinh[(2m-2j-1)(ax+b)]\sin[(2n-2k-1)(cx+d)]
\end{aligned}
$$
GU (354)(4b)

9. $$\int \cosh^{2m}(ax+b)\sin^{2n}(cx+d)\, dx$$
$$
\begin{aligned}
&=\frac{\binom{2m}{m}\binom{2n}{n}}{2^{2m+2n}}x+\frac{(-1)^n\binom{2m}{m}}{2^{2m+2n-1}}\sum_{k=0}^{m-1}\frac{(-1)^k\binom{2n}{k}}{(2n-2k)c}\sin[(2n-2k)(cx+d)]\\
&\quad+\frac{\binom{2n}{n}}{2^{2m+2n-1}}\sum_{j=0}^{m-1}\frac{\binom{2m}{j}}{(2m-2j)a}\sinh[(2m-2j)(ax+b)]\\
&\quad+\frac{(-1)^n}{2^{2m+2n-2}}\sum_{j=0}^{m-1}\sum_{k=0}^{n-1}\frac{(-1)^k\binom{2m}{j}\binom{2n}{k}}{(2m-2j)^2a^2+(2n-2k)^2c^2}\\
&\quad\times\{(2m-2j)a\sinh[(2m-2j)(ax+b)]\cos[(2n-2k)(cx+d)]\}\\
&\quad+(2n-2k)c\cosh[(2m-2j)(ax+b)]\sin[(2n-2k)(cx+d)]
\end{aligned}
$$
GU (354)(5a)
