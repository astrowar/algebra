# Mathieu Functions
**950** ... **8.592**

3. $$ (n-1) O_{n+1}(z) + (n+1) O_{n-1}(z) - 2z^{-1} (n^2 - 1) O_n(z) = 2n z^{-1} \left( \sin n \frac{\pi}{2} \right)^2 $$
$$ [n \ge 1] $$
EH II 33(11), WA 301(1)

4. $$ n z O_{n-2}(z) - (n^2 - 1) O_n(z) = (n-1) z O_n'(z) + n \left( \sin n \frac{\pi}{2} \right)^2 $$
EH II 33(12), WA 303(4)

5. $$ n z O_{n+1}(z) - (n^2 - 1) O_n(z) = -(n+1) z O_n'(z) + n \left( \sin n \frac{\pi}{2} \right)^2 $$
EH II 33(13), WA 303(5)a

**8.592** The generating function:
$$ \frac{1}{z - \xi} = J_0(\xi) z^{-1} + 2 \sum_{n=1}^{\infty} J_n(\xi) O_n(z) \qquad [|\xi| < |z|] $$
EH II 32(1), WA 298(1)

**8.593** The integral representation:
$$ O_n(z) = \int_0^{\infty} \frac{ \left[ u + \sqrt{u^2 + z^2} \right]^n + \left[ u - \sqrt{u^2 + z^2} \right]^n }{ 2 z^{n+1} } e^{-u} \, du $$
See also **3.547** 6, 8, **3.549** 1, 2.
EH II 32(3), WA 305(1)

**8.594** The inequality
$$ |O_n(z)| \le 2^{n-1} n! |z|^{-n-1} e^{\frac{1}{4}|z|^2} \qquad [n > 1] $$
EH II 33(8), WA 300(8)

**8.595** Neumann's polynomial $O_n(z)$ satisfies the differential equation
$$ z^2 \frac{d^2 y}{dz^2} + 3z \frac{dy}{dz} + (z^2 + 1 - n^2) y = z \left( \cos n \frac{\pi}{2} \right)^2 + n \left( \sin n \frac{\pi}{2} \right)^2 $$
EH II 33(14), WA 303(1)

**8.596** Schläfli's polynomials $S_n(z)$. These are the functions that satisfy the formulas

1. $$ S_0(z) = 0 $$
EH II 34(18), WA 312(2)

2. $$ S_n(z) = \frac{1}{n} \left[ 2 z O_n(z) - 2 \left( \cos n \frac{\pi}{2} \right)^2 \right] \qquad [n \ge 1] $$
EH II 34(19), WA 312(3)
$$ = \sum_{m=0}^{\lfloor \frac{n}{2} \rfloor} \frac{(n - m - 1)!}{m!} \left( \frac{z}{2} \right)^{2m-n} \qquad [n \ge 1] $$
EH II 34(18)

3. $$ S_{-n}(z) = (-1)^{n+1} S_n(z) $$
WA 313(6)

**8.597** Functional relations:

1. $$ S_{n-1}(z) + S_{n+1}(z) = 4 O_n(z) $$
WA 313(7)

Other functional relations may be obtained from **8.591** by replacing $O_n(z)$ with the expression for $S_n(z)$ given by **8.596** 2.

## 8.6 Mathieu Functions

## 8.60 Mathieu's equation

$$ \frac{d^2 y}{dz^2} + (a - 2k^2 \cos 2z) y = 0, \qquad k^2 = q $$
MA
