# General formulas
**65** ... **2.02**

## 2.02 General formulas

1. $$\int a f \, dx = a \int f \, dx$$

2. $$\int [a f \pm b \varphi \pm c \psi \pm \dots] \, dx = a \int f \, dx \pm b \int \varphi \, dx \pm c \int \psi \, dx \pm \dots$$

3. $$\frac{d}{dx} \int f \, dx = f$$

4. $$\int f' \, dx = f$$

5. $$\int f' \varphi \, dx = f \varphi - \int f \varphi' \, dx$$
[integration by parts]

6. $$\int f^{(n+1)} \varphi \, dx = \varphi f^{(n)} - \varphi' f^{(n-1)} + \varphi'' f^{(n-2)} - \dots + (-1)^n \varphi^{(n)} f + (-1)^{n+1} \int \varphi^{(n+1)} f \, dx$$

7. $$\int f(x) \, dx = \int f[\varphi(y)] \varphi'(y) \, dy$$
$$[x = \varphi(y)] \quad [\text{change of variable}]$$

8.$^{11}$ $$\int (f)^n f' \, dx = \frac{(f)^{n+1}}{n+1}$$
$$[n \neq -1]$$
For $n = -1$
$$\int \frac{f' \, dx}{f} = \ln f$$

9. $$\int (a f + b)^n f' \, dx = \frac{(a f + b)^{n+1}}{a(n+1)}$$

10. $$\int \frac{f' \, dx}{\sqrt{a f + b}} = \frac{2\sqrt{a f + b}}{a}$$

11. $$\int \frac{f' \varphi - \varphi' f}{\varphi^2} \, dx = \frac{f}{\varphi}$$

12. $$\int \frac{f' \varphi - \varphi' f}{f \varphi} \, dx = \ln \frac{f}{\varphi}$$

13. $$\int \frac{dx}{f(f \pm \varphi)} = \pm \int \frac{dx}{f \varphi} \mp \int \frac{dx}{\varphi(f \pm \varphi)}$$

14. $$\int \frac{f' \, dx}{\sqrt{f^2 + a}} = \ln \left(f + \sqrt{f^2 + a}\right)$$

15. $$\int \frac{f \, dx}{(f+a)(f+b)} = \frac{a}{a-b} \int \frac{dx}{(f+a)} - \frac{b}{a-b} \int \frac{dx}{(f+b)}$$
For $a = b$
$$\int \frac{f \, dx}{(f+a)^2} = \int \frac{dx}{f+a} - a \int \frac{dx}{(f+a)^2}$$

16. $$\int \frac{f \, dx}{(f+\varphi)^n} = \int \frac{dx}{(f+\varphi)^{n-1}} - \int \frac{\varphi \, dx}{(f+\varphi)^n}$$

17. $$\int \frac{f' \, dx}{p^2 + q^2 f^2} = \frac{1}{pq} \arctan \frac{qf}{p}$$
