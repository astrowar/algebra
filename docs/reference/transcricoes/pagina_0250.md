# Elliptic and pseudo-elliptic integrals
**201** ... **2.593**

**2.592**

1. $$P_n = \int \frac{(a + \sin^2 x)^n}{\Delta} \, dx$$

The recursion formula

$$\begin{aligned} P_{n+1} = \frac{1}{(2n+3)k^2} \Bigg\{ &(a + \sin^2 x)^n \sin x \cos x \Delta + (2n+2) \left(1 + k^2 + 3ak^2\right) P_{n+1} \\ &- (2n+1) \left[1 + 2a \left(1 + k^2\right) + 3a^2k^2\right] P_n + 2na(1+a) \left(1 + k^2a\right) P_{n-1} \Bigg\} \end{aligned}$$

reduces this integral (for $n$ an integer) to the integrals:

2. $$P_1$$ (see **2.584** 1 and **2.584** 4)
3. $$P_0$$ (see **2.584** 1)
4. $$P_{-1} = \int \frac{dx}{(a + \sin^2 x) \Delta} = \frac{1}{a} \, \Pi \left(x, \frac{1}{a}, k\right)$$

For $a = 0$

5. $$\int \frac{dx}{\sin^2 x \Delta}$$ (see **2.584** 70) H (124)a
6. $$T_n = \int \frac{dx}{(h + g \sin^2 x)^n \Delta}$$

can be calculated by means of the recursion formula:

$$\begin{aligned} T_{n-3} = \frac{1}{(2n-5)k^2} \Bigg\{ &\frac{-g^2 \sin x \cos x \Delta}{(h + g \sin^2 x)^{n-1}} + 2(n-2) \left[g \left(1 + k^2\right) + 3hk^2\right] T_{n-2} \\ &- (2n-3) \left[g^2 + 2hg \left(1 + k^2\right) + 3h^2k^2\right] T_{n-1} + 2(n-1)h(g+h) \left(g + hk^2\right) T_n \Bigg\} \end{aligned}$$

**2.593**

1. $$Q_n = \int \frac{(b + \cos^2 x)^n}{\Delta} \, dx$$

The recursion formula

$$\begin{aligned} Q_{n+2} = \frac{1}{(2n+3)k^2} \Bigg\{ &(b + \cos^2 x)^n \sin x \sin x \Delta - (2n+2) \left(1 - 2k^2 - 3bk^2\right) Q_{n+1} \\ &+ (2n+1) \left[k'^2 + 2b \left(k'^2 - k^2\right) - 3b^2k^2\right] n_{-2}nb(1-b) \left(k'^2 - k^2b\right) Q_{n-1} \Bigg\} \end{aligned}$$

reduces this integral (for $n$ an integer) to the integrals:

2. $$Q_1$$ (see **2.584** 1 and **2.584** 6)
3. $$Q_0$$ (see **2.584** 1)
