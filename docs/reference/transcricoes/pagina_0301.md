# Introduction
**252** ... **3.046**

**3.046** Suppose that the functions $f(x)$ and $g(x)$ are defined on the interval $(p, +\infty)$, that $f(x)$ is integrable over every finite interval of the form $(p, P)$, that the integral

$$\int_{p}^{P} f(x) \, dx$$

is a bounded function of $P$, that $g(x)$ is monotonic, and that $g(x) \to 0$ as $x \to +\infty$. Then, the integral

$$\int_{p}^{+\infty} f(x) g(x) \, dx$$

converges. FI II 577

**3.05 The principal values of improper integrals**

**3.051** Suppose that a function $f(x)$ has a singular point $r$ somewhere inside the interval $(p, q)$, that $f(x)$ is defined at $r$, and that $f(x)$ is integrable over every portion of this interval that does not contain the point $r$. Then, by definition

$$\int_{p}^{q} f(x) \, dx = \lim_{\substack{\eta \to 0 \\ \eta' \to 0}} \left\{ \int_{p}^{r-\eta} f(x) \, dx + \int_{r+\eta'}^{q} f(x) \, dx \right\}.$$

Here, the limit must exist for *independent* modes of approach of $\eta$ and $\eta'$ to zero. If this limit does not exist but the limit

$$\lim_{\eta \to 0} \left\{ \int_{p}^{r-\eta} f(x) \, dx + \int_{r+\eta}^{q} f(x) \, dx \right\}$$

does exist, we say that this latter limit is the *principal value* of the improper integral $\int_{p}^{q} f(x) \, dx$, and we say that the integral $\int_{p}^{q} f(x) \, dx$ exists in the sense of principal values. FI II 603

**3.052** Suppose that the function $f(x)$ is continuous over the interval $(p, q)$ and vanishes at only one point $r$ inside this interval. Suppose that the first derivative $f'(x)$ exists in a neighborhood of the point $r$. Suppose that $f'(r) \ne 0$ and that the second derivative $f''(r)$ exists at the point $r$ itself. Then,

$$\int_{p}^{q} \frac{dx}{f(x)}$$ FI II 605

diverges, but exists in the sense of principal values.

**3.053** A divergent integral of a positive function cannot exist in the sense of principal values.

**3.054** Suppose that the function $f(x)$ has no singular points in the interval $(-\infty, +\infty)$. Then, by definition

$$\int_{-\infty}^{+\infty} f(x) \, dx = \lim_{\substack{P \to -\infty \\ Q \to +\infty}} \int_{P}^{Q} f(x) \, dx.$$

Here, the limit must exist for *independent* approach of $P$ and $Q$ to $\pm\infty$. If this limit does not exist but the limit

$$\lim_{P \to +\infty} \int_{-P}^{P} f(x) \, dx$$

does exist, this last limit is called the principal value of the improper integral

$$\int_{-\infty}^{+\infty} f(x) \, dx.$$ FI II 607

**3.055** The principal value of an improper integral of an even function exists only when this integral converges (in the ordinary sense). FI II 607
