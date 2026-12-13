# Quadratic trinomials and binomials
**81** ... **2.177**

2. $$\int \frac{dx}{xR^2} = \frac{1}{2a^2}\ln\frac{x^2}{R} + \frac{1}{2aR}\left\{1 - \frac{b(b+2cx)}{\Delta}\right\} - \frac{b}{2a^2}\left(1 + \frac{2ac}{\Delta}\right)\int \frac{dx}{R}$$

(see **2.172**)

3. $$\int \frac{dx}{xR^3} = \frac{1}{4aR^2} + \frac{1}{2a^2R} + \frac{1}{2a^3}\ln\frac{x^2}{R} - \frac{b}{2a}\int \frac{dx}{R^3} - \frac{b}{2a^2}\int \frac{dx}{R^2} - \frac{b}{2a^3}\int \frac{dx}{R}$$

(see **2.172**, **2.173**)

4. $$\int \frac{dx}{x^2R} = -\frac{b}{2a^2}\ln\frac{x^2}{R} - \frac{1}{ax} + \frac{b^2-2ac}{2a^2}\int \frac{dx}{R}$$ (see **2.172**)

5. $$\int \frac{dx}{x^2R^2} = -\frac{b}{a^3}\ln\frac{x^2}{R} - \frac{a+bx}{a^2xR} + \frac{(b^2-3ac)(b+2cx)}{a^2\Delta R} - \frac{1}{\Delta}\left(\frac{b^4}{a^3} - \frac{6b^2c}{a^2} + \frac{6c^2}{a}\right)\int \frac{dx}{R}$$

(see **2.172**)

6. $$\int \frac{dx}{x^2R^3} = -\frac{1}{axR^2} - \frac{3b}{a}\int \frac{dx}{xR^3} - \frac{5c}{a}\int \frac{dx}{R^3}$$ (see **2.173** and **2.177** 3)

7. $$\int \frac{dx}{x^3R} = -\frac{ac-b^2}{2a^3}\ln\frac{x^2}{R} + \frac{b}{a^2x} - \frac{1}{2ax^2} + \frac{b(3ac-b^2)}{2a^3}\int \frac{dx}{R}$$

(see **2.172**)

8. $$\int \frac{dx}{x^3R^2} = \left(-\frac{1}{2ax^2} + \frac{3b}{2a^2x}\right)\frac{1}{R} + \left(\frac{3b^2}{a^2} - \frac{2c}{a}\right)\int \frac{dx}{xR^2} + \frac{9bc}{2a^2}\int \frac{dx}{R^2}$$

(see **2.173** 1 and **2.177** 2)

9. $$\int \frac{dx}{x^3R^3} = \left(\frac{-1}{2ax^2} + \frac{2b}{a^2x}\right)\frac{1}{R^2} + \left(\frac{6b^2}{a^2} - \frac{3c}{a}\right)\int \frac{dx}{xR^3} + \frac{10bc}{a^2}\int \frac{dx}{R^3}$$

(see **2.173** 2 and **2.177** 3)

**2.18 Forms containing the quadratic trinomial $a+bx+cx^2$ and the binomial $\alpha+\beta x$**

**Notation:** $R = a+bx+cx^2$; $\quad z = \alpha+\beta x$; $\quad A = a\beta^2 - \alpha b\beta + c\alpha^2$;

$B = b\beta - 2c\alpha$; $\quad \Delta = 4ac - b^2$

1. $$\int z^m R^n\, dx = \frac{\beta z^{m-1}R^{n+1}}{(m+2n+1)c} - \frac{(m+n)B}{(m+2n+1)c}\int z^{m-1}R^n\, dx - \frac{(m-1)A}{(m+2n+1)c}\int z^{m-2}R^n\, dx$$

2. $$\begin{aligned} \int \frac{R^n\, dx}{z^m} &= -\frac{1}{(m-2n-1)\beta}\frac{R^n}{z^{m-1}} - \frac{2nA}{(m-2n-1)\beta^2}\int \frac{R^{n-1}\, dx}{z^m} \\ &\quad - \frac{nB}{(m-2n-1)\beta^2}\int \frac{R^{n-1}\, dx}{z^{m-1}}; \quad \text{LA 184 (4)a} \\ &= \frac{-\beta}{(m-1)A}\frac{R^{n+1}}{z^{m-1}} - \frac{(m-n-2)B}{(m-1)A}\int \frac{R^n\, dx}{z^{m-1}} - \frac{(m-2n-3)c}{(m-1)A}\int \frac{R^n\, dx}{z^{m-2}} \quad \text{LA 148 (5)} \\ &= -\frac{1}{(m-1)\beta}\frac{R^n}{z^{m-1}} + \frac{nB}{(m-1)\beta^2}\int \frac{R^{n-1}\, dx}{z^{m-1}} + \frac{2nc}{(m-1)\beta^2}\int \frac{R^{n-1}\, dx}{z^{m-2}} \quad \text{LA 418 (6)} \end{aligned}$$
