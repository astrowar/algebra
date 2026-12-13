# Trigonometric Functions
**214** ... **2.631**

4. $$\int \frac{\sin ax \, dx}{(1 - \sin ax + \cos ax)\sqrt{\sin 2ax}} = \frac{\sqrt{2}}{a}\left\{\sqrt{\tan ax} - E\left(\alpha, \frac{1}{\sqrt{2}}\right)\right\}$$
$$\left[ax \neq \frac{\pi}{2}\right]$$
BY (287.55)

5. $$\int \frac{(1 + \cos ax)\, dx}{(1 + \sin ax + \cos ax)\sqrt{\sin 2ax}} = \frac{\sqrt{2}}{a}E\left(\alpha, \frac{1}{\sqrt{2}}\right)$$
BY (287.51)

6. $$\int \frac{(1 + \cos ax)\, dx}{(1 - \sin ax + \cos ax)\sqrt{\sin 2ax}} = \frac{\sqrt{2}}{a}\left\{F\left(\alpha, \frac{1}{\sqrt{2}}\right) - E\left(\alpha, \frac{1}{\sqrt{2}}\right) + \sqrt{\tan ax}\right\}$$
$$\left[ax \neq \frac{\pi}{2}\right]$$
BY (287.56)

7. $$\int \frac{(1 - \sin ax + \cos ax)\, dx}{(1 + \sin ax + \cos ax)\sqrt{\sin 2ax}} = \frac{\sqrt{2}}{a}\left\{2E\left(\alpha, \frac{1}{\sqrt{2}}\right) - F\left(\alpha, \frac{1}{\sqrt{2}}\right)\right\}$$
BY (287.53)

8. $$\int \frac{(1 + \sin ax + \cos ax)\, dx}{[1 + \cos ax + (1 - 2r^2)\sin ax]\sqrt{\sin 2ax}} = \frac{\sqrt{2}}{a}\Pi\left(\alpha, r^2, \frac{1}{\sqrt{2}}\right).$$
BY (287.52)

**2.63–2.65 Products of trigonometric functions and powers**

**2.631**

1. $$\begin{aligned}\int x^r \sin^p x \cos^q x \, dx &= \frac{1}{(p+q)^2}\left[(p+q)x^r \sin^{p+1} x \cos^{q-1} x\right.\\ &\quad\left.+ rx^{r-1}\sin^p x \cos^q x - r(r-1)\int x^{r-2}\sin^p x \cos^q x \, dx\right.\\ &\quad\left.- rp\int x^{r-1}\sin^{p-1} x \cos^{q-1} x \, dx + (q-1)(p+q)\int x^r \sin^p x \cos^{q-2} x \, dx\right]\\ &= \frac{1}{(p+q)^2}\left[-(p+q)x^r \sin^{p-1} x \cos^{q+1} x\right.\\ &\quad\left.+ rx^{r-1}\sin^p x \cos^q x - r(r-1)\int x^{r-2}\sin^p x \cos^q x \, dx\right.\\ &\quad\left.+ rq\int x^{r-1}\sin^{p-1} x \cos^{q-1} x \, dx + (p-1)(p+q)\int x^r \sin^{p-2} x \cos^q x \, dx\right]\end{aligned}$$
GU (331)(1)

2. $$\begin{aligned}\int x^m \sin^n x \, dx &= \frac{x^{m-1}\sin^{n-1} x}{n^2}\{m \sin x - nx \cos x\}\\ &\quad + \frac{n-1}{n}\int x^m \sin^{n-2} x \, dx - \frac{m(m-1)}{n^2}\int x^{m-2}\sin^n x \, dx\end{aligned}$$

3. $$\begin{aligned}\int x^m \cos^n x \, dx &= \frac{x^{m-1}\cos^{n-1} x}{n^2}\{m \cos x + nx \sin x\}\\ &\quad + \frac{n-1}{n}\int x^m \cos^{n-2} x \, dx - \frac{m(m-1)}{n^2}\int x^{m-2}\cos^n x \, dx\end{aligned}$$
