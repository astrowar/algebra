# Elliptic Integrals and Functions
**624** ... **5.132**

2. $$\begin{aligned} \int \operatorname{cn}^{m}u\,du &= \frac{1}{(m+1)k'^{2}} \Biggl[ -\operatorname{cn}^{m+1}u \operatorname{sn} u \operatorname{dn} u \\ &\quad + (m+2)(1-2k^{2}) \int \operatorname{cn}^{m+2}u\,du + (m+3)k^{2} \int \operatorname{cn}^{m+4}u\,du \Biggr] \end{aligned}$$

PE (568)

3. $$\begin{aligned} \int \operatorname{dn}^{m}u\,du &= \frac{1}{(m+1)k'^{2}} \Biggl[ k^{2} \operatorname{dn}^{m+1}u \operatorname{sn} u \operatorname{cn} u \\ &\quad + (m+2)(2-k^{2}) \int \operatorname{dn}^{m+2}u\,du - (m+3) \int \operatorname{dn}^{m+4}u\,du \Biggr] \end{aligned}$$

PE (569)

By using formulas **5.131**, we can reduce the integrals (for $m \neq 1$) $\int \operatorname{sn}^{m}u\,du$, $\int \operatorname{cn}^{m}u\,du$, and $\int \operatorname{dn}^{m}u\,du$ to the integrals **5.132**, **5.133** and **5.134**.

**5.132**

1. $$\begin{aligned} \int \frac{du}{\operatorname{sn} u} &= \ln \frac{\operatorname{sn} u}{\operatorname{cn} u + \operatorname{dn} u} \\ &= \ln \frac{\operatorname{dn} u - \operatorname{cn} u}{\operatorname{sn} u} \end{aligned}$$

H 87(164)

SI 266(4)

2. $$\int \frac{du}{\operatorname{cn} u} = \frac{1}{k'} \ln \frac{k' \operatorname{sn} u + \operatorname{dn} u}{\operatorname{cn} u}$$

SI 266(5)

3. $$\begin{aligned} \int \frac{du}{\operatorname{dn} u} &= \frac{1}{k'} \arctan \frac{k' \operatorname{sn} u - \operatorname{cn} u}{k' \operatorname{sn} u + \operatorname{cn} u} \\ &= \frac{1}{k'} \arccos \frac{\operatorname{cn} u}{\operatorname{dn} u} \\ &= \frac{1}{ik'} \ln \frac{\operatorname{cn} u + ik' \operatorname{sn} u}{\operatorname{dn} u} \\ &= \frac{1}{k'} \arcsin \frac{k' \operatorname{sn} u}{\operatorname{dn} u} \end{aligned}$$

H 88(166)

JA

SI 266(6)

JA

**5.133**

1. $$\begin{aligned} \int \operatorname{sn} u\,du &= \frac{1}{k} \ln \left( \operatorname{dn} u - k \operatorname{cn} u \right) \\ &= \frac{1}{k} \operatorname{arccosh} \frac{\operatorname{dn} u - k^{2} \operatorname{cn} u}{1-k^{2}} \\ &= \frac{1}{k} \operatorname{arcsinh} \left( k \frac{\operatorname{dn} u - \operatorname{cn} u}{1-k^{2}} \right); \\ &= -\frac{1}{k} \ln \left( \operatorname{dn} u + k \operatorname{cn} u \right) \end{aligned}$$

H 87(161)

JA

JA

SI 365(1)

2. $$\begin{aligned} \int \operatorname{cn} u\,du &= \frac{1}{k} \arccos \left( \operatorname{dn} u \right); \\ &= \frac{i}{k} \ln \left( \operatorname{dn} u - ik \operatorname{sn} u \right); \\ &= \frac{1}{k} \arcsin \left( k \operatorname{sn} u \right) \end{aligned}$$

H 87(162)

SI 265(2)a, ZH 87(162)

JA
