ulong FUN_03772760(long *param_1,long *param_2)

{
  long lVar1;
  int *piVar2;
  long *plVar3;
  undefined1 uVar4;
  code *pcVar5;
  uint uVar6;
  uint uVar7;
  int iVar8;
  uint uVar9;
  ulong in_RAX;
  ulong uVar10;
  long lVar11;
  long lVar12;
  long lVar13;
  undefined7 uVar14;
  long *plVar15;
  undefined8 uStack_38;
  
  lVar11 = *param_1;
  uStack_38 = in_RAX;
  if ((ulong)*(uint *)((long)param_1 + 0x3c) < 3) {
    lVar13 = 2 - (ulong)*(uint *)((long)param_1 + 0x3c);
  }
  else {
    lVar13 = 1;
    if ((cRam0000000004917e18 != '\0') && (DAT_0464e279 == '\0')) {
      uStack_38 = in_RAX & 0xffffffffffffff;
      DAT_0464e279 = func_0x0371b810(&UNK_037aba34,&UNK_03bb2d22,0x208,0,(long)&uStack_38 + 7,
                                     &DAT_0464e279);
      if (uStack_38._7_1_ != '\0') {
        pcVar5 = (code *)swi(3);
        uVar10 = (*pcVar5)();
        return uVar10;
      }
    }
  }
  lVar12 = lVar13 * 0x2c0;
  lVar1 = lVar12 + lVar11;
  plVar15 = (long *)(lVar1 + 0x100);
  *param_2 = 0;
  LOCK();
  piVar2 = (int *)(lVar11 + 0x180 + lVar12);
  *piVar2 = *piVar2 + 1;
  UNLOCK();
  uVar14 = (undefined7)((ulong)lVar13 >> 8);
  uVar6 = *(uint *)(param_1 + 0x28);
  if (0 < (int)((int)param_1[0x20] - *(uint *)(param_1 + 0x28))) {
LAB_03772813:
    LOCK();
    uVar9 = *(uint *)(param_1 + 0x28);
    if (uVar6 == uVar9) {
      *(uint *)(param_1 + 0x28) = uVar6 + 1;
      uVar7 = uVar6;
    }
    else {
      uVar7 = uVar9;
    }
    UNLOCK();
    if (uVar6 != uVar9) goto code_r0x03772824;
    uVar9 = (uVar6 >> 3 ^ uVar6) & 7;
    uVar10 = (ulong)(uVar9 << 3 ^ uVar6 & 0xfff ^ uVar9);
    while( true ) {
      LOCK();
      lVar11 = param_1[uVar10 + 0x30];
      param_1[uVar10 + 0x30] = 0;
      UNLOCK();
      if (lVar11 != 0) break;
      do {
      } while (param_1[uVar10 + 0x30] == 0);
    }
    goto LAB_03772907;
  }
LAB_03772834:
  lVar13 = *(long *)(lVar11 + 0x398 + lVar12);
  iVar8 = *(int *)(lVar13 + 0x80) - *(uint *)(lVar13 + 0xc0);
  uVar6 = *(uint *)(lVar13 + 0xc0);
  do {
    if (iVar8 < 1) {
      if (*(char *)((long)param_1 + 0x13) == '\x02') {
        func_0x0376d6f0(plVar15,1);
        LOCK();
        *(int *)(lVar1 + 0x180) = *(int *)(lVar1 + 0x180) + -1;
        UNLOCK();
        uVar10 = 0;
      }
      else {
        LOCK();
        piVar2 = (int *)(lVar1 + 0x180);
        *piVar2 = *piVar2 + -1;
        UNLOCK();
        if ((*piVar2 != 0) ||
           ((uVar10 = CONCAT71(uVar14,1), *(int *)(lVar11 + 0x140 + lVar12) < 1 &&
            (lVar11 = *(long *)(lVar12 + lVar11 + 0x398),
            *(int *)(lVar11 + 0x80) - *(int *)(lVar11 + 0xc0) < 1)))) {
          uVar4 = *(undefined1 *)((long)param_1 + 0x15);
          *(undefined1 *)((long)param_1 + 0x15) = 1;
          lVar11 = func_0x00615ca0();
          func_0x0376d520((long)(int)param_1[7] * 0x60 + *plVar15);
          lVar13 = func_0x00615ca0();
          LOCK();
          param_1[9] = param_1[9] + (lVar13 - lVar11) / 1000;
          UNLOCK();
          *(undefined1 *)((long)param_1 + 0x15) = uVar4;
          uVar10 = CONCAT71((int7)((ulong)lVar11 >> 8),1);
        }
      }
LAB_03772921:
      return uVar10 & 0xffffffff;
    }
    LOCK();
    uVar9 = *(uint *)(lVar13 + 0xc0);
    if (uVar6 == uVar9) {
      *(uint *)(lVar13 + 0xc0) = uVar6 + 1;
      uVar7 = uVar6;
    }
    else {
      uVar7 = uVar9;
    }
    UNLOCK();
    if (uVar6 == uVar9) {
      uVar9 = (uVar6 >> 3 ^ uVar6) & 7;
      uVar10 = (ulong)(uVar9 << 3 ^ uVar6 & 0x7ffff ^ uVar9);
      while( true ) {
        LOCK();
        plVar3 = (long *)(lVar13 + 0x100 + uVar10 * 8);
        lVar11 = *plVar3;
        *plVar3 = 0;
        UNLOCK();
        if (lVar11 != 0) break;
        do {
        } while (*(long *)(lVar13 + 0x100 + uVar10 * 8) == 0);
      }
LAB_03772907:
      *param_2 = lVar11;
      LOCK();
      piVar2 = (int *)(lVar1 + 0x180);
      *piVar2 = *piVar2 + -1;
      UNLOCK();
      uVar10 = CONCAT71(uVar14,1);
      if (*piVar2 == 0) {
        func_0x0376d6f0(plVar15,0);
      }
      goto LAB_03772921;
    }
    iVar8 = *(int *)(lVar13 + 0x80) - uVar7;
    uVar6 = uVar7;
  } while( true );
code_r0x03772824:
  uVar6 = uVar7;
  if ((int)((int)param_1[0x20] - uVar7) < 1) goto LAB_03772834;
  goto LAB_03772813;
}
