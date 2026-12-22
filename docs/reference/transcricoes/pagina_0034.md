# Use of the Tables
**xxxiii** ...

The Euler numbers $E_n$ are defined by setting
$$E_n = 2^n\, E_n\left(\frac{1}{2}\right) \quad \text{for } n = 0, 1, \ldots$$
The $E_n$ are all integral, and $E_0 = 1$, $E_2 = -1$, $E_4 = 5$, $E_6 = -61$, ....

An alternative definition of Bernoulli numbers, which we shall denote by the symbol $B_n^*$, uses the same generating function but identifies the $B_n^*$ differently in the following manner:
$$\frac{t}{e^t - 1} = 1 - \frac{1}{2}t + B_1^* \frac{t^2}{2!} - B_2^* \frac{t^4}{4!} + \ldots.$$
This definition then gives rise to the alternative set of Bernoulli numbers
$$\begin{aligned} B_1^* = 1/6, \quad B_2^* = 1/30, \quad B_3^* = 1/42, \quad B_4^* = 1/30, \quad B_5^* = 5/66, \\ B_6^* = 691/2730, \quad B_7^* = 7/6, \quad B_8^* = 3617/510, \quad \ldots. \end{aligned}$$

These differences in notation must also be taken into account when using the following relationships that exist between the Bernoulli and Euler polynomials:
$$B_n(x) = \frac{1}{2^n} \sum_{k=0}^{n} \binom{n}{k} B_{n-k}\, E_k(2x) \quad n = 0, 1, \ldots$$
$$E_{n-1}(x) = \frac{2^n}{n} \left\{ B_n\left(\frac{x+1}{2}\right) - B_n\left(\frac{x}{2}\right) \right\}$$
or
$$E_{n-1}(x) = \frac{2}{n} \left\{ B_n(x) - 2^n B_n\left(\frac{x}{2}\right) \right\} \quad n = 1, 2, \ldots$$
and
$$E_{n-2}(x) = 2 \binom{n}{2}^{-1} \sum_{k=0}^{n-2} \binom{n}{k} \left(2^{n-k} - 1\right) B_{n-k}\, B_n(x) \quad n = 2, 3, \ldots$$

There are also alternative definitions of the Euler polynomial of order $n$, and it should be noted that some authors, using a modification of the third expression above, call
$$\left(\frac{2}{n+1}\right) \left\{ B_n(x) - 2^n B_n\left(\frac{x}{2}\right) \right\}$$
the Euler polynomial of order $n$.

**Elliptic Functions and Elliptic Integrals**

The following notations are often used in connection with the inverse elliptic functions $\operatorname{sn} u$, $\operatorname{cn} u$, and $\operatorname{dn} u$:
$$\begin{aligned} \operatorname{ns} u &= \frac{1}{\operatorname{sn} u} & \operatorname{nc} u &= \frac{1}{\operatorname{cn} u} & \operatorname{nd} u &= \frac{1}{\operatorname{dn} u} \\ \operatorname{sc} u &= \frac{\operatorname{sn} u}{\operatorname{cn} u} & \operatorname{cs} u &= \frac{\operatorname{cn} u}{\operatorname{sn} u} & \operatorname{ds} u &= \frac{\operatorname{dn} u}{\operatorname{sn} u} \\ \operatorname{sd} u &= \frac{\operatorname{sn} u}{\operatorname{dn} u} & \operatorname{cd} u &= \frac{\operatorname{cn} u}{\operatorname{dn} u} & \operatorname{dc} u &= \frac{\operatorname{dn} u}{\operatorname{cn} u} \end{aligned}$$
