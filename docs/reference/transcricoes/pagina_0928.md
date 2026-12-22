# Theta functions
**879** ... **8.192**

$$\pi i \frac{\partial^2 \vartheta_k(u \mid \tau)}{\partial u^2} + 4 \frac{\partial \vartheta_k(u \mid \tau)}{\partial \tau} = 0 \qquad [k = 1, 2, 3, 4] \quad \text{WH}$$

**8.187** We denote the partial derivatives of the theta functions with respect to $u$ by a prime and consider them as functions of the single argument $u$. Then,

1. $$\vartheta_1'(0) = \vartheta_2(0)\, \vartheta_3(0)\, \vartheta_4(0) \quad \text{WH}$$

2. $$\frac{\vartheta_1''(0)}{\vartheta_1'(0)} = \frac{\vartheta_2''(0)}{\vartheta_2(0)} + \frac{\vartheta_3''(0)}{\vartheta_3(0)} + \frac{\vartheta_4''(0)}{\vartheta_4(0)} \quad \text{WH}$$

**8.188** $$\vartheta_1(u)\, \vartheta_2(u)\, \vartheta_3(u)\, \vartheta_4(0) = \frac{1}{2} \vartheta_1(2u)\, \vartheta_2(0)\, \vartheta_3(0)\, \vartheta_4(0) \quad \text{WH}$$

**8.189** The zeros of the theta functions:

1.$^{8}$ $$\vartheta_4(u) = 0 \quad \text{for} \quad u = 2m\frac{\pi}{2} + (2n-1)\frac{\pi\tau}{2} \quad \text{SI 201}$$

2.$^{10}$ $$\vartheta_1(u) = 0 \quad \text{for} \quad u = 2m\frac{\pi}{2} + 2n\frac{\pi\tau}{2} \quad \text{SI 201}$$

3. $$\vartheta_2(u) = 0 \quad \text{for} \quad u = (2m-1)\frac{\pi}{2} + 2n\frac{\pi\tau}{2} \quad \text{SI 201}$$

4. $$\vartheta_3(u) = 0 \quad \text{for} \quad u = (2m-1)\frac{\pi}{2} + (2n-1)\frac{\pi\tau}{2} \quad [m \text{ and } n \text{ are integers or zero}] \quad \text{SI 201}$$

For integrals of theta functions, see **6.16**.

**8.191** Connections with the Jacobian elliptic functions:
For $\tau = i \frac{K'}{K}$, i.e. for $q = \exp\left(-\pi \frac{K'}{K}\right)$,

1. $$\operatorname{sn} u = \frac{1}{\sqrt{k}} \frac{\vartheta_1\left(\frac{\pi u}{2\boldsymbol{K}}\right)}{\vartheta_4\left(\frac{\pi u}{2\boldsymbol{K}}\right)} = \frac{1}{\sqrt{k}} \frac{H(u)}{\Theta(u)} \quad \text{SI 206(22), SI 209(35)}$$

2. $$\operatorname{cn} u = \sqrt{\frac{k'}{k}} \frac{\vartheta_2\left(\frac{\pi u}{2\boldsymbol{K}}\right)}{\vartheta_4\left(\frac{\pi u}{2\boldsymbol{K}}\right)} = \sqrt{\frac{k'}{k}} \frac{H_1(u)}{\Theta(u)} \quad \text{SI 207(23), SI 209(35)}$$

3. $$\operatorname{dn} u = \sqrt{k'} \frac{\vartheta_3\left(\frac{\pi u}{2\boldsymbol{K}}\right)}{\vartheta_4\left(\frac{\pi u}{2\boldsymbol{K}}\right)} = \sqrt{k'} \frac{\Theta_1(u)}{\Theta(u)} \quad \text{SI 207(24), SI 209(35)}$$

**8.192** Series representation of the functions $H$, $H_1$, $\Theta$, $\Theta_1$.
In these formulas, $q = \exp\left(-\pi \frac{K'}{K}\right)$.

1. $$\Theta(u) = \vartheta_4\left(\frac{\pi u}{2\boldsymbol{K}}\right) = 1 + 2\sum_{n=1}^{\infty} (-1)^n q^{n^2} \cos \frac{n\pi u}{\boldsymbol{K}} \quad \text{SI 207(25), SI 212(42)}$$

2. $$H(u) = \vartheta_1\left(\frac{\pi u}{2\boldsymbol{K}}\right) = 2\sum_{n=1}^{\infty} (-1)^{n+1} \sqrt[4]{q^{(2n+1)^2}} \sin(2n-1)\frac{\pi u}{2\boldsymbol{K}} \quad \text{SI 207(25), SI 212(43)}$$

3. $$\Theta_1(u) = \vartheta_3\left(\frac{\pi u}{2\boldsymbol{K}}\right) = 1 + 2\sum_{n=1}^{\infty} q^{n^2} \cos \frac{n\pi u}{\boldsymbol{K}} \quad \text{SI 207(25), SI 212(45)}$$
