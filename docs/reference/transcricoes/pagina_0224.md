# Rational functions of sine and cosine
**175** ... **2.561**

**2.559**

1. $$\int \frac{dx}{[a\,(1+\cos x)+c\sin x]^2} = \frac{1}{c^3}\left[\frac{c\,(a\sin x - c\cos x)}{a\,(1+\cos x)+c\sin x} - a\ln\left(a+c\tan\frac{x}{2}\right)\right]$$

2. $$\begin{aligned} \int \frac{A+B\cos x+C\sin x}{(a_1+b_1\cos x+c_1\sin x)\,(a_2+b_2\cos x+c_2\sin x)}\,dx \\ = A_0\ln\frac{a_1+b_1\cos x+c_1\sin x}{a_2+b_2\cos x+c+2\sin x} + A_1\int \frac{dx}{a_1+b_1\cos x+c_1\sin x} + A_2\int \frac{dx}{a_2+b_2\cos x+c_2\sin x} \end{aligned}$$

(see **2.558 4**) GU (331)(19)

where

$$A_0 = \frac{\begin{vmatrix} A & B & C \\ a_1 & b_1 & c_1 \\ a_2 & b_2 & c_2 \end{vmatrix}}{\begin{vmatrix} a_1 & b_1 \\ a_2 & b_2 \end{vmatrix}^2 - \begin{vmatrix} b_1 & c_1 \\ b_2 & c_2 \end{vmatrix}^2 + \begin{vmatrix} c_1 & a_1 \\ c_2 & a_2 \end{vmatrix}^2},$$

$$A_1 = \frac{\begin{vmatrix} \begin{vmatrix} B & C \\ b_1 & c_1 \end{vmatrix} & \begin{vmatrix} A & C \\ a_1 & c_1 \end{vmatrix} & \begin{vmatrix} B & A \\ b_1 & a_1 \end{vmatrix} \\ a_1 & b_1 & c_1 \\ a_2 & b_2 & c_2 \end{vmatrix}}{\begin{vmatrix} a_1 & b_1 \\ a_2 & b_2 \end{vmatrix}^2 - \begin{vmatrix} b_1 & c_1 \\ b_2 & c_2 \end{vmatrix}^2 + \begin{vmatrix} c_1 & a_1 \\ c_2 & a_2 \end{vmatrix}^2},$$

$$A_2 = \frac{\begin{vmatrix} \begin{vmatrix} C & B \\ c_2 & b_2 \end{vmatrix} & \begin{vmatrix} C & A \\ c_2 & a_2 \end{vmatrix} & \begin{vmatrix} A & B \\ a_2 & b_2 \end{vmatrix} \\ a_1 & b_1 & c_1 \\ a_2 & b_2 & c_2 \end{vmatrix}}{\begin{vmatrix} a_1 & b_1 \\ a_2 & b_2 \end{vmatrix}^2 - \begin{vmatrix} b_1 & c_1 \\ b_2 & c_2 \end{vmatrix}^2 + \begin{vmatrix} c_1 & a_1 \\ c_2 & a_2 \end{vmatrix}^2},$$

$$\left[\begin{vmatrix} a_1 & b_1 \\ a_2 & b_2 \end{vmatrix}^2 + \begin{vmatrix} c_1 & a_1 \\ c_2 & a_2 \end{vmatrix}^2 \neq \begin{vmatrix} b_1 & c_1 \\ b_2 & c_2 \end{vmatrix}^2\right]$$

3. $$\begin{aligned} \int \frac{A\cos^2 x + 2B\sin x\cos x + C\sin^2 x}{a\cos^2 x + 2b\sin x\cos x + c\sin^2 x}\,dx \\ = \frac{1}{4b^2+(a-c)^2}\Bigg\{ [4Bb+(A-C)(a-c)]x + [(A-C)b - B(a-c)] \\ \times\ \ln\left(a\cos^2 x + 2b\sin x\cos x + c\sin^2 x\right) \\ +\ \left[2(A+C)b^2 - 2Bb(a+c) + (aC-Ac)(a-c)\right] f(x) \Bigg\} \end{aligned}$$

where

GU (331)(24)

$$\begin{aligned} f(x) &= \frac{1}{2\sqrt{b^2-ac}}\,\ln\frac{c\tan x + b - \sqrt{b^2-ac}}{c\tan x + b + \sqrt{b^2-ac}} \quad\quad [b^2 > ac] \\ &= \frac{1}{\sqrt{ac-b^2}}\,\arctan\frac{c\tan x + b}{\sqrt{ac-b^2}} \quad\quad [b^2 < ac] \\ &= -\frac{1}{c\tan x + b} \quad\quad [b^2 = ac] \end{aligned}$$

**2.561**

1. $$\int \frac{(A+B\sin x)\,dx}{\sin x\,(a+b\sin x)} = \frac{A}{a}\ln\tan\frac{x}{2} + \frac{Ba-Ab}{a}\int \frac{dx}{a+b\sin x}$$

(see **2.551 3**) TI (348)
