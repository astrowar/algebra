# Trigonometric functions and exponentials
**227** ... **2.661**

## 2.66 Combinations of trigonometric functions and exponentials

**2.661**
$$\begin{aligned}
\int e^{ax} \sin^{p} x \cos^{q} x \, dx &= \frac{1}{a^{2}+(p+q)^{2}} \Big\{ e^{ax} \sin^{p} x \cos^{q-1} x \big[ a \cos x + (p+q) \sin x \big] \\
&\quad - pa \int e^{ax} \sin^{p-1} x \cos^{q-1} x \, dx + (q-1)(p+q) \int e^{ax} \sin^{p} x \cos^{q-2} x \, dx \Big\}
\end{aligned}$$

TI (523)

$$\begin{aligned}
&= \frac{1}{a^{2}+(p+q)^{2}} \Big\{ e^{ax} \sin^{p-1} x \cos^{q} x \big[ a \sin x - (p+q) \cos x \big] \\
&\quad + qa \int e^{ax} \sin^{p-1} x \cos^{q-1} x \, dx + (p-1)(p+q) \int e^{ax} \sin^{p-2} x \cos^{q} x \, dx \Big\}
\end{aligned}$$

TI (524)

$$\begin{aligned}
&= \frac{1}{a^{2}+(p+q)^{2}} \Big\{ e^{ax} \sin^{p-1} x \cos^{q-1} x \big[ a \sin x \cos x + q \sin^{2} x - p \cos^{2} x \big] \\
&\quad + q(q-1) \int e^{ax} \sin^{p} x \cos^{q-2} x \, dx + p(p-1) \int e^{ax} \sin^{p-2} x \cos^{q} x \, dx \Big\}
\end{aligned}$$

TI (525)

$$\begin{aligned}
&= \frac{1}{a^{2}+(p+q)^{2}} \Big\{ e^{ax} \sin^{p-1} x \cos^{q-1} x \left( a \sin x \cos x + q \sin^{2} x - p \cos^{2} x \right) \\
&\quad + q(q-1) \int e^{ax} \sin^{p-2} x \cos^{q-2} x \, dx \\
&\quad - (q-p)(p+q-1) \int e^{ax} \sin^{p-2} x \cos^{q} x \, dx \Big\}
\end{aligned}$$

TI (526)

$$\begin{aligned}
&= \frac{1}{a^{2}+(p+q)^{2}} \Big[ e^{ax} \sin^{p-1} x \cos^{q-1} x \left( a \sin x \cos x + q \sin^{2} x - p \cos^{2} x \right) \\
&\quad + p(p-1) \int e^{ax} \sin^{p-2} x \cos^{q-2} x \, dx \\
&\quad + (q-p)(p+q-1) \int e^{ax} \sin^{p} x \cos^{q-2} x \, dx \Big]
\end{aligned}$$

GU (334)(1a)

For $p=m$ and $q=n$ even integers, the integral $\int e^{ax} \sin^{m} x \cos^{n} x \, dx$ can be reduced by means of these formulas to the integral $\int e^{ax} \, dx$. However, when only $m$ or only $n$ is even, they can be reduced to
