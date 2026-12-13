# Rational functions of hyperbolic functions
**129** ... **2.452**

4. $$\int \frac{dx}{a + b \cosh x + c \sinh x}$$
$$=\frac{2}{\sqrt{b^2 - a^2 - c^2}} \arctan \frac{(b - a) \tanh \frac{x}{2} + c}{\sqrt{b^2 - a^2 - c^2}} \qquad \left[ b^2 > a^2 + c^2 \ \text{and}\ a \neq b \right]$$
$$=\frac{1}{\sqrt{a^2 - b^2 + c^2}} \ln \frac{(a - b) \tanh \frac{x}{2} - c + \sqrt{a^2 - b^2 + c^2}}{(a - b) \tanh \frac{x}{2} - c - \sqrt{a^2 - b^2 + c^2}} \qquad \left[ b^2 < a^2 + c^2 \ \text{and}\ a \neq b \right]$$
$$=\frac{1}{c} \ln \left( a + c \tanh \frac{x}{2} \right) \qquad \left[ a = b \ \text{and}\ c \neq 0 \right]$$
$$=\frac{2}{(a - b) \tanh \frac{x}{2} + c} \qquad \left[ b^2 = a^2 + c^2 \right]$$

GU (351)(18)

**2.452**

1. $$\int \frac{A + B \cosh x + C \sinh x}{(a_1 + b_1 \cosh x + c_1 \sinh x)(a_2 + b_2 \cosh x + c_2 \sinh x)} \, dx$$
$$= A_0 \ln \frac{a_1 + b_1 \cosh x + c_1 \sinh x}{a_2 + b_2 \cosh x + c_2 \sinh x} + A_1 \int \frac{dx}{a_1 + b_1 \cosh x + c_1 \sinh x} + A_2 \int \frac{dx}{a_2 + b_2 \cosh x + c_2 \sinh x}$$

where

GU (351)(19)

$$A_0 = \frac{\left| \begin{array}{ccc} a_1 & b_1 & c_1 \\ A & B & C \\ a_2 & b_2 & c_2 \end{array} \right|}{\left| \begin{array}{cc} a_1 & b_1 \\ a_2 & b_2 \end{array} \right|^2 + \left| \begin{array}{cc} b_1 & c_1 \\ b_2 & c_2 \end{array} \right|^2 - \left| \begin{array}{cc} c_1 & a_1 \\ c_2 & a_2 \end{array} \right|^2} \qquad A_1 = \frac{\left| \begin{array}{ccc} a_1 & b_1 & c_1 \\ \left| \begin{array}{cc} b_1 & c_1 \\ B & C \end{array} \right| & \left| \begin{array}{cc} c_1 & a_1 \\ C & A \end{array} \right| & \left| \begin{array}{cc} a_1 & b_1 \\ A & B \end{array} \right| \\ a_2 & b_2 & c_2 \end{array} \right|}{\left| \begin{array}{cc} a_1 & b_1 \\ a_2 & b_2 \end{array} \right|^2 + \left| \begin{array}{cc} b_1 & c_1 \\ b_2 & c_2 \end{array} \right|^2 - \left| \begin{array}{cc} c_1 & a_1 \\ c_2 & a_2 \end{array} \right|^2},$$

$$A_2 = \frac{\left| \begin{array}{ccc} a_1 & b_1 & c_1 \\ \left| \begin{array}{cc} C & B \\ c_2 & b_2 \end{array} \right| & \left| \begin{array}{cc} C & A \\ c_2 & a_2 \end{array} \right| & \left| \begin{array}{cc} B & A \\ b_2 & a_2 \end{array} \right| \\ a_2 & b_2 & c_2 \end{array} \right|}{\left| \begin{array}{cc} a_1 & b_1 \\ a_2 & b_2 \end{array} \right|^2 + \left| \begin{array}{cc} b_1 & c_1 \\ b_2 & c_2 \end{array} \right|^2 - \left| \begin{array}{cc} c_1 & a_1 \\ c_2 & a_2 \end{array} \right|^2}, \qquad \left[ \left| \begin{array}{cc} a_1 & b_1 \\ a_2 & b_2 \end{array} \right|^2 + \left| \begin{array}{cc} b_1 & c_1 \\ b_2 & c_2 \end{array} \right|^2 \neq \left| \begin{array}{cc} c_1 & a_1 \\ c_2 & a_2 \end{array} \right|^2 \right].$$

2. $$\int \frac{A \cosh^2 x + 2B \sinh x \cosh x + C \sinh^2 x}{a \cosh^2 x + 2b \sinh x \cosh x + c \sinh^2 x} \, dx$$
$$=\frac{1}{4b^2 - (a + c)^2} \begin{cases} [4Bb - (A + C)(a + c)]x \\ + \left[ (A + C)b - B(a + c) \right] \ln \left( a \cosh^2 x + 2b \sinh x \cosh x + c \sinh^2 x \right) \\ + \left[ 2(A - C)b^2 - 2Bb(a - c) + (Ca - Ac)(a + c) \right] f(x) \end{cases}$$
