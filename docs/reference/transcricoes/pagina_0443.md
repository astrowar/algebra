# Trigonometric Functions
**394** ... **3.617**

6. $$\int_0^{\pi} \frac{\sin x \, dx}{(1 - 2a \cos 2x + a^2)^m} = \frac{1}{2(m-1)a} \left[ \frac{1}{(1-a)^{2m-2}} - \frac{1}{(1+a)^{2m-2}} \right] \qquad [a \neq 0, \quad \pm 1]$$
GW (332)(32c)

7. $$\int_0^{\pi} \frac{\cos nx \, dx}{(1 - 2a \cos x + a^2)^m} = \frac{1}{2} \int_0^{2\pi} \frac{\cos nx \, dx}{(1 - 2a \cos x + a^2)^m}$$
$$= \frac{a^{2m+n-2} \pi}{(1-a^2)^{2m-1}} \sum_{k=0}^{m-1} \binom{m+n-1}{k} \binom{2m-k-2}{m-1} \left( \frac{1-a^2}{a^2} \right)^k \qquad [a^2 < 1]$$
$$= \frac{\pi}{a^n (a^2-1)^{2m-1}} \sum_{k=0}^{m-1} \binom{m+n-1}{k} \binom{2m-k-2}{m-1} (a^2-1)^k \qquad [a^2 > 1]$$
GW (332)(31)

8. $$\int_0^{\pi/2} \frac{\cos 2nx \, dx}{(a^2 \cos^2 x + b^2 \sin^2 x)^{n+1}} = \binom{2n}{n} \frac{(b^2-a^2)^n}{(2ab)^{2n+1}} \pi$$
$$[a > 0, \quad b > 0] \qquad \text{GW (332)(30b)}$$

**3.617**$^{10}$ $$\int_0^{\pi} \frac{dx}{(1 - 2a \cos x + a^2)^{n+1/2}} = \frac{2}{|1+a|^{2n+1}} F_n\left( \frac{2\sqrt{|a|}}{|1+a|} \right), \qquad |a| \neq 1$$
with
$$F_n(k) = \int_0^{\pi/2} \frac{dx}{(1 - k^2 \sin^2 x)^{n+1/2}}$$
where the $F_n(k)$ satisfies the recurrence relation
$$F_{n+1}(k) = F_n(k) + \frac{k}{2n+1} \frac{dF_n(k)}{dk}, \qquad n = 0, 1, 2, \ldots$$
and
$$F_0(k) = \boldsymbol{K}(k) \equiv \int_0^{\pi/2} \frac{dx}{(1 - k^2 \sin^2 x)^{1/2}}$$
is the complete elliptic integral of the first kind.
Introducing the complete elliptic integral of the second kind
$$\boldsymbol{E}(k) = \int_0^{\pi/2} (1 - k^2 \sin^2 x)^{1/2} \, dx$$
the derivatives
$$\frac{d\boldsymbol{K}(k)}{dk} = \frac{\boldsymbol{E}(k)}{k(1-k^2)} - \frac{\boldsymbol{K}(k)}{k}, \qquad \frac{d\boldsymbol{E}(k)}{dk} = \frac{\boldsymbol{E}(k) - \boldsymbol{K}(k)}{k}$$
combined with the recurrence relation lead to
$$\begin{aligned} F_1(k) &= F_0(k) + k \frac{dF_0(k)}{dk} \\ &= \boldsymbol{K}(k) + \frac{\boldsymbol{E}(k)}{1-k^2} - \boldsymbol{K}(k) = \frac{\boldsymbol{E}(k)}{1-k^2}, \\ F_2(k) &= \frac{\boldsymbol{E}(k)}{1-k^2} + \frac{k}{3} \frac{d}{dk} \left( \frac{\boldsymbol{E}(k)}{1-k^2} \right) \\ &= \frac{1}{3(1-k^2)} \left[ \left( \frac{4-2k^2}{1-k^2} \right) \boldsymbol{E}(k) - \boldsymbol{K}(k) \right] \end{aligned}$$
