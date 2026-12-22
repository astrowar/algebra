# Use of the Tables
**xxxviii** ...

The Airy functions $\operatorname{Ai}(z)$ and $\operatorname{Bi}(z)$ are independent solutions of the equation

$$\frac{d^2 u}{dz^2} - zu = 0.$$

The solutions can be represented in terms of Bessel functions by the expressions

$$\begin{aligned} \operatorname{Ai}(z) = \frac{1}{3}\sqrt{z}\left\{ I_{-1/3}\left(\frac{2}{3}z^{3/2}\right) - I_{1/3}\left(\frac{2}{3}z^{3/2}\right)\right\} = \frac{1}{\pi}\sqrt{\frac{z}{3}}\, K_{1/3}\left(\frac{2}{3}z^{3/2}\right) \\ \operatorname{Ai}(-z) = \frac{1}{3}\sqrt{z}\left\{ J_{1/3}\left(\frac{2}{3}z^{3/2}\right) + J_{-1/3}\left(\frac{2}{3}z^{3/2}\right)\right\} \end{aligned}$$

and by

$$\begin{aligned} \operatorname{Bi}(z) = \sqrt{\frac{z}{3}}\left\{ I_{-1/3}\left(\frac{2}{3}z^{3/2}\right) + I_{1/3}\left(\frac{2}{3}z^{3/2}\right)\right\}, \\ \operatorname{Bi}(-z) = \sqrt{\frac{z}{3}}\left\{ J_{-1/3}\left(\frac{2}{3}z^{3/2}\right) - J_{1/3}\left(\frac{2}{3}z^{3/2}\right)\right\}. \end{aligned}$$

**Parabolic Cylinder Functions and Whittaker Functions**

The differential equation

$$\frac{d^2 y}{dz^2} + \left(a z^2 + b z + c\right) y = 0$$

has associated with it the two equations

$$\frac{d^2 y}{dz^2} + \left(\frac{1}{4}z^2 + a\right) y = 0 \quad \text{and} \quad \frac{d^2 y}{dz^2} - \left(\frac{1}{4}z^2 + a\right) y = 0,$$

the solutions of which are parabolic cylinder functions. The first equation can be derived from the second by replacing $z$ by $ze^{i\pi/4}$ and $a$ by $-ia$.

The solutions of the equation

$$\frac{d^2 y}{dz^2} - \left(\frac{1}{4}z^2 + a\right) y = 0$$

are sometimes written $U(a, z)$ and $V(a, z)$. These solutions are related to Whittaker's function $D_p(z)$ by the expressions

$$U(a, z) = D_{-a-\frac{1}{2}}(z)$$

and

$$V(a, z) = \frac{1}{\pi}\,\Gamma\left(\frac{1}{2} + a\right)\left\{ D_{-a-\frac{1}{2}}(-z) + (\sin \pi a)\, D_{-a-\frac{1}{2}}(z)\right\}.$$

**Mathieu Functions**

There are several accepted notations for Mathieu functions and for their associated parameters. The defining equation used by Gradshteyn and Ryzhik is

$$\frac{d^2 y}{dz^2} + \left(a - 2k^2 \cos 2z\right) y = 0 \qquad \text{with } k^2 = q.$$

Different notations involve the replacement of $a$ and $q$ in this equation by $h$ and $\theta$, $\lambda$ and $h^2$, and $b$ and $c = 2\sqrt{q}$, respectively. The periodic solutions $\operatorname{se}_n(z, q)$ and $\operatorname{ce}_n(z, q)$ and the modified periodic solutions $\operatorname{Se}_n(z, q)$ and $\operatorname{Ce}_n(z, q)$ are suitably altered and, sometimes, re-normalized. A description of these relationships together with the normalizing factors is contained in: *Tables Relating to Mathieu Functions*. National Bureau of Standards, Columbia University Press, New York, 1951.
