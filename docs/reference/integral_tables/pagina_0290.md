# Arcsines and arccosines
**241** ... **2.813**

2. $$\begin{aligned} \int \operatorname{arccosh} \frac { x } { a } \, d x &= x \operatorname{arccosh} \frac { x } { a } - \sqrt { x ^ { 2 } - a ^ { 2 } } & \left[ \operatorname{arccosh} \frac { x } { a } > 0 \right] \\ &= x \operatorname{arccosh} \frac { x } { a } + \sqrt { x ^ { 2 } - a ^ { 2 } } & \left[ \operatorname{arccosh} \frac { x } { a } < 0 \right] \end{aligned}$$ DW

3. $$\int \operatorname{arctanh} \frac { x } { a } \, d x = x \operatorname{arctanh} \frac { x } { a } + \frac { a } { 2 } \ln \left( a ^ { 2 } - x ^ { 2 } \right)$$ DW

4. $$\int \operatorname{arccoth} \frac { x } { a } \, d x = x \operatorname{arccoth} \frac { x } { a } + \frac { a } { 2 } \ln \left( x ^ { 2 } - a ^ { 2 } \right)$$ DW

**2.742**

1. $$\int x \operatorname{arcsinh} \frac { x } { a } \, d x = \left( \frac { x ^ { 2 } } { 2 } + \frac { a ^ { 2 } } { 4 } \right) \operatorname{arcsinh} \frac { x } { a } - \frac { x } { 4 } \sqrt { x ^ { 2 } + a ^ { 2 } }$$ DW

2. $$\begin{aligned} \int x \operatorname{arccosh} \frac { x } { a } \, d x &= \left( \frac { x ^ { 2 } } { 2 } - \frac { a ^ { 2 } } { 4 } \right) \operatorname{arccosh} \frac { x } { a } - \frac { x } { 4 } \sqrt { x ^ { 2 } - a ^ { 2 } } & \left[ \operatorname{arccosh} \frac { x } { a } > 0 \right] \\ &= \left( \frac { x ^ { 2 } } { 2 } - \frac { a ^ { 2 } } { 4 } \right) \operatorname{arccosh} \frac { x } { a } + \frac { x } { 4 } \sqrt { x ^ { 2 } - a ^ { 2 } } & \left[ \operatorname{arccosh} \frac { x } { a } < 0 \right] \end{aligned}$$ DW

## 2.8 Inverse Trigonometric Functions

### 2.81 Arcsines and arccosines

**2.811** $$\begin{aligned} \int \left( \arcsin \frac { x } { a } \right) ^ { n } \, d x &= x \sum _ { k = 0 } ^ { \lfloor n / 2 \rfloor } ( - 1 ) ^ { k } \binom { n } { 2 k } \cdot ( 2 k ) ! \left( \arcsin \frac { x } { a } \right) ^ { n - 2 k } \\ &\quad + \sqrt { a ^ { 2 } - x ^ { 2 } } \sum _ { k = 1 } ^ { \lfloor ( n + 1 ) / 2 \rfloor } ( - 1 ) ^ { k - 1 } \binom { n } { 2 k - 1 } \cdot ( 2 k - 1 ) ! \left( \arcsin \frac { x } { a } \right) ^ { n - 2 k + 1 } \end{aligned}$$

**2.812** $$\begin{aligned} \int \left( \operatorname { a r c c o s } { \frac { x } { a } } \right) ^ { n } \, d x &= x \sum _ { k = 0 } ^ { \lfloor n / 2 \rfloor } ( - 1 ) ^ { k } \binom { n } { 2 k } \cdot ( 2 k ) ! \left( \operatorname { a r c c o s } { \frac { x } { a } } \right) ^ { n - 2 k } \\ &\quad + \sqrt { a ^ { 2 } - x ^ { 2 } } \sum _ { k = 1 } ^ { \lfloor ( n + 1 ) / 2 \rfloor } ( - 1 ) ^ { k } \binom { n } { 2 k - 1 } \cdot ( 2 k - 1 ) ! \left( \operatorname { a r c c o s } { \frac { x } { a } } \right) ^ { n - 2 k + 1 } \end{aligned}$$

**2.813**

1.$^{11}$ $$\int \arcsin \frac { x } { a } \, d x = \operatorname { s i g n } ( a ) \left[ x \arcsin \frac { x } { | a | } + \sqrt { a ^ { 2 } - x ^ { 2 } } \right]$$

2.$^{9}$ $$\int \left( \arcsin \frac { x } { a } \right) ^ { 2 } \, d x = x \left( \arcsin \frac { x } { | a | } \right) ^ { 2 } + 2 \sqrt { a ^ { 2 } - x ^ { 2 } } \arcsin \frac { x } { | a | } - 2 x$$

3. $$\begin{aligned} \int \left( \arcsin \frac { x } { a } \right) ^ { 3 } \, d x &= \operatorname { s i g n } ( a ) \left[ x \left( \arcsin \frac { x } { | a | } \right) ^ { 3 } + 3 \sqrt { a ^ { 2 } - x ^ { 2 } } \left( \arcsin \frac { x } { | a | } \right) ^ { 2 } \right. \\ &\quad \left. - 6 x \arcsin \frac { x } { | a | } - 6 \sqrt { a ^ { 2 } - x ^ { 2 } } \right] \end{aligned}$$
