# Trigonometric functions and powers
**219** ... **2.641**

**2.639**

1. $$\begin{aligned} \int \frac{\sin x \, dx}{x^{2n}} = \frac{(-1)^{n+1}}{x(2n-1)!} \Bigg\{ &\sum_{k=0}^{n-2} \frac{(-1)^k (2k+1)!}{x^{2k+1}} \cos x \\ &+ \sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k)!}{x^{2k}} \sin x \Bigg\} + \frac{(-1)^{n+1}}{(2n-1)!} \operatorname{ci}(x) \end{aligned}$$

GU (333)(6b)a

2. $$\begin{aligned} \int \frac{\sin x}{x^{2n+1}} \, dx = \frac{(-1)^{n+1}}{x(2n)!} \Bigg\{ &\sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k)!}{x^{2k}} \cos x \\ &+ \sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k+1)!}{x^{2k+1}} \sin x \Bigg\} + \frac{(-1)^n}{(2n)!} \operatorname{si}(x) \end{aligned}$$

GU (333)(6b)a

3. $$\begin{aligned} \int \frac{\cos x \, dx}{x^{2n}} \, dx = \frac{(-1)^{n+1}}{x(2n-1)!} \Bigg\{ &\sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k)!}{x^{2k}} \cos x \\ &- \sum_{k=0}^{n-2} \frac{(-1)^k (2k+1)!}{x^{2k+1}} \sin x \Bigg\} + \frac{(-1)^n}{(2n-1)!} \operatorname{si}(x) \end{aligned}$$

GU (333)(7b)

4. $$\begin{aligned} \int \frac{\cos x \, dx}{x^{2n+1}} = \frac{(-1)^{n+1}}{x(2n)!} \Bigg\{ &\sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k+1)!}{x^{2k+1}} \cos x \\ &- \sum_{k=0}^{n-1} \frac{(-1)^{k+1} (2k)!}{x^{2k}} \sin x \Bigg\} + \frac{(-1)^n}{(2n)!} \operatorname{ci}(x) \end{aligned}$$

GU (333)(7b)

**2.641**

1. $$\int \frac{\sin kx}{a+bx} \, dx = \frac{1}{b} \left[ \cos \frac{ka}{b} \operatorname{si}(u) - \sin \frac{ka}{b} \operatorname{ci}(u) \right] \qquad \left[ u = \frac{k}{b}(a+bx) \right]$$

2. $$\int \frac{\cos kx}{a+bx} \, dx = \frac{1}{b} \left[ \cos \frac{ka}{b} \operatorname{ci}(u) + \sin \frac{ka}{b} \operatorname{si}(u) \right] \qquad \left[ u = \frac{k}{b}(a+bx) \right]$$

3. $$\int \frac{\sin kx}{(a+bx)^2} \, dx = -\frac{1}{b} \frac{\sin kx}{a+bx} + \frac{k}{b} \int \frac{\cos kx}{a+bx} \, dx \qquad (\text{see } \mathbf{2.641}\ 2)$$

4. $$\int \frac{\cos kx}{(a+bx)^2} \, dx = -\frac{1}{b} \frac{\cos kx}{a+bx} - \frac{k}{b} \int \frac{\sin kx}{a+bx} \, dx \qquad (\text{see } \mathbf{2.641}\ 1)$$

5. $$\int \frac{\sin kx}{(a+bx)^3} \, dx = -\frac{\sin kx}{2b(a+bx)^2} - \frac{k \cos kx}{2b^2(a+bx)} - \frac{k^2}{2b^2} \int \frac{\sin kx}{a+bx} \, dx$$

(see **2.641** 1)
