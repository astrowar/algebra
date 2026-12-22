# Elliptic Integrals and Functions
**866** ... **8.141**

8.$^{7}$ A non-constant single-valued function which is not constant cannot have more than two periods.
GO II 147

9. An elliptic function of order $\gamma$ assumes *an arbitrary value* $\gamma$ times in a period parallelogram.
SM 601, SI 301

**8.14 Jacobian elliptic functions**

**8.141** Consider the upper limit $\varphi$ of the integral
$$u = \int_0^{\varphi} \frac{d\alpha}{\sqrt{1 - k^2 \sin^2 \alpha}}$$
as a function of $u$. Using the notation
$$\varphi = \operatorname{am} u$$
we call this upper limit the *amplitude*. The quantity $u$ is called the *argument*, and its dependence on $\varphi$ is written
$$u = \arg \varphi.$$

**8.142** The amplitude is an *infinitely many-valued* function of $u$ and has a period of $4\boldsymbol{K}i$. The *branch points* of the amplitude correspond to the values of the argument
$$u = 2m\boldsymbol{K} + (2n+1)\boldsymbol{K}'i,$$
ZH 67–69
where $m$ and $n$ are arbitrary integers (see also **8.151**).

**8.143** The first two of the following functions
$$\begin{aligned}
\operatorname{sn} u = \sin \varphi = \sin \operatorname{am} u, \qquad \operatorname{cn} u = \cos \varphi = \cos \operatorname{am} u, \\
\operatorname{dn} u = \Delta \varphi = \sqrt{1 - k^2 \sin^2 \varphi} = \frac{d\varphi}{du}
\end{aligned}$$
are called, respectively, the *sine-amplitude* and the *cosine-amplitude* while the third may be called the *delta amplitude*. All these elliptic functions were exhibited by Jacobi and they bear his name.
SI 16
The Jacobian elliptic functions are *doubly periodic* functions and have *two simple poles* in a period parallelogram.
ZH 69

**8.144**

1. $$u = \int_0^{\operatorname{sn} u} \frac{dt}{\sqrt{(1 - t^2)\,(1 - k^2 t^2)}}$$
SI 21(23)

2. $$u = \int_1^{\operatorname{cn} u} \frac{dt}{\sqrt{(1 - t^2)\,(k'^2 + k^2 t^2)}}$$
SI 21(23)

3. $$u = \int_1^{\operatorname{dn} u} \frac{dt}{\sqrt{(1 - t^2)\,(t^2 - k'^2)}}$$
SI 21(23)

**8.145** Power series representations:

1.$^{11}$ $$\begin{aligned}
\operatorname{sn} u = u - \frac{1 + k^2}{3!} u^3 + \frac{1 + 14k^2 + k^4}{5!} u^5 - \frac{1 + 135k^2 + 135k^4 + k^6}{7!} u^7 \\
+ \frac{1 + 1228k^2 + 5478k^4 + 1228k^6 + k^8}{9!} u^9 - \ldots
\end{aligned}$$
$$\left[ |u| < |\boldsymbol{K}'| \right]$$
ZH 81(97)
