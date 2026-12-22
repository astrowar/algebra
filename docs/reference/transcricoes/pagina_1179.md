# Integral Transforms
**1130** ... **17.42**

$$ f(x) = \frac{1}{2\pi i} \int_{c-i\infty}^{c+i\infty} f^*(s) x^{-s} \, ds, $$

where $c > k$.

Setting

$$ f^*(s) = \mathcal{M} [f(x); s] $$

to denote the Mellin transform, we have the symbolic expression for the inverse result

$$ f(x) = \mathcal{M}^{-1} [f^*(s); x] . $$ MS 397(6)

**17.42 Basic properties of the Mellin transform**

1. For $a$ and $b$ arbitrary constants,

$$ \mathcal{M} [a f(x) + b g(x)] = a f^*(s) + b g^*(s) $$ (linearity)

2. If $\lim_{x \to 0} x^{s-r-1} f^{(r)}(x) = 0$, $r = 0, 1, \dots, n-1$,

(i) $$ \mathcal{M} \left[ f^{(n)}(x); s \right] = (-1)^n \frac{\Gamma(s)}{\Gamma(s-n)} f^*(s-n) $$ (transform of a derivative) SU 267 (4.2.3)

(ii) $$ \mathcal{M} \left[ x^n f^{(n)}(x); s \right] = (-1)^n \frac{\Gamma(s+n)}{\Gamma(s)} f^*(s) $$ (transform of a derivative) SU 267 (4.2.5)

3. Denoting the $n^{\text{th}}$ repeated integral of $f(x)$ by $I_n [f(x)]$, where

$$ I_n [f(x)] = \int_0^x I_{n-1} [f(u)] \, du, $$

(i) $$ \mathcal{M} \left[ I_n [f(x)]; s \right] = (-1)^n \frac{\Gamma(s)}{\Gamma(n+s)} f^*(s+n) $$ (transform of an integral) SU 269 (4.2.15)

(ii) $$ \mathcal{M} \left[ I_n^\infty [f(x)]; s \right] = \frac{\Gamma(s)}{\Gamma(s+n)} f^*(s+n), $$

where

$$ I_n^\infty [f(x)] = \int_x^\infty I_{n-1}^\infty [f(u)] \, du $$ (transform of an integral) SU 269 (4.2.18)

4. $$ \mathcal{M} [f(x) g(x); s] = \frac{1}{2\pi i} \int_{c-i\infty}^{c+i\infty} f^*(u) g^*(s-u) \, du $$ (Mellin convolution theorem) SU 275(4.4.1)
