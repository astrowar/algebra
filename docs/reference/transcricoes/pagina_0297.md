# Introduction
**248** ... **3.020**

3. $$\int_p^q f(x) g(x) dx = f(p) \int_p^\xi g(x) dx + f(q) \int_\xi^q g(x) dx \quad [p \le \xi \le q],$$

or

4. $$\int_p^q f(x) g(x) dx = A \int_p^\xi g(x) dx + B \int_\xi^q g(x) dx \quad [p \le \xi \le q],$$

where $A$ and $B$ are any two numbers satisfying the conditions

$$
\begin{aligned}
A \ge f(p+0) \quad \text{and} \quad B \le f(q-0) \quad & \text{[if $f$ decreases]}, \\
A \le f(p+0) \quad \text{and} \quad B \ge f(q-0) \quad & \text{[if $f$ increases]}.
\end{aligned}
$$

In particular,

5. $$\int_p^q f(x) g(x) dx = f(p+0) \int_p^\xi g(x) dx + f(q-0) \int_\xi^q g(x) dx$$ FI II 138

**3.02 Change of variable in a definite integral**

**3.020** $$\int_\alpha^\beta f(x) dx = \int_\varphi^\psi f[g(t)] g'(t) dt; \quad x = g(t).$$

This formula is valid under the following conditions:

1. $f(x)$ is continuous on some interval $A \le x \le B$ containing the original limits of integration $\alpha$ and $\beta$.

2. The equalities $\alpha = g(\varphi)$ and $\beta = g(\psi)$ hold.

3. $g(t)$ and its derivative $g'(t)$ are continuous on the interval $\varphi \le t \le \psi$.

4. As $t$ varies from $\varphi$ to $\psi$, the function $g(t)$ always varies in the same direction from $g(\varphi) = \alpha$ to $g(\psi) = \beta$.*

**3.021** The integral $\int_\alpha^\beta f(x) dx$ can be transformed into another integral with given limits $\varphi$ and $\psi$ by means of the linear substitution

$$x = \frac{\beta - \alpha}{\psi - \varphi} t + \frac{\alpha \psi - \beta \varphi}{\psi - \varphi} :$$

1. $$\int_\alpha^\beta f(x) dx = \frac{\beta - \alpha}{\psi - \varphi} \int_\varphi^\psi f \left( \frac{\beta - \alpha}{\psi - \varphi} t + \frac{\alpha \psi - \beta \varphi}{\psi - \varphi} \right) dt$$

In particular, for $\varphi = 0$ and $\psi = 1$,

*If this last condition is not satisfied, the interval $\varphi \le t \le \psi$ should be partitioned into subintervals throughout each of which the condition is satisfied:

$$\int_\alpha^\beta f(x) dx = \int_\varphi^{\psi_1} f[g(t)] g'(t) dt + \int_{\varphi_1}^{\psi_2} f[g(t)] g'(t) dt + \cdots + \int_{\varphi_{n-1}}^\psi f[g(t)] g'(t) dt.$$
