# Trigonometric Functions
**216** ... **2.634**

4. $$\int x^{2n+1} \sin x \, dx = (2n+1)! \left\{ \sum_{k=0}^{n} (-1)^{k+1} \frac{x^{2n-2k+1}}{(2n-2k+1)!} \cos x + \sum_{k=0}^{n} (-1)^{k} \frac{x^{2n-2k}}{(2n-2k)!} \sin x \right\}$$

5. $$\int x^{2n} \cos x \, dx = (2n)! \left\{ \sum_{k=0}^{n} (-1)^{k} \frac{x^{2n-2k}}{(2n-2k)!} \sin x + \sum_{k=0}^{n-1} (-1)^{k} \frac{x^{2n-2k-1}}{(2n-2k-1)!} \cos x \right\}$$

6. $$\int x^{2n+1} \cos x \, dx = (2n+1)! \left\{ \sum_{k=0}^{n} (-1)^{k} \frac{x^{2n-2k+1}}{(2n-2k+1)!} \sin x + \sum_{k=0}^{n} \frac{x^{2n-2k}}{(2n-2k)!} \cos x \right\}$$

**2.634**

1. $$\int P_n(x) \sin mx \, dx = -\frac{\cos mx}{m} \sum_{k=0}^{\lfloor n/2 \rfloor} (-1)^{k} \frac{P_n^{(2k)}(x)}{m^{2k}} + \frac{\sin mx}{m} \sum_{k=1}^{\lfloor (n+1)/2 \rfloor} (-1)^{k-1} \frac{P_n^{(2k-1)}(x)}{m^{2k-1}}$$

2. $$\int P_n(x) \cos mx \, dx = \frac{\sin mx}{m} \sum_{k=0}^{\lfloor n/2 \rfloor} (-1)^{k} \frac{P_n^{(2k)}(x)}{m^{2k}} + \frac{\cos mx}{m} \sum_{k=1}^{\lfloor (n+1)/2 \rfloor} (-1)^{k-1} \frac{P_n^{(2k-1)}(x)}{m^{2k-1}}$$

In formulas **2.634**, $P_n(x)$ is any $n^{\text{th}}$-degree polynomial, and $P_n^{(k)}(x)$ is its $k^{\text{th}}$ derivative with respect to $x$.

**2.635** **Notation:** $z_1 = a + bx$.

1. $$\int z_1 \sin kx \, dx = -\frac{1}{k} z_1 \cos kx + \frac{b}{k^2} \sin kx$$

2. $$\int z_1 \cos kx \, dx = \frac{1}{k} z_1 \sin kx + \frac{b}{k^2} \cos kx$$

3. $$\int z_1^2 \sin kx \, dx = \frac{1}{k} \left( \frac{2b^2}{k^2} - z_1^2 \right) \cos kx + \frac{2b z_1}{k^2} \sin kx$$

4. $$\int z_1^2 \cos kx \, dx = \frac{1}{k} \left( z_1^2 - \frac{2b^2}{k^2} \right) \sin kx + \frac{2b z_1}{k^2} \cos kx$$

5. $$\int z_1^3 \sin kx \, dx = \frac{z_1}{k} \left( \frac{6b^2}{k^2} - z_1^2 \right) \cos kx + \frac{3b}{k^2} \left( z_1^2 - \frac{2b^2}{k^2} \right) \sin kx$$

6. $$\int z_1^3 \cos kx \, dx = \frac{z_1}{k} \left( z_1^2 - \frac{6b^2}{k^2} \right) \sin kx + \frac{3b}{k^2} \left( z_1^2 - \frac{2b^2}{k^2} \right) \cos kx$$

7. $$\int z_1^4 \sin kx \, dx = -\frac{1}{k} \left( z_1^4 - \frac{12b^2}{k^2} z_1^2 + \frac{24b^4}{k^4} \right) \cos kx + \frac{4b z_1}{k^2} \left( z_1^2 - \frac{6b^2}{k^2} \right) \sin kx$$

8. $$\int z_1^4 \cos kx \, dx = \frac{1}{k} \left( z_1^4 - \frac{12b^2}{k^2} z_1^2 + \frac{24b^4}{k^4} \right) \sin kx + \frac{4b z_1}{k^2} \left( z_1^2 - \frac{6b^2}{k^2} \right) \cos kx$$

9. $$\int z_1^5 \sin kx \, dx = \frac{5b}{k^2} \left( z_1^4 - \frac{12b^2}{k^2} z_1^2 + \frac{24b^4}{k^4} \right) \sin kx - \frac{z_1}{k} \left( z_1^4 - \frac{20b^2}{k^2} z_1^2 + \frac{120b^4}{k^4} \right) \cos kx$$

10. $$\int z_1^5 \cos kx \, dx = \frac{5b}{k^2} \left( z_1^4 - \frac{12b^2}{k^2} z_1^2 + \frac{24b^4}{k^4} \right) \cos kx + \frac{z_1}{k} \left( z_1^4 - \frac{20b^2}{k^2} z_1^2 + \frac{120b^4}{k^4} \right) \sin kx$$
