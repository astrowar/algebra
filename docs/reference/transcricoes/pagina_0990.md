# The zeros of Bessel functions
**941** ... **8.543**

**8.534** A degenerate addition theorem ($r \to \infty$):

$$e^{im\varrho \cos\varphi} = \sqrt{\frac{\pi}{2m\varrho}} \sum_{k=0}^{\infty} i^k (2k+1) J_{k+\frac{1}{2}}(m\varrho) P_k(\cos\varphi)$$ WA 401(1)

$$= 2^{\nu} \Gamma(\nu) \sum_{k=0}^{\infty} (\nu+k) i^k (m\varrho)^{-\nu} J_{\nu+k}(m\varrho) C_k^{\nu}(\cos\varphi) \quad [\nu \neq 0, -1, -2, \ldots]$$ WA 401(2)

**8.535** The term “product theorem” is also applied to the formula

$$Z_{\nu}(\lambda z) = \lambda^{\nu} \sum_{k=0}^{\infty} \frac{1}{k!} Z_{\nu+k}(z) \left( \frac{1-\lambda^2}{2} z \right)^k \quad \left[ |1-\lambda|^2 < 1 \right]$$

For $Z_{\nu} = J_{\nu}$, it is valid for all values of $\lambda$ and $z$. MO 32

**8.536**

1. $$\sum_{k=0}^{\infty} \frac{(2n+2k)(2n+k-1)!}{k!} J_{n+k}^2(z) = \frac{(2n)!}{(n!)^2} \left( \frac{z}{2} \right)^{2n} \quad [n > 0]$$ WA 47(1)

2. $$2 \sum_{k=n}^{\infty} \frac{k \Gamma(n+k)}{\Gamma(k-n+1)} J_k^2(z) = \frac{(2n)!}{(n!)^2} \left( \frac{z}{2} \right)^{2n} \quad [n > 0]$$ WA 47(2)

3. $$J_0^2(z) + 2 \sum_{k=1}^{\infty} J_k^2(z) = 1$$ WA 41(3)

**8.537**

1. $$\sum_{k=-\infty}^{\infty} Z_{\nu-k}(t) J_k(z) = Z_{\nu}(z+t) \quad [|z| < |t|]$$ WA 158(2)

2. $$\sum_{k=-\infty}^{\infty} J_k(z) J_{n-k}(z) = J_n(2z)$$ WA 41

**8.538**

1. $$\sum_{k=-\infty}^{\infty} (-1)^k J_{-\nu+k}(t) J_k(z) = J_{-\nu}(z+t) \quad [|z| < |t|]$$ WA 159

2. $$\sum_{k=-\infty}^{\infty} Z_{\nu+k}(t) J_k(z) = Z_{\nu}(t-z) \quad [|z| < |t|]$$ WA 159(5)

**8.54 The zeros of Bessel functions**

**8.541** For arbitrary real $\nu$, the function $J_{\nu}(z)$ has infinitely many real zeros. For $\nu > -1$, all its zeros are real. WA 526, 530

A Bessel function $Z_{\nu}(z)$ has no multiple zeros except possibly the coordinate origin. WA 528

**8.542** All zeros of the function $Y_0(z)$ with positive real parts are real. WA 531

**8.543** If $-(2s+2) < \nu < -(2s+1)$, where $s$ is a natural number or 0, then $J_{\nu}(z)$ has exactly $4s+2$ complex roots, two of which are purely imaginary. If $-(2s+1) < \nu < -2s$, where $s$ is a natural number, then the function $J_{\nu}(z)$ has exactly $4s$ complex zeros, none of which are purely imaginary. WA 532
