# Rational functions
**253** ... **3.112**

**3.1–3.2 Power and Algebraic Functions**

**3.11 Rational functions**

1. $$\int_{-\infty}^{\infty} \frac{p+qx}{r^2+2rx\cos\lambda+x^2} dx = \frac{\pi}{r\sin\lambda}(p-qr\cos\lambda) \qquad \text{(principal value)}$$

(see also **3.194** 8 and **3.252** 1 and 2) **BI** (22)(14)

**3.112$^{11}$** Integrals of the form $\int_{-\infty}^{\infty} \frac{g_n(x) dx}{h_n(x)h_n(-x)}$, where

$$\begin{aligned} g_n(x) &= b_0x^{2n-2} + b_1x^{2n-4} + \cdots b_{n-1}, \\ h_n(x) &= a_0x^n + a_1x^{n-1} + \cdots a_n \end{aligned}$$

[All roots of $h_n(x)$ lie in the upper half-plane.]

1. $$\int_{-\infty}^{\infty} \frac{g_n(x) dx}{h_n(x)h_n(-x)} = \frac{\pi i}{a_0} \frac{M_n}{\Delta_n},$$ JE

where

$$\Delta_n = \begin{vmatrix} a_1 & a_3 & a_5 & 0 \\ a_0 & a_2 & a_4 & 0 \\ 0 & a_1 & a_3 & 0 \\ \vdots & & & \ddots \\ 0 & 0 & 0 & a_n \end{vmatrix}, \qquad M_n = \begin{vmatrix} b_0 & b_1 & b_2 & \cdots & b_{n-1} \\ a_0 & a_2 & a_4 & & 0 \\ 0 & a_1 & a_3 & & 0 \\ \vdots & & & \ddots & \\ 0 & 0 & 0 & & a_n \end{vmatrix}.$$

2. $$\int_{-\infty}^{\infty} \frac{g_1(x) dx}{h_1(x)h_1(-x)} = \frac{\pi i b_0}{a_0 a_1}$$ JE

3.$^8$ $$\int_{-\infty}^{\infty} \frac{g_2(x) dx}{h_2(x)h_2(-x)} = \pi i \frac{-b_0 + \frac{a_0 b_1}{a_2}}{a_0 a_1}$$

4.$^{11}$ $$\int_{-\infty}^{\infty} \frac{g_3(x) dx}{h_3(x)h_3(-x)} = \pi i \frac{-a_2 b_0 + a_0 b_1 - \frac{a_0 a_1 b_2}{a_3}}{a_0 (a_0 a_3 - a_1 a_2)}$$ JE

5. $$\int_{-\infty}^{\infty} \frac{g_4(x) dx}{h_4(x)h_4(-x)} = \pi i \frac{b_0 (-a_1 a_4 + a_2 a_3) - a_0 a_3 b_1 + a_0 a_1 b_2 + \frac{a_0 b_3}{a_4} (a_0 a_3 - a_1 a_2)}{a_0 (a_0^2 a_3 + a_1^2 a_4 - a_1 a_2 a_3)}$$ JE

6. $$\int_{-\infty}^{\infty} \frac{g_5(x) dx}{h_5(x)h_5(-x)} = \pi i \frac{M_5}{a_0 \Delta_5}.$$

where

$$\begin{aligned} M_5 &= b_0 (-a_0 a_4 a_5 + a_1 a_4^2 + a_2^2 a_5 - a_2 a_3 a_4) + a_0 b_1 (-a_2 a_5 + a_3 a_4) \\ &\quad + a_0 b_2 (a_0 a_5 - a_1 a_4) + a_0 b_3 (-a_0 a_3 + a_1 a_2) + \frac{a_0 b_4}{a_5} (-a_0 a_1 a_5 + a_0 a_3^2 + a_1^2 a_4 - a_1 a_2 a_3), \end{aligned}$$

$$\Delta_5 = a_0^2 a_5^2 - 2 a_0 a_1 a_4 a_5 - a_0 a_2 a_3 a_5 + a_0 a_3^2 a_4 + a_1^2 a_4^2 + a_1 a_2^2 a_5 - a_1 a_2 a_3 a_4$$ JE
