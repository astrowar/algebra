# Exponentials and rational functions of $x$
**109** ... **2.33**

12.* $$\int x^m \exp{(-\beta x^n)}\, dx = -\frac{\exp{(-\beta x^n)}}{n\beta} \qquad \left[\gamma = \frac{m+1}{n} = 1\right]$$

13.* $$\int x^m \exp{(-\beta x^n)}\, dx = -\frac{\exp{(-\beta x^n)}}{n}\left(\frac{x^n}{\beta} + \frac{1}{\beta^2}\right) \qquad \left[\gamma = \frac{m+1}{n} = 2\right]$$

14.* $$\begin{aligned} \int x^m \exp{(-\beta x^n)}\, dx = -\frac{\exp{(-\beta x^n)}}{n}\left(\frac{x^{2n}}{\beta} + \frac{2x^n}{\beta^2} + \frac{2}{\beta^3}\right) \\ \left[\gamma = \frac{m+1}{n} = 3\right] \end{aligned}$$

15.* $$\begin{aligned} \int x^m \exp{(-\beta x^n)}\, dx = -\frac{\exp{(-\beta x^n)}}{n}\left(\frac{x^{3n}}{\beta} + \frac{3x^{2n}}{\beta^2} + \frac{6x^n}{\beta^3} + \frac{6}{\beta^4}\right) \\ \left[\gamma = \frac{m+1}{n} = 4\right] \end{aligned}$$

16.* $$\int e^{-\beta x^n}\, dx = \frac{1}{2}\sqrt{\frac{\pi}{\beta}}\, \operatorname{erf}{(\sqrt{\beta} x)} \qquad [\beta \neq 0]$$

17.* $$\begin{aligned} \int \frac{\exp{(-\beta x^n)}}{x^m}\, dx &= -\frac{\beta^z\, \Gamma{(-z, \beta x^n)}}{n} \\ &= -\frac{\beta^z}{n} \int_{\beta x^n}^{\infty} \frac{e^{-t}}{t^{z+a}}\, dt \end{aligned}$$
$$z = \frac{m-1}{n}$$

18.* $$\int \frac{\exp{(-\beta x^n)}}{x}\, dx = \frac{\operatorname{Ei}{(-\beta x^n)}}{n}$$

19.* $$\int \frac{\exp{(-\beta x^n)}}{x^m}\, dx = (-1)^z \frac{\exp{(-\beta x^n)}}{n z!} \sum_{k=0}^{z-1} (-1)^k \frac{\beta^{z-k-1}}{x^{n(k+1)}} + (-1)^z \frac{\beta^z}{n z!} \operatorname{Ei}{(-\beta x^n)}$$
$$\left[z = \frac{m-1}{n} = 1, 2, \ldots, \quad m = 2, 3, \ldots\right]$$

20.* $$\int \frac{\exp{(-\beta x^n)}}{x^m}\, dx = -\frac{\exp{(-\beta x^n)}}{n x^n} - \frac{\beta \operatorname{Ei}{(-\beta x^n)}}{n} \qquad \left[z = \frac{m-1}{n} = 1\right]$$

21.* $$\begin{aligned} \int \frac{\exp{(-\beta x^n)}}{x^m}\, dx = -\frac{\exp{(-\beta x^n)}}{2n x^{2n}} + \frac{\beta \exp{(-\beta x^n)}}{2n x^n} + \frac{\beta^2 \operatorname{Ei}{(-\beta x^n)}}{2n} \\ \left[z = \frac{m-1}{n} = 2\right] \end{aligned}$$

22.* $$\begin{aligned} \int \frac{\exp{(-\beta x^n)}}{x^m}\, dx = -\frac{\exp{(-\beta x^n)}}{3n x^{3n}} + \frac{\beta \exp{(-\beta x^n)}}{6n x^{2n}} - \frac{\beta^2 \exp{(-\beta x^n)}}{6n x^n} - \frac{\beta^3 \operatorname{Ei}{(-\beta x^n)}}{6n} \\ \left[z = \frac{m-1}{n} = 3\right] \end{aligned}$$

23.* $$\int \frac{\exp{(-\beta x^2)}}{x^2}\, dx = -\frac{\exp{(-\beta x^2)}}{x} - \sqrt{\beta\pi}\, \operatorname{erf}{(\sqrt{\beta} x)}$$
