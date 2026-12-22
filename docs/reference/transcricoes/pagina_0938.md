# The probability integral, Fresnel integrals and error functions
**889** ... **8.255**

4. $$\Phi(xy) = 1 - \frac{2}{\sqrt{\pi}} e^{-x^2 y^2} \int_0^\infty \frac{e^{-t^2 y^2} ty \, dt}{\sqrt{t^2 + x^2}} \qquad [\operatorname{Re} y^2 > 0]$$ NT 19(11)a

$$= 1 - \frac{2x}{\pi} e^{-x^2 y^2} \int_0^\infty \frac{e^{-t^2 y^2} dt}{t^2 + x^2} \qquad [\operatorname{Re} y^2 > 0]$$ NT 19(13)a

5.$^{7}$ $$\Phi\left(\frac{-y}{2xi}\right) - \Phi\left(\frac{y}{2xi}\right) = \frac{4xi e^{\frac{y^2}{4x^2}}}{\sqrt{\pi}} \int_0^\infty e^{-t^2 y^2} \sin(ty) \, dt \qquad [\operatorname{Re} x^2 > 0]$$ NT 28(3)a

6.$^{8}$ $$\Phi\left(\frac{y}{2x}\right) = 1 - \frac{2}{\sqrt{\pi}} x e^{-\frac{y^2}{4}} \int_0^\infty e^{-t^2 x^2 - ty} \, dt \qquad [\operatorname{Re} x^2 > 0]$$ NT 27(1)a

See also **3.322**, **3.362** 2, **3.363**, **3.468**, **3.897**, **6.511** 4 and 5.

**8.253**$^{8}$ Series representations:

1.$^{11}$ $$\operatorname{erf}(x) = \frac{2}{\sqrt{\pi}} e^{-x^2} x \, F_1\left(1; \frac{3}{2}; x^2\right) = \frac{2}{\sqrt{\pi}} \sum_{k=1}^{\infty} (-1)^{k+1} \frac{x^{2k-1}}{(2k-1)(k-1)!}$$ NT 7(9)a

$$= \frac{2}{\sqrt{\pi}} e^{-x^2} \sum_{k=0}^{\infty} \frac{2^k x^{2k+1}}{(2k+1)!!}$$ NT 10(11)a

2. $$S(x) = \frac{2}{\sqrt{2\pi}} \left( x \sin x^2 \, F\left(1; \frac{5}{4}, \frac{3}{4}; -\frac{1}{4} x^2\right) - \frac{2}{3} x^3 \cos x^2 \, F\left(1; \frac{7}{4}, \frac{5}{4}; -\frac{1}{4} x^2\right) \right)$$

$$= \frac{2}{\sqrt{2\pi}} \sum_{k=0}^{\infty} \frac{(-1)^k x^{4k+3}}{(2k+1)!(4k+3)}$$ NT 8(14)a

$$= \frac{2}{\sqrt{2\pi}} \left\{ \sin^2 x \sum_{k=0}^{\infty} \frac{(-1)^k 2^{2k} x^{4k+1}}{(4k+1)!!} - \cos x^2 \sum_{k=0}^{\infty} \frac{(-1)^k 2^{2k+1} x^{4k+3}}{(4k+3)!!} \right\}$$ NT 10(13)a

3. $$C(x) = \frac{2}{\sqrt{2\pi}} \left( \frac{2}{3} x^3 \sin x^2 \, F\left(1; \frac{7}{4}, \frac{5}{4}; -\frac{1}{4} x^2\right) - x \cos x^2 \, F\left(1; \frac{5}{4}, \frac{3}{4}; -\frac{1}{4} x^2\right) \right)$$

$$= \frac{2}{\sqrt{2\pi}} \sum_{k=0}^{\infty} \frac{(-1)^k x^{4k+1}}{(2k)!(4k+1)}$$ NT 8(13)a

$$= \frac{2}{\sqrt{2\pi}} \left\{ \sin^2 x \sum_{k=0}^{\infty} \frac{(-1)^k 2^{2k+1} x^{4k+3}}{(4k+3)!!} + \cos x^2 \sum_{k=0}^{\infty} \frac{(-1)^k 2^{2k} x^{4k+1}}{(4k+1)!!} \right\}$$ NT 10(12)a

For the expansions in Bessel functions, see **8.515** 2, **8.515** 3.

**Asymptotic representations**

**8.254**$^{8}$ $$\Phi(z) = 1 - \frac{e^{-z^2}}{\sqrt{\pi} z} \left[ \sum_{k=0}^{n} (-1)^k \frac{(2k-1)!!}{(2z^2)^k} + O\left(|z|^{-2n-z}\right) \right],$$

$$[z \to \infty, \quad |\arg(-z)| \le \pi - \delta; \quad \delta > 0 \text{ small}]$$

where $$|R_n| < \frac{\Gamma\left(n + \frac{1}{2}\right)}{|x|^{n+\frac{1}{2}}} \cos \frac{\varphi}{2}, \quad x = |x| e^{i\varphi} \text{ and } \varphi^2 < \pi^2$$ NT 37(10)a

**8.255**

1. $$S(x) = \frac{1}{2} - \frac{1}{\sqrt{2\pi} x} \cos x^2 + O\left(\frac{1}{x^2}\right) \qquad [x \to \infty]$$ MO 127a
