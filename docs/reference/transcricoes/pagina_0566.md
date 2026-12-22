# Trigonometric and hyperbolic functions and powers
**517** ... **4.113**

**4.113**

1. $$\begin{aligned}
\int_0^\infty \frac{\sin ax}{\sinh \pi x} \cdot \frac{dx}{x^2+\beta^2} &= -\frac{1}{2\beta^2} - \frac{\pi e^{-a\beta}}{\beta \sin \pi \beta} \\
&\quad + \frac{1}{2\beta^2}\left[ {}_2F_1\left(1,-\beta;1-\beta;-e^{-a}\right) + {}_2F_1\left(1,\beta;1+\beta:-e^{-a}\right)\right] \\
&= \frac{1}{2\beta^2} - \frac{\pi e^{-a\beta}}{2\beta \sin \pi \beta} - \sum_{k=1}^{\infty} \frac{(-1)^k e^{-ak}}{k^2-\beta^2}
\end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad \beta \neq 0,1,2,\ldots, \quad a>0]$$ ET I 90(18)

2. $$\begin{aligned}
\int_0^\infty \frac{\sin ax}{\sinh \pi x} \cdot \frac{dx}{x^2+m^2} &= \frac{(-1)^m a e^{-ma}}{2m} + \frac{1}{2m} \sum_{k=1}^{m-1} \frac{(-1)^k e^{-ka}}{m-k} + \frac{(-1)^m e^{-ma}}{2m} \ln\left(1+e^{-a}\right) \\
&\quad + \frac{1}{2m!} \frac{d^{m-1}}{dz^{m-1}} \left[ \frac{(1+z)^{m-1}}{z} \ln(1+z) \right]_{z=e^{-a}}
\end{aligned}$$
$$[a>0]$$ ET I 89(17)

3. $$\int_0^\infty \frac{\sin ax}{\sinh \pi x} \cdot \frac{dx}{1+x^2} = \frac{1}{2} \int_{-\infty}^\infty \frac{\sin ax}{\sinh \pi x} \frac{dx}{1+x^2} = -\frac{a}{2} \cosh a + \sinh a \ln\left(2 \cosh \frac{a}{2}\right)$$ GW (336)(21b)

4. $$\int_0^\infty \frac{\sin ax}{\sinh \frac{\pi}{2} x} \cdot \frac{dx}{1+x^2} = \frac{1}{2} \int_{-\infty}^\infty \frac{\sin ax}{\sinh \frac{\pi}{2} x} \cdot \frac{dx}{1+x^2} = \frac{\pi}{2} \sinh a - \cosh a \arctan(\sinh a)$$ GW (336)(21a)

5. $$\int_0^\infty \frac{\sin ax}{\sinh \frac{\pi}{4} x} \cdot \frac{dx}{1+x^2} = -\frac{\pi}{\sqrt{2}} e^{-a} + \frac{\sinh a}{\sqrt{2}} \ln \frac{2 \cosh a + \sqrt{2}}{2 \cosh a - \sqrt{2}} + \sqrt{2} \cosh a \arctan \frac{\sqrt{2}}{2 \sinh a}$$
$$[a>0]$$ LI (389)(1)

6. $$\int_0^\infty \frac{\sin ax}{\cosh \frac{\pi}{4} x} \cdot \frac{x \, dx}{1+x^2} = \frac{\pi}{\sqrt{2}} e^{-a} + \frac{\sinh a}{\sqrt{2}} \ln \frac{2 \cosh a + \sqrt{2}}{2 \cosh a - \sqrt{2}} - \sqrt{2} \cosh a \arctan\left(\frac{1}{\sqrt{2} \sinh a}\right)$$
$$[a>0]$$ BI (388)(1)

7. $$\int_0^\infty \frac{\cos ax}{\sinh \pi x} \cdot \frac{x \, dx}{1+x^2} = -\frac{1}{2} + \frac{a}{2} e^{-a} + \cosh a \ln\left(1+e^{-a}\right)$$
$$[a>0]$$ BI (389)(14), ET I 32(24)

8. $$\int_0^\infty \frac{\cos ax}{\sinh \frac{\pi}{2} x} \cdot \frac{x \, dx}{1+x^2} = 2 \sinh a \arctan\left(e^{-a}\right) + \frac{\pi}{2} e^{-a} - 1$$
$$[a>0]$$ BI (389)(11)

9.$^{11}$ $$\int_0^\infty \frac{\cos ax}{\cosh \pi x} \cdot \frac{dx}{x^2+\beta^2} = \frac{\pi e^{-a\beta}}{2\beta \cos(\beta\pi)} - \sum_{k=0}^\infty \frac{(-1)^k e^{-(k+1/2)a}}{\left(k+\frac{1}{2}\right)^2 - \beta^2}$$
$$[\operatorname{Re} \beta > 0, \quad a>0]$$ ET I 32(26)

10.$^{11}$ $$\int_0^\infty \frac{\cos ax}{\cosh \pi x} \cdot \frac{dx}{x^2+\left(m+\frac{1}{2}\right)^2} = \frac{(-1)^m e^{-a\beta} \left(a\beta+\frac{1}{2}\right)}{2\beta^2} - \sum_{k=0}^\infty \frac{(-1)^k e^{-(k+1/2)a}}{\left(k+\frac{1}{2}\right)^2 - \beta^2}$$
$$[\operatorname{Re} \beta > 0, \quad a>0]$$ ET I 32(25)
