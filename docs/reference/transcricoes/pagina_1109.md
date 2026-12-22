# General Algebraic Inequalities
**1060** ... **11.116**

**11.116** *Arithmetic-geometric inequality.* Let $a_1, a_2, \dots, a_n$ be any set of positive numbers, with arithmetic mean

$$ A_n = \left( \frac{a_1 + a_2 + \cdots + a_n}{n} \right) $$

and geometric mean

$$ G_n = (a_1 a_2 \dots a_n)^{1/n} ; $$

then $A_n \ge G_n$ or, equivalently,

$$ \left( \frac{a_1 + a_2 + \cdots + a_n}{n} \right) \ge (a_1 a_2 \dots a_n)^{1/n} . $$

The equality holds only in the event that all of the numbers $a_i$ are equal. BB 4

**11.117** *Carleman's inequality.* If $a_1, a_2, \dots, a_n$ is any finite set of non-negative numbers, then

$$ \sum_{r=1}^{n} (a_1 a_2 \dots a_r)^{1/r} \le e (a_1 + a_2 + \cdots + a_n), $$

where $e$ is the best possible constant in this inequality. The inequality is strict except for the trivial case when $a_r = 0$ for $r = 1, 2, \dots, n$. MT 131

**11.118** *An inequality involving absolute values.* Let $a_1, a_2, \dots, a_n$ and $b_1, b_2, \dots, b_n$ be two arbitrary sets of real numbers; then

$$ \sum_{i,j=1}^{n} \{ |a_i - b_j|^p + |b_i - a_j|^p - |a_i - a_j|^p - |b_i - b_j|^p \} \ge 0, \quad 0 < p \le 2. $$

**11.21 Algebraic inequalities involving complex numbers**

If $\alpha, \beta$ are any two real numbers, the complex number $z = \alpha + i\beta$ with real part $\alpha$ and imaginary part $\beta$ has for its modulus $|z|$ the nonnegative number

$$ |z| = \sqrt{\alpha^2 + \beta^2}, $$

and for its argument (amplitude) $\arg z$ the angle $\arg z = \theta$ such that

$$ \cos \theta = \frac{\alpha}{|z|} \quad \text{and} \quad \sin \theta = \frac{\beta}{|z|}, $$

where $-\pi < \theta \le \pi$. The complex number $\bar{z} = \alpha - i\beta$ is said to be the **complex conjugate** of $z = \alpha + i\beta$.

If $z = r e^{i\theta} = r (\cos \theta + i \sin \theta)$,

then

$$ z^n = r^n e^{in\theta} = r^n (\cos n\theta + i \sin n\theta), $$

and, setting $r = 1$, we have **de Moivre's theorem**

$$ (\cos \theta + i \sin \theta)^n = \cos n\theta + i \sin n\theta. $$

It follows directly that, if $z = e^{i\theta}$, then

$$ \cos \theta = \frac{1}{2} \left( z + \frac{1}{z} \right), \quad \sin \alpha = -\frac{i}{2} \left( z - \frac{1}{z} \right), $$

and

$$ \cos r\theta = \frac{1}{2} \left( z^r + \frac{1}{z^r} \right), \quad \sin r\theta = -\frac{i}{2} \left( z^r - \frac{1}{z^r} \right). $$

If $w = z^{p/q}$ with $p, q$ integral, and $z = r e^{i\theta}$, then the $q$ roots of $w_0, w_1, \dots, w_{q-1}$ of $z$ are
