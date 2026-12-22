# Elliptic integrals
**861** ... **8.116**

2. $$K = \frac{\pi}{1+k'} \left\{ 1 + \left(\frac{1}{2}\right)^2 \left(\frac{1-k'}{1+k'}\right)^2 + \left(\frac{1\cdot 3}{2\cdot 4}\right)^2 \left(\frac{1-k'}{1+k'}\right)^4 + \cdots + \left(\frac{(2n-1)!!}{2^n n!}\right)^2 \left(\frac{1-k'}{1+k'}\right)^{2n} + \cdots \right\}$$

DW

3. $$\begin{aligned} K = \ln \frac{4}{k'} &+ \left(\frac{1}{2}\right)^2 \left(\ln \frac{4}{k'} - \frac{2}{1\cdot 2}\right) k'^2 + \left(\frac{1\cdot 3}{2\cdot 4}\right)^2 \left(\ln \frac{4}{k'} - \frac{2}{1\cdot 2} - \frac{2}{3\cdot 4}\right) k'^4 \\ &+ \left(\frac{1\cdot 3\cdot 5}{2\cdot 4\cdot 6}\right)^2 \left(\ln \frac{4}{k'} - \frac{2}{1\cdot 2} - \frac{2}{3\cdot 4} - \frac{2}{5\cdot 6}\right) k'^6 + \cdots \end{aligned}$$

DW

See also **8.197** 1 and **8.197** 2.

**8.114**

1.$^6$ $$E = \frac{\pi}{2} \left\{ 1 - \frac{1}{2^2} k^2 - \frac{1^2\cdot 3}{2^2\cdot 4^2} k^4 - \cdots - \left(\frac{(2n-1)!!}{2^n n!}\right)^2 \frac{k^{2n}}{2n-1} - \cdots \right\} = \frac{\pi}{2} F\left(-\frac{1}{2}, \frac{1}{2}; 1; k^2\right)$$

WH 518, FI II 487

2. $$E = \frac{(1+k')\pi}{4} \left\{ 1 + \frac{1}{2^2} \left(\frac{1-k'}{1+k'}\right)^2 + \frac{1^2}{2^2\cdot 4^2} \left(\frac{1-k'}{1+k'}\right)^4 + \cdots + \left(\frac{(2n-3)!!}{2^n n!}\right)^2 \left(\frac{1-k'}{1+k'}\right)^{2n} + \cdots \right\}$$

DW

3. $$\begin{aligned} E = 1 &+ \frac{1}{2} \left(\ln \frac{4}{k'} - \frac{1}{1\cdot 2}\right) k'^2 + \frac{1^2\cdot 3}{2^2\cdot 4} \left(\ln \frac{4}{k'} - \frac{2}{1\cdot 2} - \frac{1}{3\cdot 4}\right) k'^4 \\ &+ \frac{1^2\cdot 3^2\cdot 5}{2^2\cdot 4^2\cdot 6} \left(\ln \frac{4}{k'} - \frac{2}{1\cdot 2} - \frac{2}{3\cdot 4} - \frac{1}{5\cdot 6}\right) k'^6 + \cdots \end{aligned}$$

DW

**8.115** $$D = \pi \left\{ \frac{1}{1} \left(\frac{1}{2}\right)^2 + \frac{2}{3} \left(\frac{1\cdot 3}{2\cdot 4}\right)^2 k^2 + \cdots + \frac{n}{2n-1} \left[\frac{(2n-1)!!}{2^n n!}\right]^2 k^{2(n-1)} + \cdots \right\}$$ ZH 43(158)

**8.116** $$\int_0^{\frac{\pi}{2}} \frac{\sqrt{1-k^2 \sin^2 \varphi}}{1-n^2 \sin^2 \varphi} \, d\varphi = \sqrt{n'^2-k'^2} \left( \frac{\arccos \frac{1}{n'}}{n' \sqrt{n'^2-1}} + \mathbf{R} \right), \quad \text{where}$$ ZH 44(163)

$$\begin{aligned} \mathbf{R} = \frac{k'^2}{2} \left(p+\frac{1}{2}\right) \frac{1}{n'^3} &+ \frac{k'^4}{16} \left[ -1 + \left(p+\frac{1}{4}\right) \frac{1}{n'^3} \left(1+\frac{6}{n'^2}\right) \right] \\ &+ \frac{k'^6}{16} \left[ -\frac{7}{16} - \frac{1}{n'^2} + \left(p+\frac{1}{6}\right) \frac{1}{n'^3} \left(\frac{3}{8}+\frac{1}{n'^2}+\frac{5}{n'^4}\right) \right] \\ &+ \frac{15 k'^8}{256} \left[ -\frac{37}{144} - \frac{21}{40 n'^2} - \frac{1}{n'^4} + \left(p+\frac{1}{8}\right) \frac{1}{n'^3} \left(\frac{5}{24}+\frac{9}{20 n'^2}+\frac{1}{n'^4}+\frac{14}{3 n'^6}\right) \right] + \cdots, \end{aligned}$$

$$p = \ln \frac{4}{k'}, \quad k' = 4e^{-p}, \quad k'^2 = 1-k^2, \quad n'^2 = 1-n^2$$ ZH 44(163)
