# Powers and trigonometric functions
**461** ... **3.824**

3.$^7$
$$\int_0^\infty \sin^{2m} x\, \frac{dx}{a^2+x^2} = \frac{(-1)^m}{2^{2m+1}} \cdot \frac{\pi}{2} \left\{ 2^{2m} \sinh^{2m} a - 2 \sum_{k=0}^m (-1)^k \binom{2m}{k} \sinh[2(m-k)a] \right\}$$
$$[a > 0] \qquad \text{BI (160)(12)}$$

4.$^7$
$$\begin{aligned} \int_0^\infty \sin^{2m+1} x\, \frac{dx}{a^2+x^2} = \frac{(-1)^{m-1}}{2^{2m+2} a} \Bigg\{ & e^{(2m+1)a} \sum_{k=0}^{2m+1} (-1)^k \binom{2m+1}{k} e^{-2ka} \operatorname{Ei}[(2k-2m-1)a] \\ &+ \left. e^{-(2m+1)a} \sum_{k=0}^{2m+1} (-1)^{k-1} \binom{2m+1}{k} e^{2ka} \operatorname{Ei}[(2m+1-2k)a] \right\} \end{aligned}$$
$$[a > 0] \qquad \text{BI (160)(14)}$$

5.$^7$
$$\int_0^\infty \sin^{2m+1} x\, \frac{x\, dx}{a^2+x^2} = \frac{\pi}{2^{2m+1}} e^{-(2m+1)a} \sum_{k=0}^m (-1)^{m+k} \binom{2m+1}{k} e^{2ka}$$
$$\left[ |\arg a| < \frac{\pi}{2} \right], \quad m = 0, 1, 2, \ldots$$

6.$^7$
$$\int_0^\infty \cos^{2m} x\, \frac{dx}{a^2+x^2} = \frac{\pi}{2^{2m+1} a} \binom{2m}{m} + \frac{\pi}{2^{2m}} \sum_{k=1}^m \binom{2m}{m+k} e^{-2ka}$$
$$[a > 0] \qquad \text{BI (160)(16)}$$

7.
$$\int_0^\infty \cos^{2m+1} x\, \frac{dx}{a^2+x^2} = \frac{\pi}{2^{2m+1} a} \sum_{k=1}^m \binom{2m+1}{m+k+1} e^{-(2k+1)a}$$
$$[a > 0] \qquad \text{BI (160)(17)}$$

8.
$$\begin{aligned} \int_0^\infty \cos^{2m+1} x\, \frac{x\, dx}{a^2+x^2} = & -\frac{e^{-(2m+1)a}}{2^{2m+2}} \sum_{k=0}^{2m+1} \binom{2m+1}{k} e^{2ka} \operatorname{Ei}[(2m-2k+1)a] \\ &-\frac{e^{(2m+1)a}}{2^{2m+2}} \sum_{k=0}^{2m+1} \binom{2m+1}{k} e^{-2ka} \operatorname{Ei}[(2k-2m-1)a] \end{aligned}$$
$$\text{BI (160)(18)}$$

9.
$$\int_0^\infty \frac{\cos^2 ax}{b^2-x^2}\, dx = \frac{\pi}{4b} \sin 2ab \qquad [a > 0, \quad b > 0] \qquad \text{BI (161)(10)}$$

10.
$$\begin{aligned} \int_0^\infty \frac{\sin^2 ax \cos^2 bx}{\beta^2+x^2}\, dx = \frac{\pi}{8\beta} \Bigg[ & 1 - \frac{1}{2} e^{-2(a+b)\beta} + e^{-2b\beta} - \frac{1}{2} e^{2(b-a)\beta} - e^{-2a\beta} \Bigg] \qquad [a > b] \\ = \frac{\pi}{16\beta} \Bigg[ & 1 - e^{-4a\beta} \Bigg] \qquad [a = b] \\ = \frac{\pi}{8\beta} \Bigg[ & 1 - \frac{1}{2} e^{-2(a+b)\beta} + e^{-2b\beta} - \frac{1}{2} e^{2(a-b)\beta} - e^{-2a\beta} \Bigg] \qquad [a < b] \end{aligned}$$
$$[a > 0, \quad b > 0], \qquad (\text{cf. } \mathbf{3.824}\ 1 \text{ and } 3) \qquad \text{BI (162)(6)}$$
