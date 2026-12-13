# Hyperbolic functions and powers
**145** ... **2.477**

**2.477**

1. $$\int \frac{x^p \, dx}{\sinh^q x} = \frac{-p x^{p-1} \sinh x - (q-2) x^p \cosh x}{(q-1)(q-2) \sinh^{q-1} x} + \frac{p(p-1)}{(q-1)(q-2)} \int \frac{x^{p-2}}{\sinh^{q-2} x} \, dx$$
$$\begin{aligned}
&-\frac{q-2}{q-1} \int \frac{x^p \, dx}{\sinh^{q-2} x}
\end{aligned}$$
$$[q > 2]$$ GU (353)(8a)

2. $$\int \frac{x^p \, dx}{\cosh^q x} = \frac{p x^{p-1} \cosh x + (q-2) x^p \sinh x}{(q-1)(q-2) \cosh^{q-1} x} - \frac{p(p-1)}{(q-1)(q-2)} \int \frac{x^{p-2} \, dx}{\cosh^{q-2} x}$$
$$\begin{aligned}
&+\frac{q-2}{q-1} \int \frac{x^p \, dx}{\cosh^{q-2} x}
\end{aligned}$$
$$[q > 2]$$ GU (353)(10a)

3. $$\int \frac{x^n}{\sinh x} \, dx = \sum_{k=0}^{\infty} \frac{(2-2^{2k}) B_{2k}}{(n+2k)(2k)!} x^{n+2k}$$
$$[|x| < \pi, \quad n > 0]$$ GU(353)(8b)

4. $$\int \frac{x^n}{\cosh x} \, dx = \sum_{k=0}^{\infty} \frac{E_{2k} x^{n+2k+1}}{(n+2k+1)(2k)!}$$
$$\left[|x| < \frac{\pi}{2}, \quad n \geq 0\right]$$ GU (353)(10b)

5. $$\int \frac{dx}{x^n \sinh x} = -[1+(-1)^n] \frac{2^{n-1}-1}{n!} B_n \ln x$$
$$\begin{aligned}
&+\sum_{\substack{k=0 \\ k \neq \frac{n}{2}}}^{\infty} \frac{2-2^{2k}}{(2k-n)(2k)!} B_{2k} x^{2k-n}
\end{aligned}$$
$$[|x| < \pi, \quad n \geq 1]$$ GU (353)(9b)

6.$^{11}$ $$\int \frac{dx}{x^n \cosh x} = \sum_{\substack{k=0 \\ k \neq \frac{n-1}{2}}}^{\infty} \frac{E_{2k}}{(2k-n+1)(2k)!} x^{2k-n+1} + \frac{1}{2} [1+(-1)^n] + \frac{E_{n-1}}{(n-1)!} \ln x$$
$$\left[|x| < \frac{\pi}{2}\right]$$ GU (353)(11b)

7. $$\int \frac{x^n}{\sinh^2 x} \, dx = -x^n \coth x + n \sum_{k=0}^{\infty} \frac{2^{2k} B_{2k}}{(n+2k-1)(2k)!} x^{n+2k-1}$$
$$[n > 1, \quad |x| < \pi]$$ GU (353)(8c)

8. $$\int \frac{x^n}{\cosh^2 x} \, dx = x^n \tanh x - n \sum_{k=1}^{\infty} \frac{2^{2k} (2^{2k}-1) B_{2k}}{(n+2k-1)(2k)!} x^{n+2k-1}$$
$$\left[n > 1, \quad |x| < \frac{\pi}{2}\right]$$ GU (353)(10c)

9. $$\int \frac{dx}{x^n \sinh^2 x} = -\frac{\coth x}{x^n} - [1-(-1)^n] \frac{2^n n}{(n+1)!} B_{n+1} \ln x$$
$$\begin{aligned}
&-\frac{n}{x^{n+1}} \sum_{\substack{k=0 \\ k \neq \frac{n+1}{2}}}^{\infty} \frac{B_{2k}}{(2k-n-1)(2k)!} (2x)^{2k}
\end{aligned}$$
$$[|x| < \pi]$$ GU (353)(9c)
