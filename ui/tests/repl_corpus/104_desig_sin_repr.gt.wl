Print["V:", Sin[k] > 0 /. k -> Pi/6];
r = Check[Solve[Sin[k] > 0, k], "REFUSED"];
Print["C:", r];
