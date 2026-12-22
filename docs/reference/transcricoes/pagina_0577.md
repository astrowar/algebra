# Logarithmic Functions
**528** ... **4.213**

8.$^{7}$ $$\int_0^1 \frac{dx}{(a+\ln x)^n} = \frac{1}{(n-1)!} e^{-a} \operatorname{Ei}(a) - \frac{1}{(n-1)!} \sum_{k=1}^{n-1} (n-k-1)! a^{k-n}$$
$$[a \ge 0]$$
BI (31))(22)

9. $$\int_0^1 \frac{dx}{(a-\ln x)^n} = \frac{(-1)^n}{(n-1)!} e^a \operatorname{Ei}(-a) + \frac{(-1)^{n-1}}{(n-1)!} \sum_{k=1}^{n-1} (n-k-1)! (-a)^{k-n}$$
$$[a > 0, \quad n \text{ odd}]$$
BI (31)(23)

In integrals of the form $\int \frac{(\ln x)^m}{[a^n + (\ln x)^n]^l} \, dx$, it is convenient to make the substitution $x = e^{-t}$.

Results **4.212** 3, **4.212** 5, and **4.212** 8 [for $n > 1$] and **4.213** 6, **4.213** 8 below are divergent but may be considered to be valid if defined as follows:

$$\int_0^a \frac{f(z) \, dz}{(z-z_0)^n} = \frac{1}{(n-1)!} \left( \frac{d}{dz_0} \right)^{n-1} \left[ \operatorname{PV} \int_0^a \frac{f(z)}{z-z_0} \, dz \right]$$

where $a > z_0 > 0$, $n = 1, 2, 3, \ldots$ and PV indicates the Cauchy principal value.

**4.213**

1. $$\int_0^1 \frac{dx}{a^2 + (\ln x)^2} = \frac{1}{a} [\operatorname{ci}(a) \sin a - \operatorname{si}(a) \cos a]$$
$[a > 0]$
BI (31)(6)

2.$^{7}$ $$\int_0^1 \frac{dx}{a^2 - (\ln x)^2} = \frac{1}{2a} \left[ e^{-a} \overline{\operatorname{Ei}}(a) - e^a \operatorname{Ei}(-a) \right]$$
$[a > 0]$, (cf. **4.212** 1 and 2)
BI (31)(8)

3. $$\int_0^1 \frac{\ln x \, dx}{a^2 + (\ln x)^2} = \operatorname{ci}(a) \cos a + \operatorname{si}(a) \sin a$$
$[a > 0]$
BI (31)(7)

4.$^{7}$ $$\int_0^1 \frac{\ln x \, dx}{a^2 - (\ln x)^2} = -\frac{1}{2} \left[ e^{-a} \overline{\operatorname{Ei}}(a) + e^a \operatorname{Ei}(-a) \right]$$
$[a > 0]$, (cf. **4.212** 1 and 2)
BI (31)(9)

5. $$\int_0^1 \frac{dx}{\left[ a^2 + (\ln x)^2 \right]^2} = \frac{1}{2a^3} [\operatorname{ci}(a) \sin a - \operatorname{si}(a) \cos a] - \frac{1}{2a^2} [\operatorname{ci}(a) \cos a + \operatorname{si}(a) \sin a]$$
$[a > 0]$
LI (31)(18)

6.$^{8}$ $$\int_0^1 \frac{dx}{\left[ a^2 - (\ln x)^2 \right]^2}$$
is divergent

7. $$\int_0^1 \frac{\ln x \, dx}{\left[ a^2 + (\ln x)^2 \right]^2} = \frac{1}{2a} [\operatorname{ci}(a) \sin a - \operatorname{si}(a) \cos a] - \frac{1}{2a^2}$$
$[a > 0]$
BI (31)(19)

8.$^{8}$ $$\int_0^1 \frac{\ln x \, dx}{\left[ a^2 - (\ln x)^2 \right]^2}$$
is divergent
