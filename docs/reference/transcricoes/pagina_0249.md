# Trigonometric Functions
**200** ... **2.591**

2. $$\int \frac{c + \tan x}{\Delta} \, dx = c F(x, k) + \frac{1}{2k'} \ln \frac{\Delta + k'}{\Delta - k'}$$

3. $$\int \frac{(c + \tan x)^2}{\Delta} \, dx = \frac{1}{k'^2} \tan x \Delta + c^2 F(x, k) - \frac{1}{k'^2} E(x, k) + \frac{c}{k'} \ln \frac{\Delta + k'}{\Delta - k'}$$

4. $$\begin{aligned} \int \frac{dx}{(c + \tan x) \Delta} = \frac{c}{1 + c^2} F(x, k) &+ \frac{1}{c (1 + c^2)} \Pi \left( x, -\frac{1 + c^2}{c^2}, k \right) \\ &- \int \frac{\sin x \cos x \, dx}{[c^2 - (1 + c^2) \sin^2 x] \Delta}, \end{aligned}$$

where

5. $$\int \frac{\sin x \cos x \, dx}{[c^2 - (1 + c^2) \sin^2 x] \Delta} = \frac{1}{2 \sqrt{(1 + c^2)(1 + c^2 k'^2)}} \ln \frac{\sqrt{1 + c^2 k'^2} + \sqrt{1 + c^2} \Delta}{\sqrt{1 + c^2 k'^2} - \sqrt{1 + c^2} \Delta}$$

**2.591**

1. $$\begin{aligned} \int \frac{dx}{(c + \tan x)^n \Delta} = \frac{1}{(n - 1)(1 + c^2)(1 + k'^2 c^2)} &\left[ -\frac{\Delta}{(c + \tan x)^{n-1} \cos^2 x} \right. \\ &+ (2n - 3) c \left( 1 + k'^2 + 2c^2 k'^2 \right) \int \frac{dx}{(c + \tan x)^{n-1} \Delta} \\ &- (n - 2) \left( 1 + k'^2 + 6c^2 k'^2 \right) \int \frac{dx}{(c + \tan x)^{n-2} \Delta} \\ &\left. + (4n - 10) c k'^2 \int \frac{dx}{(c + \tan x)^{n-3} \Delta} - (n - 3) k'^2 \int \frac{dx}{(c + \tan x)^{n-4} \Delta} \right] \end{aligned}$$

This integral can be reduced to the integrals:

2. $$\begin{aligned} \int \frac{dx}{(c + \tan x)^2 \Delta} = \frac{1}{(1 + c^2)(1 + k'^2 c^2)} &\left[ \frac{-\Delta}{(c + \tan x) \cos^2 x} \right. \\ &+ c \left( 1 + k'^2 + 2c^2 k'^2 \right) \int \frac{dx}{(c + \tan x) \Delta} \\ &\left. - 2c k'^2 \int \frac{c + \tan x}{\Delta} dx + k'^2 \int \frac{(c + \tan x)^2}{\Delta} dx \right] \end{aligned}$$

(see **2.589** 2, 3, 4)

3. $$\begin{aligned} \int \frac{dx}{(c + \tan x)^3 \Delta} = \frac{1}{2(1 + c^2)(1 + k'^2 c^2)} &\left[ \frac{-\Delta}{(c + \tan x)^2 \cos^2 x} \right. \\ &+ 3c \left( 1 + k'^2 + 2c^2 k'^2 \right) \int \frac{dx}{(c + \tan x)^2 \Delta} \\ &\left. - \left( 1 + k'^2 + 6c^2 k'^2 \right) \int \frac{dx}{(c + \tan x) \Delta} + 2c k'^2 F(x, k) \right] \end{aligned}$$

(see **2.591** 2 and **2.589** 4)
