# Multiple Integrals
**608** ... **4.602**

(a) the functions $\varphi, \psi$, and $\chi$ and also their first partial derivatives are continuous in the region of integration;

(b) the Jacobian does not change sign in this region;

(c) there exists a one-to-one correspondence between the old variables $x, y, z$ and the new ones $u, v, w$ in the region of integration;

(d) when we change from the variables $x, y, z$ to the variables $u, v, w$, the region $V$ (resp. $\sigma$) is mapped into the region $V'$ (resp. $\sigma'$).

**4.602** Transformation to polar coordinates:
$$x = r \cos \varphi, \quad y = r \sin \varphi; \quad \frac{D(x, y)}{D(r, \varphi)} = r$$

**4.603** Transformation to spherical coordinates:
$$x = r \sin \theta \cos \varphi, \quad y = r \sin \theta \sin \varphi, \quad z = r \cos \theta, \quad \frac{D(x, y, z)}{D(r, \theta, \varphi)} = r^2 \sin \theta$$

## 4.61 Change of the order of integration and change of variables

**4.611**

1. $$\int_0^\alpha dx \int_0^x f(x, y) \, dy = \int_0^\alpha dy \int_y^\alpha f(x, y) \, dx$$

2. $$\int_0^\alpha dx \int_0^{\frac{\beta}{\alpha} x} f(x, y) \, dy = \int_0^\beta dy \int_{\frac{\alpha}{\beta} y}^\alpha f(x, y) \, dx$$

**4.612**

1. $$\int_0^R dx \int_0^{\sqrt{R^2 - x^2}} f(x, y) \, dy = \int_0^R dy \int_0^{\sqrt{R^2 - y^2}} f(x, y) \, dx$$

2. $$\int_0^{2p} dx \int_0^{q/p \sqrt{2px - x^2}} f(x, y) \, dy = \int_0^q dy \int_{p\left[1 - \sqrt{1 - (y/q)^2}\right]}^{p\left[1 + \sqrt{1 - (y/q)^2}\right]} f(x, y) \, dx$$
