# Powers of trigonometric functions
**151** ... **2.510**

8. $$\int e^{ax} \sinh ax \frac{dx}{x^2} = -\frac{1}{2x}\left(e^{2ax} - 1\right) + a \operatorname{Ei}(2ax)$$

9. $$\int e^{-ax} \sinh ax \frac{dx}{x^2} = -\frac{1}{2x}\left(1 - e^{-2ax}\right) + a \operatorname{Ei}(-2ax)$$

10. $$\int e^{ax} \cosh ax \frac{dx}{x^2} = -\frac{1}{2x}\left(e^{2ax} + 1\right) + a \operatorname{Ei}(2ax)$$

MZ 276, 278

## 2.5–2.6 Trigonometric Functions

### 2.50 Introduction

**2.501** Integrals of the form $\int R\left(\sin x, \cos x\right) dx$ can always be reduced to integrals of rational functions by means of the substitution $t = \tan \frac{x}{2}$.

**2.502** If $R\left(\sin x, \cos x\right)$ satisfies the relation

$$R\left(\sin x, \cos x\right) = -R\left(-\sin x, \cos x\right),$$

it is convenient to make the substitution $t = \cos x$.

**2.503** If this function satisfies the relation

$$R\left(\sin x, \cos x\right) = -R\left(\sin x, -\cos x\right),$$

it is convenient to make the substitution $t = \sin x$.

**2.504** If this function satisfies the relation

$$R\left(\sin x, \cos x\right) = R\left(-\sin x, -\cos x\right),$$

it is convenient to make the substitution $t = \tan x$.

## 2.51–2.52 Powers of trigonometric functions

**2.510** $$\begin{aligned}\int \sin^p x \cos^q x \, dx =& -\frac{\sin^{p-1} x \cos^{q+1} x}{q+1} + \frac{p-1}{q+1} \int \sin^{p-2} x \cos^{q+2} x \, dx \\=& -\frac{\sin^{p-1} x \cos^{q+1} x}{p+q} + \frac{p-1}{p+q} \int \sin^{p-2} x \cos^q x \, dx \\=& \frac{\sin^{p+1} x \cos^{q+1} x}{p+1} + \frac{p+q+2}{p+1} \int \sin^{p+2} x \cos^q x \, dx \\=& \frac{\sin^{p+1} x \cos^{q-1} x}{p+1} + \frac{q-1}{p+1} \int \sin^{p+2} x \cos^{q-2} x \, dx \\=& \frac{\sin^{p+1} x \cos^{q-1} x}{p+q} + \frac{q-1}{p+q} \int \sin^p x \cos^{q-2} x \, dx \\=& -\frac{\sin^{p+1} x \cos^{q+1} x}{q+1} + \frac{p+q+2}{q+1} \int \sin^p x \cos^{q+2} x \, dx \\=& \frac{\sin^{p-1} x \cos^{q-1} x}{p+q} \left\{\sin^2 x - \frac{q-1}{p+q-2}\right\} \\&+ \frac{(p-1)(q-1)}{(p+q)(p+q-2)} \int \sin^{p-2} x \cos^{q-2} x \, dx\end{aligned}$$

FI II 89, TI 214
