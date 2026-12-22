# Asymptotic expansions of Bessel functions
**921** ... **8.452**

7. $$|R_1| < \left| \frac{\Gamma\left(\nu + 2n + \frac{1}{2}\right)}{(2z)^{2n}(2n)!\,\Gamma\left(\nu - 2n + \frac{1}{2}\right)} \right| \qquad \left[ n > \frac{\nu}{2} - \frac{1}{4} \right]$$ WA 231

8. $$|R_2| < \left| \frac{\Gamma\left(\nu + 2n + \frac{3}{2}\right)}{(2z)^{2n+1}(2n+1)!\,\Gamma\left(\nu - 2n - \frac{1}{2}\right)} \right| \qquad \left[ n \geq \frac{\nu}{2} - \frac{3}{4} \right]$$ WA 231

For $-\frac{\pi}{2} < \arg z < \frac{3}{2}\pi$, $\nu$ real, and $n + \frac{1}{2} > |\nu|$ WA 245

$$|\theta_1| < \begin{cases} 1, & \text{if } \operatorname{Im} z \geq 0 \\ |\sec(\arg z)|, & \text{if } \operatorname{Im} z \leq 0 \end{cases}$$

For $-\frac{3}{2}\pi < \arg z < \frac{\pi}{2}$, $\nu$ real, and $n + \frac{1}{2} > |\nu|$ WA 246

$$|\theta_2| < \begin{cases} 1, & \text{if } \operatorname{Im} z \leq 0 \\ |\sec(\arg z)|, & \text{if } \operatorname{Im} z \geq 0 \end{cases}$$

For $\nu$ real, WA 245

$$|\theta_3| < \begin{cases} 1 & \text{if } \operatorname{Re} z \geq 0 \\ |\operatorname{cosec}(\arg z)|, & \text{if } \operatorname{Re} z < 0 \end{cases}$$
$$\operatorname{Re} \theta_3 \geq 0, \qquad \text{if } \operatorname{Re} z \geq 0$$

For $\nu$ and $z$ real and $n \geq \nu - \frac{1}{2}$, WA 231

$$0 \leq |\theta_3| \leq 1$$

In particular, it follows from **8.451 7** and **8.451 8** that for real positive values of $z$ and $\nu$, the errors $|R_1|$ and $|R_2|$ are less than the absolute value of the first discarded term. For values of $|\arg z|$ close to $\pi$, the series **8.451 1** and **8.451 2** may not be suitable for calculations. In particular, the error for $|\arg z| > \pi$ can be greater in absolute value than the first discarded term.

**“Approximation by tangents”**

**8.452**$^{11}$ For large values of the index (where the argument is less than the index).

Suppose that $x > 0$ and $\nu > 0$. Let us set $\nu/x = \cosh \alpha$. Then, for large values of $\nu$, the following expansions are valid:

1. $$\begin{aligned} J_\nu\left(\frac{\nu}{\cosh \alpha}\right) \sim \frac{\exp(\nu \tanh \alpha - \nu \alpha)}{\sqrt{2\nu\pi \tanh \alpha}} \Bigg\{ & 1 + \frac{1}{\nu}\left(\frac{1}{8}\coth \alpha - \frac{5}{24}\coth^3 \alpha\right) \\ & + \frac{1}{\nu^2}\left(\frac{9}{128}\coth^2 \alpha - \frac{231}{576}\coth^4 \alpha + \frac{1155}{3456}\coth^6 \alpha\right) + \ldots \Bigg\} \end{aligned}$$

WA 269(3)
