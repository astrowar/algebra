# Elliptic and pseudo-elliptic integrals
**211** ... **2.618**

2. $$\int \frac{\sin x \, dx}{\sqrt{a + b \sin x + c \cos x}} = -\frac{\sqrt{2} b}{\sqrt[4]{(b^2 + c^2)^3}} \{2 E(\alpha, r) - F(\alpha, r)\} + \frac{2c}{b^2 + c^2} \sqrt{a + b \sin x + c \cos x}$$
$$\left[0 < |a| < \sqrt{b^2 + c^2}, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \arccos\left(-\frac{a}{\sqrt{b^2 + c^2}}\right) \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}}\right]$$
BY (293.05)

3. $$\int \frac{(b \cos x - c \sin x) \, dx}{\sqrt{a + b \sin x + c \cos x}} = 2\sqrt{a + b \sin x + c \cos x}$$

4. $$\int \frac{\sqrt{b^2 + c^2} + b \sin x + c \cos x}{\sqrt{a + b \sin x + c \cos x}} \, dx$$
$$= -2\sqrt{a + \sqrt{b^2 + c^2}} \, E(\alpha, r) + \frac{2\left(a - \sqrt{b^2 + c^2}\right)}{\sqrt{a + \sqrt{b^2 + c^2}}} \, F(\alpha, r)$$
$$\left[0 < \sqrt{b^2 + c^2} < a, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \pi \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}}\right]$$
BY (294.04)
$$= -2\sqrt{2}\sqrt[4]{b^2 + c^2} \, E(\alpha, r)$$
$$\left[0 < |a| < \sqrt{b^2 + c^2}, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \arccos\left(-\frac{a}{\sqrt{b^2 + c^2}}\right) \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}}\right]$$
BY (293.01)

5. $$\int \sqrt{a + b \sin x + c \cos x} \, dx$$
$$= -2\sqrt{a + \sqrt{b^2 + c^2}} \, E(\alpha, r)$$
$$\left[0 < \sqrt{b^2 + c^2} < a, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \pi \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}}\right]$$
BY (294.01)
$$= -2\sqrt{2}\sqrt[4]{b^2 + c^2} \, E(\alpha, r) + \frac{\sqrt{2}\left(\sqrt{b^2 + c^2} - a\right)}{\sqrt[4]{b^2 + c^2}} \, F(\alpha, r)$$
$$\left[0 < |a| < \sqrt{b^2 + c^2}, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \arccos\left(\frac{-a}{\sqrt{b^2 + c^2}}\right) \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}}\right]$$
BY (293.03)

**2.618** Integrals of the form $\int R\left(\sin ax, \cos ax, \sqrt{\cos 2ax}\right) \, dx \; = \; \frac{1}{a} \int R\left(\sin t, \cos t, \sqrt{1 - 2 \sin^2 t}\right) \, dt$
where the substitution $t = ax$ has been used.
**Notation:** $\alpha = \arcsin\left(\sqrt{2} \sin ax\right)$
The integrals $\int R\left(\sin ax, \cos ax, \sqrt{\cos 2ax}\right) \, dx$ are special cases of the integrals **2.595**. for $(p = 2)$.
We give some formulas:

1. $$\int \frac{dx}{\sqrt{\cos 2ax}} = \frac{1}{a\sqrt{2}} \, F\left(\alpha, \frac{1}{\sqrt{2}}\right) \qquad \left[0 < ax \le \frac{\pi}{4}\right]$$

2. $$\int \frac{\cos^2 ax}{\sqrt{\cos 2ax}} \, dx = \frac{1}{a\sqrt{2}} \, E\left(\alpha, \frac{1}{\sqrt{2}}\right) \qquad \left[0 < ax \le \frac{\pi}{4}\right]$$
