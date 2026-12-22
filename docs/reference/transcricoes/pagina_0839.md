# Associated Legendre Functions
**790** ... **7.222**

**7.222**

1. $$\int_{-1}^{1} x^m P_n(x)\, dx = 0 \qquad [m < n]$$

2. $$\int_{-1}^{1} (1+x)^{m+n} P_m(x) P_n(x)\, dx = \frac{2^{m+n+1} [(m+n)!]^4}{(m!n!)^2 (2m+2n+1)!}$$ ET II 277(15)

3. $$\int_{-1}^{1} (1+x)^{m-n-1} P_m(x) P_n(x)\, dx = 0 \qquad [m > n]$$ ET II 278(16)

4. $$\int_{-1}^{1} (1-x^2)^n P_{2m}(x)\, dx = \frac{2n^2}{(n-m)(2m+2n+1)} \int_{-1}^{1} (1-x^2)^{n-1} P_{2m}(x)\, dx$$
$$[m < n]$$ WH

5. $$\int_{0}^{1} x^2 P_{n+1}(x) P_{n-1}(x)\, dx = \frac{n(n+1)}{(2n-1)(2n+1)(2n+3)}$$ WH

**7.223** $$\int_{-1}^{1} \frac{1}{z-x} \{ P_n(x) P_{n-1}(x) - P_{n-1}(x) P_n(z) \}\, dx = -\frac{2}{n}$$ WH

**7.224** [z belongs to the complex plane with a discontinuity along the interval from $-1$ to $+1$.]

1. $$\int_{-1}^{1} (z-x)^{-1} P_n(x)\, dx = 2 Q_n(z)$$ ET II 277(7)

2. $$\int_{-1}^{1} x(z-x)^{-1} P_0(x)\, dx = 2 Q_1(z)$$ ET II 277(8)

3. $$\int_{-1}^{1} x^{n+1}(z-x)^{-1} P_n(x)\, dx = 2z^{n+1} Q_n(z) - \frac{2^{n+1} (n!)^2}{(2n+1)!}$$ ET II 277(9)

4. $$\int_{-1}^{1} x^m (z-x)^{-1} P_n(x)\, dx = 2z^m Q_n(z) \qquad [m \le n]$$ ET II 277(10)a

5. $$\int_{-1}^{1} (z-x)^{-1} P_m(x) P_n(x)\, dx = 2 P_m(z) Q_n(z) \qquad [m \le n]$$ ET II 278(18)a

6. $$\int_{-1}^{1} (z-x)^{-1} P_n(x) P_{n+1}(x)\, dx = 2 P_{n+1}(z) Q_n(z) - \frac{2}{n+1}$$ ET II 278(19)

7. $$\int_{-1}^{1} x(z-x)^{-1} P_m(x) P_n(x)\, dx = 2z P_m(z) Q_n(z) \qquad [m < n]$$ ET II 278(21)

8. $$\int_{-1}^{1} x(z-x)^{-1} [P_n(x)]^2\, dx = 2z P_n(z) Q_n(z) - \frac{2}{2n+1}$$ ET II 278(20)

**7.225**

1. $$\int_{-1}^{x} (x-t)^{-1/2} P_n(t)\, dt = \left(n + \frac{1}{2}\right)^{-1} (1+x)^{-1/2} [T_n(x) + T_{n+1}(x)]$$ EH II 187(43)

2. $$\int_{x}^{1} (t-x)^{-1/2} P^{-1/2} P_n(t)\, dt = \left(n + \frac{1}{2}\right)^{-1} (1-x)^{-1/2} [T_n(x) - T_{n+1}(x)]$$ EH II 187(44)
