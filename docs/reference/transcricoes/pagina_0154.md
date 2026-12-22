# Integrals reducible to elliptic integrals
**105** ... **2.292**

5. $$\begin{aligned} \int \frac{dx}{\sqrt{a+bx^2+cx^4+bx^6+ax^8}} &= \frac{1}{2}\int \frac{dy}{\sqrt{y}\sqrt{a+by+cy^2+by^3+ay^4}} \quad [x=\sqrt{y}] \\ &= -\frac{1}{2\sqrt{2}}\int \frac{dz}{\sqrt{(z+1)p}} + \frac{1}{2\sqrt{2}}\int \frac{dz}{\sqrt{(z-1)p}} \quad [y=z+\sqrt{z^2-1}] \\ &= \frac{1}{2\sqrt{2}}\int \frac{dz}{\sqrt{(z+1)p}} - \frac{1}{2\sqrt{2}}\int \frac{dz}{\sqrt{(z-1)p}} \quad [y=z-\sqrt{z^2-1}] \end{aligned}$$

where $p = 2a\left(2z^2-1\right) + 2bz + c$.

6. $$\begin{aligned} \int \frac{dx}{\sqrt{a+bx^4+cx^8}} &= \frac{1}{2}\sqrt[8]{\frac{a}{c}}\int \frac{dt}{\sqrt{t}\sqrt{ab_1t^2+at^4}} \quad \left[x=\sqrt[8]{\frac{a}{c}}\sqrt{t}\right]; \\ &= -\frac{1}{2\sqrt{2}}\sqrt[8]{\frac{a}{c}}\left\{\int \frac{dz}{\sqrt{(z+1)p}} - \int \frac{dz}{\sqrt{(z-1)p}}\right\} \quad [t=z+\sqrt{z^2-1}] \\ &= -\frac{1}{2\sqrt{2}}\sqrt[8]{\frac{a}{c}}\left\{\int \frac{dz}{\sqrt{(z+1)p}} + \int \frac{dz}{\sqrt{(z-1)p}}\right\} \quad [t=z-\sqrt{z^2-1}] \end{aligned}$$

where $p = 2a\left(2z^2-1\right) + b_1$; $b_1 = b\sqrt{\frac{a}{c}}$.

7. $$\int \frac{x\,dx}{\sqrt[4]{a+bx^2+cx^4}} = 2\int \frac{z^2\,dz}{\sqrt{A+Bz^4}} \quad [a+bx^2+cx^4=z^4, \quad A=b^2-4ac, \quad B=4c]$$

8. $$\int \frac{dx}{\sqrt[4]{a+2bx^2+cx^4}} = \int \frac{\sqrt{b^2-a\left(c-z^4\right)}+b}{\left(c-z^4\right)\sqrt{b^2-a\left(c-z^4\right)}} z^2\,dz = \int R_1\left(z^4\right)z^2\,dz + \int \frac{R_2\left(z^4\right)z^2\,dz}{\sqrt{b^2-a\left(c-z^4\right)}},$$

where $R_1\left(z^4\right)$ and $R_2\left(z^4\right)$ are rational functions of $z^4$ and $a+2bx^2+cx^4=x^4z^4$.

**2.292** In certain cases, integrals of the form $\int R\left(x,\sqrt{P(x)}\right)\,dx$, where $P(x)$ is a third- or fourth-degree polynomial, can be expressed in terms of elementary functions. Such integrals are called *pseudo-elliptic* integrals.

Thus, if the relations

$$f_1(x)=f_1\left(\frac{1}{k^2x}\right), \quad f_2(x)=f_2\left(\frac{1-k^2x}{k^2(1-x)}\right), \quad f_3(x)=f_3\left(\frac{1-x}{1-k^2x}\right),$$

hold, then

1. $$\int \frac{f_1(x)\,dx}{\sqrt{x(1-x)\left(1-k^2x\right)}} = \int R_1(z)\,dz \quad [z=\sqrt{x(1-x)\left(1-k^2x\right)}]$$

2. $$\int \frac{f_2(x)\,dx}{\sqrt{x(1-x)\left(1-k^2x\right)}} = \int R_2(z)\,dz \quad \left[z=\frac{\sqrt{x\left(1-k^2x\right)}}{\sqrt{1-x}}\right]$$

3. $$\int \frac{f_3(x)\,dx}{\sqrt{x(1-x)\left(1-k^2x\right)}} = \int R_3(z)\,dz \quad \left[z=\frac{\sqrt{x(1-x)}}{\sqrt{1-k^2x}}\right]$$

where $R_1(z)$, $R_2(z)$, and $R_3(z)$ are rational functions of $z$.
