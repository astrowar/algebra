  // --- passo 2: trinceta circle/fnparlin/logratio (formas novas medidas na variante trifuse) ---
  check_dump(primitiva("1/(2*x+1)"),
             "add(mul(1/2,log(add(1/2,x))),C)",
             "fusao-trinceta/rat004: forma pós-fusão (½log(2x+1)−½log(x+½)=const: D(diff)=0 provado)");
  check_dump(primitiva("1/(3*x-2)"),
             "add(mul(1/3,log(add(-2/3,x))),C)",
             "fusao-trinceta/rat005: forma pós-fusão (equivalente-até-constante provado)");
  check_dump(primitiva("2*x/(x^2-9)"),
             "add(add(log(add(-3,x)),log(add(3,x))),C)",
             "fusao-trinceta/rat045: forma pós-fusão log(x²−9)=log(x−3)+log(x+3) até constante (D(diff)=0 provado)");
  check_dump(primitiva("log(3*x+2)"),
             "add(add(mul(log(add(2,mul(3,x))),x),add(mul(-1,x),mul(2/3,log(add(2/3,x))))),C)",
             "fusao-trinceta/log004: forma pós-fusão (equivalente-até-constante provado)");
  check_dump(primitiva("x^2/(x^3+1)"),
             "add(add(mul(1/3,log(add(1,x))),mul(1/3,log(add(1,mul(-1,x),pow(x,2))))),C)",
             "fusao-trinceta/rat038: forma pós-fusão por parciais (x³+1=(x+1)(x²−x+1); D(diff)=0 provado)");