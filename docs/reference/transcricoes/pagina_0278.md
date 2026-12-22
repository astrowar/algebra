# Trigonometric functions and exponentials
**229** ... **2.666**

2. $$\begin{aligned} \int e^{ax} \sin^2 bx \, dx &= \frac{e^{ax} \sin bx\, (a \sin bx - 2b \cos bx)}{4b^2 + a^2} + \frac{2b^2 e^{ax}}{(4b^2 + a^2)\, a} \\ &= \frac{e^{ax}}{2a} - \frac{e^{ax}}{a^2 + 4b^2} \left( \frac{a}{2} \cos 2bx + b \sin 2bx \right) \end{aligned}$$

3. $$\int e^{ax} \cos bx \, dx = \frac{e^{ax} (a \cos bx + b \sin bx)}{a^2 + b^2}$$

4. $$\begin{aligned} \int e^{ax} \cos^2 bx \, dx &= \frac{e^{ax} \cos bx\, (a \cos bx + 2b \sin bx)}{4b^2 + a^2} + \frac{2b^2 e^{ax}}{(4b^2 + a^2)\, a} \\ &= \frac{e^{ax}}{2a} + \frac{e^{ax}}{a^2 + 4b^2} \left( \frac{a}{2} \cos 2bx + b \sin 2bx \right) \end{aligned}$$

**2.664**

1. $$\int e^{ax} \sin bx \cos cx \, dx = \frac{e^{ax}}{2} \left[ \frac{a \sin (b+c)x - (b+c) \cos (b+c)x}{a^2 + (b+c)^2} \right. \\ \left. + \frac{a \sin (b-c)x - (b-c) \cos (b-c)x}{a^2 + (b-c)^2} \right]$$

GU (334)(6b)

2. $$\int e^{ax} \sin^2 bx \cos cx \, dx = \frac{e^{ax}}{4} \left[ 2\frac{a \cos cx + c \sin cx}{a^2 + c^2} - \frac{a \cos (2b+c)x + (2b+c) \sin (2b+c)x}{a^2 + (2b+c)^2} \right. \\ \left. - \frac{a \cos (2b-c)x + (2b-c) \sin (2b-c)x}{a^2 + (2b-c)^2} \right]$$

GU (334)(6c)

3. $$\int e^{ax} \sin bx \cos^2 cx \, dx = \frac{e^{ax}}{4} \left[ 2\frac{a \sin bx - b \cos bx}{a^2 + b^2} + \frac{a \sin (b+2c)x - (b+2c) \cos (b+2c)x}{a^2 + (b+2c)^2} \right. \\ \left. + \frac{a \sin (b-2c)x - (b-2c) \cos (b-2c)x}{a^2 + (b-2c)^2} \right]$$

GU (334)(6d)

**2.665**

1. $$\int \frac{e^{ax} \, dx}{\sin^p bx} = -\frac{e^{ax} [\,a \sin bx + (p-2) b \cos bx\,]}{(p-1)(p-2) b^2 \sin^{p-1} bx} + \frac{a^2 + (p-2)^2 b^2}{(p-1)(p-2) b^2} \int \frac{e^{ax} \, dx}{\sin^{p-2} bx}$$

TI (530)a

2. $$\int \frac{e^{ax} \, dx}{\cos^p bx} = -\frac{e^{ax} [\,a \cos bx - (p-2) b \sin bx\,]}{(p-1)(p-2) b^2 \cos^{p-1} bx} + \frac{a^2 + (p-2)^2 b^2}{(p-1)(p-2) b^2} \int \frac{e^{ax} \, dx}{\cos^{p-2} bx}$$

TI (529)a

By successive applications of formulas **2.665** for $p$ a natural number, we obtain integrals of the form $\int \frac{e^{ax} \, dx}{\sin bx}$, $\int \frac{e^{ax} \, dx}{\sin^2 bx}$, $\int \frac{e^{ax} \, dx}{\cos bx}$, $\int \frac{e^{ax} \, dx}{\cos^2 bx}$, which are not expressible in terms of a finite combination of elementary functions.

**2.666**

1. $$\int e^{ax} \tan^p x \, dx = \frac{e^{ax}}{p-1} \tan^{p-1} x - \frac{a}{p-1} \int e^{ax} \tan^{p-1} x \, dx - \int e^{ax} \tan^{p-2} x \, dx$$

TI (527)

2. $$\int e^{ax} \cot^p x \, dx = -\frac{e^{ax} \cot^{p-1} x}{p-1} + \frac{a}{p-1} \int e^{ax} \cot^{p-1} x \, dx - \int e^{ax} \cot^{p-2} x \, dx$$

TI (528)

3. $$\int e^{ax} \tan x \, dx = \frac{e^{ax} \tan x}{a} - \frac{1}{a} \int \frac{e^{ax} \, dx}{\cos^2 x}$$

(see remark following **2.665**)
