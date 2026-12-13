# Forms containing $a + bx + cx^2$ and powers of $x$
**79** ... **2.172**

1. $$\int \frac{dx}{R_2}$$
$$= \frac{c}{h} \left\{ \int \frac{dx}{cx^2 + f} - \int \frac{dx}{cx^2 + g} \right\} \quad [h^2 > 0] \quad \text{LA 146 (5)}$$
$$= \frac{1}{4cq^3 \sin \alpha} \left\{ \sin \frac{\alpha}{2} \ln \frac{x^2 + 2qx \cos \frac{\alpha}{2} + q^2}{x^2 - 2qx \cos \frac{\alpha}{2} + q^2} + 2 \cos \frac{\alpha}{2} \arctan \frac{x^2 - q^2}{2qx \sin \frac{\alpha}{2}} \right\} \quad [h^2 < 0] \quad \text{LA 146 (8)a}$$

2. $$\int \frac{x \, dx}{R_2} = \frac{1}{2h} \ln \frac{cx^2 + f}{cx^2 + g} \quad [h^2 > 0] \quad \text{LA 146 (6)}$$
$$= \frac{1}{2cq^2 \sin \alpha} \arctan \frac{x^2 - q^2 \cos \alpha}{q^2 \sin \alpha} \quad [h^2 < 0] \quad \text{LA 146 (9)a}$$

3. $$\int \frac{x^2 \, dx}{R_2} = \frac{g}{h} \int \frac{dx}{cx^2 + g} - \frac{f}{h} \int \frac{dx}{cx^2 + f} \quad [h^2 > 0] \quad \text{LA 146 (7)}$$

4. $$\int \frac{dx}{R_2^2} = \frac{bcx^3 + (b^2 - 2ac)x}{lR_2} + \frac{b^2 - 6ac}{l} \int \frac{dx}{R_2} + \frac{bc}{l} \int \frac{x^2 \, dx}{R_2}$$

5. $$\int \frac{dx}{R_2^n} = \frac{bcx^3 + (b^2 - 2ac)x}{lR_{n-1}^2} + \frac{(4n - 7)bc}{l} \int \frac{x^2 \, dx}{R_2^{n-1}} + \frac{2(n - 1)h^2 + 2ac - b^2}{l} \int \frac{dx}{R_2^{n-1}}$$
$$[n > 1] \quad \text{LA 146}$$

6.$^{9}$ $$\int \frac{dx}{x^m R_2^n} = -\frac{1}{(m - 1)a x^{m-1} R_2^{n-1}} - \frac{(m + 2n - 3)b}{(m - 1)a} \int \frac{dx}{x^{m-2} R_2^n} - \frac{(m + 4n - 5)bc}{(m - 1)a} \int \frac{dx}{x^{m-4} R_2^n}$$
$$\text{LA 147 (12)a}$$

**2.17 Forms containing the quadratic trinomial $a + bx + cx^2$ and powers of $x$**

Notation: $R = a + bx + cx^2$; $\Delta = 4ac - b^2$

**2.171**

1. $$\int x^{m+1} R^n \, dx = \frac{x^m R^{n+1}}{c(m + 2n + 2)} - \frac{am}{c(m + 2n + 2)} \int x^{m-1} R^n \, dx - \frac{b(m + n + 1)}{c(m + 2n + 2)} \int x^m R^n \, dx$$
$$\text{TI (97)}$$

2. $$\int \frac{R^n \, dx}{x^{m+1}} = -\frac{R^{n+1}}{amx^m} + \frac{b(n - m + 1)}{am} \int \frac{R^n \, dx}{x^m} + \frac{c(2n - m + 2)}{am} \int \frac{R^n \, dx}{x^{m-1}} \quad \text{LA 142(3), TI (96)a}$$

3. $$\int \frac{dx}{R^{n+1}} = \frac{b + 2cx}{n\Delta R^n} + \frac{(4n - 2)c}{n\Delta} \int \frac{dx}{R^n} \quad \text{TI (94)a}$$

4. $$\int \frac{dx}{R^{n+1}} = \frac{(2cx + b)}{2n + 1} \sum_{k=0}^{n-1} \frac{2^k (2n + 1)(2n - 1)(2n - 3) \ldots (2n - 2k + 1)c^k}{n(n - 1) \cdots (n - k)\Delta^{k+1} R^{n-k}} + 2^n \frac{(2n - 1)!!\, c^n}{n! \, \Delta^n} \int \frac{dx}{R}$$
$$\text{TI (96)a}$$

**2.172**$^{11}$ $$\int \frac{dx}{R} = \frac{1}{\sqrt{-\Delta}} \ln \frac{\sqrt{-\Delta} - (b + 2cx)}{(b + 2cx) + \sqrt{-\Delta}} = \frac{-2}{\sqrt{-\Delta}} \operatorname{arctanh} \frac{b + 2cx}{\sqrt{-\Delta}} \quad \text{for } [\Delta < 0]$$
$$= \frac{-2}{b + 2cx} \quad \text{for } [\Delta = 0, \ b \text{ and } c \text{ non-zero}]$$
$$= \frac{2}{\sqrt{\Delta}} \arctan \frac{b + 2cx}{\sqrt{\Delta}} \quad \text{for } [\Delta > 0]$$
