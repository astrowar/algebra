# Differentiation of a definite integral with respect to a parameter
**21** ... **0.411**

## 0.33 Asymptotic series

**0.330** Included in the collection of all divergent series is the broad class of series known as *asymptotic* or *semiconvergent* series. *Despite the fact that these series diverge*, the values of the functions that they represent can be calculated with a high degree of accuracy if we take the sum of a suitable number of terms of such series. In the case of alternating asymptotic series, we obtain greatest accuracy if we break off the series in question at whatever term is of lowest absolute value. In this case, the error (in absolute value) does not exceed the absolute value of the first of the discarded terms (cf. **0.227 3**).

Asymptotic series have many properties that are analogous to the properties of convergent series, and, for that reason, they play a significant role in analysis.

The asymptotic expansion of a function is denoted as follows:

$$f(z) \sim \sum_{n=0}^{\infty} A_n z^{-n}$$

This is the definition of an asymptotic expansion. The divergent series $\sum_{n=0}^{\infty} \frac{A_n}{z^n}$ is called the *asymptotic expansion* of a function $f(z)$ in a given region of values of arg $z$ if the expression $R_n(z) = z^n [f(z) - S_n(z)]$, where $S_n(z) = \sum_{k=0}^{n} \frac{A_k}{z^k}$, satisfies the condition $\lim_{|z| \to \infty} R_n(z) = 0$ for fixed $n$. FI II 820

A divergent series that represents the asymptotic expansion of some function is called an *asymptotic series*.

**0.331** Properties of asymptotic series

1. The operations of addition, subtraction, multiplication, and raising to a power can be performed on asymptotic series just as on absolutely convergent series. The series obtained as a result of these operations will also be asymptotic.

2. One asymptotic series can be divided by another, provided that the first term $A_0$ of the divisor is not equal to zero. The series obtained as a result of division will also be asymptotic. FI II 823-825

3. An asymptotic series can be integrated termwise, and the resultant series will also be asymptotic. In contrast, differentiation of an asymptotic series is, in general, not permissible. FI II 824

4. A single asymptotic expansion can represent different functions. On the other hand, a given function can be expanded in an asymptotic series in only one manner.

## 0.4 Certain Formulas from Differential Calculus

### 0.41 Differentiation of a definite integral with respect to a parameter

**0.410** $$\frac{d}{da} \int_{\psi(a)}^{\varphi(a)} f(x, a) \, dx = f(\varphi(a), a) \frac{d\varphi(a)}{da} - f(\psi(a), a) \frac{d\psi(a)}{da} + \int_{\psi(a)}^{\varphi(a)} \frac{d}{da} f(x, a) \, dx$$ FI II 680

**0.411** In particular,

1. $$\frac{d}{da} \int_{b}^{a} f(x) \, dx = f(a)$$

2. $$\frac{d}{db} \int_{b}^{a} f(x) \, dx = -f(b)$$
