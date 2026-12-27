long FUN_00eca910(long param_1,ulong param_2,long *param_3)

{
  undefined *puVar1;
  bool bVar2;
  long lVar3;
  ulong uVar4;
  long lVar5;
  long *plVar6;
  long lVar7;
  long *plVar8;
  undefined *puVar9;
  ulong uVar10;
  undefined1 *puVar11;
  long lVar12;
  undefined1 *puStack_d8;
  long lStack_d0;
  undefined1 auStack_c8 [16];
  long lStack_b8;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined *puStack_a8;
  undefined1 *puStack_a0;
  undefined8 uStack_98;
  undefined1 auStack_90 [16];
  undefined1 *puStack_80;
  undefined8 uStack_78;
  undefined1 auStack_70 [16];
  long lStack_60;
  undefined8 uStack_58;
  long lStack_48;
  long lStack_40;
  ulong uStack_38;
  
  lVar3 = func_0x00eca620();
  uStack_38 = param_2;
  if (*(char *)(param_1 + 0x1b4) == '\0') {
    lStack_40 = 0;
    if (param_3 == (long *)0x0) goto LAB_00ecaa8b;
  }
  else {
    lStack_40 = FUN_02349c10(param_1 + 0x538,*(undefined4 *)(param_2 + 0xd8));
    if (param_3 == (long *)0x0) {
LAB_00ecaa8b:
      lStack_48 = *(long *)(*(long *)(param_1 + 0x1c0) + (long)*(int *)(uStack_38 + 0xc0) * 0x10);
      bVar2 = false;
      param_2 = uStack_38;
      goto LAB_00ecac70;
    }
    if (lStack_40 == 0) {
      lStack_40 = 0;
      param_2 = uStack_38;
    }
    else {
      lVar5 = param_3[1];
      if ((lVar5 != 0) &&
         (plVar6 = (long *)*param_3,
         *(char *)((long)plVar6 + ((lVar5 << 0x20) + -0x100000000 >> 0x20)) != '\n')) {
        uVar10 = 0xf;
        if (plVar6 != param_3 + 2) {
          uVar10 = param_3[2];
        }
        if (uVar10 < lVar5 + 1U) {
          _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm
                    (param_3,lVar5,0,0,1);
          plVar6 = (long *)*param_3;
        }
        *(undefined1 *)((long)plVar6 + lVar5) = 10;
        param_3[1] = lVar5 + 1U;
        *(undefined1 *)(*param_3 + 1 + lVar5) = 0;
      }
      func_0x0234c5b0(&uStack_b0,param_1 + 0x538,*(undefined4 *)(uStack_38 + 0xd8),100000,2,
                      0xffffffff,0,0,0,0);
      param_2 = uStack_38;
      lVar5 = param_3[1];
      uVar10 = lVar5 + (long)puStack_a8;
      uVar4 = 0xf;
      if ((long *)*param_3 != param_3 + 2) {
        uVar4 = param_3[2];
      }
      if (uVar4 < uVar10) {
        _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0);
        param_2 = uStack_38;
      }
      else if (puStack_a8 != (undefined *)0x0) {
        puVar11 = (undefined1 *)(*param_3 + lVar5);
        if (puStack_a8 == (undefined *)0x1) {
          *puVar11 = *(undefined1 *)CONCAT44(uStack_ac,uStack_b0);
        }
        else {
          func_0x006168e0(puVar11,(undefined1 *)CONCAT44(uStack_ac,uStack_b0),puStack_a8);
        }
      }
      param_3[1] = uVar10;
      *(undefined1 *)(*param_3 + uVar10) = 0;
      if ((undefined1 **)CONCAT44(uStack_ac,uStack_b0) != &puStack_a0) {
        func_0x00615360();
      }
    }
  }
  lStack_48 = *(long *)(*(long *)(param_1 + 0x1c0) + (long)*(int *)(param_2 + 0xc0) * 0x10);
  bVar2 = true;
  if (lStack_48 != 0) {
    lVar5 = param_3[1];
    if ((lVar5 != 0) &&
       (plVar6 = (long *)*param_3,
       *(char *)((long)plVar6 + ((lVar5 << 0x20) + -0x100000000 >> 0x20)) != '\n')) {
      uVar10 = 0xf;
      if (plVar6 != param_3 + 2) {
        uVar10 = param_3[2];
      }
      if (uVar10 < lVar5 + 1U) {
        _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0,0,1);
        plVar6 = (long *)*param_3;
      }
      *(undefined1 *)((long)plVar6 + lVar5) = 10;
      param_3[1] = lVar5 + 1U;
      *(undefined1 *)(*param_3 + 1 + lVar5) = 0;
    }
    param_2 = uStack_38;
    func_0x025a6510(&puStack_d8,uStack_38);
    func_0x00ecfde0(&uStack_b0,&UNK_037fcbfd,&UNK_038f199b,&lStack_48,&UNK_037da10c,&puStack_d8);
    lVar5 = param_3[1];
    uVar10 = lVar5 + (long)puStack_a8;
    uVar4 = 0xf;
    if ((long *)*param_3 != param_3 + 2) {
      uVar4 = param_3[2];
    }
    if (uVar4 < uVar10) {
      _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0);
    }
    else if (puStack_a8 != (undefined *)0x0) {
      puVar11 = (undefined1 *)(*param_3 + lVar5);
      if (puStack_a8 == (undefined *)0x1) {
        *puVar11 = *(undefined1 *)CONCAT44(uStack_ac,uStack_b0);
      }
      else {
        func_0x006168e0(puVar11,(undefined1 *)CONCAT44(uStack_ac,uStack_b0),puStack_a8);
      }
    }
    param_3[1] = uVar10;
    *(undefined1 *)(*param_3 + uVar10) = 0;
    if ((undefined1 **)CONCAT44(uStack_ac,uStack_b0) != &puStack_a0) {
      func_0x00615360();
    }
    if (puStack_d8 != auStack_c8) {
      func_0x00615360();
    }
  }
LAB_00ecac70:
  param_1 = param_1 + 0x538;
  lVar5 = FUN_02349c10(param_1,*(undefined4 *)(param_2 + 0xdc));
  lStack_b8 = 0;
  if (-1 < lVar5 + 100000) {
    lStack_b8 = lVar5 + 100000;
  }
  if ((bVar2) && (lStack_b8 != 100000)) {
    lVar5 = param_3[1];
    if (lVar5 != 0) {
      plVar6 = (long *)*param_3;
      if (*(char *)((long)plVar6 + ((lVar5 << 0x20) + -0x100000000 >> 0x20)) != '\n') {
        uVar10 = 0xf;
        if (plVar6 != param_3 + 2) {
          uVar10 = param_3[2];
        }
        if (uVar10 < lVar5 + 1U) {
          _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm
                    (param_3,lVar5,0,0,1);
          plVar6 = (long *)*param_3;
        }
        *(undefined1 *)((long)plVar6 + lVar5) = 10;
        param_3[1] = lVar5 + 1U;
        *(undefined1 *)(*param_3 + 1 + lVar5) = 0;
        param_2 = uStack_38;
      }
    }
    func_0x0234c5b0(&uStack_b0,param_1,*(undefined4 *)(param_2 + 0xdc),100000,2,0xffffffff,0,0,0,0);
    lVar5 = param_3[1];
    uVar10 = lVar5 + (long)puStack_a8;
    uVar4 = 0xf;
    if ((long *)*param_3 != param_3 + 2) {
      uVar4 = param_3[2];
    }
    if (uVar4 < uVar10) {
      _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0);
    }
    else if (puStack_a8 != (undefined *)0x0) {
      puVar11 = (undefined1 *)(*param_3 + lVar5);
      if (puStack_a8 == (undefined *)0x1) {
        *puVar11 = *(undefined1 *)CONCAT44(uStack_ac,uStack_b0);
      }
      else {
        func_0x006168e0(puVar11,(undefined1 *)CONCAT44(uStack_ac,uStack_b0),puStack_a8);
      }
    }
    param_3[1] = uVar10;
    *(undefined1 *)(*param_3 + uVar10) = 0;
    if ((undefined1 **)CONCAT44(uStack_ac,uStack_b0) != &puStack_a0) {
      func_0x00615360();
    }
  }
  lVar5 = lStack_b8;
  lVar7 = FUN_02349c10(param_1,0x223);
  lVar12 = 0;
  if (-1 < lVar7 + 100000) {
    lVar12 = lVar7 + 100000;
  }
  if ((bool)(bVar2 & lVar12 != 100000)) {
    func_0x0375a0a0(param_3,2);
    uStack_98 = 0;
    auStack_90[0] = 0;
    uStack_78 = 0;
    auStack_70[0] = 0;
    uStack_58 = 0;
    puStack_a8 = &UNK_039b789c;
    uStack_b0 = 9;
    puStack_a0 = auStack_90;
    puStack_80 = auStack_70;
    lStack_60 = lVar12;
    func_0x03001170(&puStack_d8,&UNK_037fcc1a,&uStack_b0,1);
    if (puStack_80 != auStack_70) {
      func_0x00615360();
    }
    if (puStack_a0 != auStack_90) {
      func_0x00615360();
    }
    lVar5 = param_3[1];
    uVar10 = lVar5 + lStack_d0;
    plVar6 = param_3 + 2;
    uVar4 = 0xf;
    if ((long *)*param_3 != plVar6) {
      uVar4 = param_3[2];
    }
    if (uVar4 < uVar10) {
      _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0);
    }
    else if (lStack_d0 != 0) {
      puVar11 = (undefined1 *)(*param_3 + lVar5);
      if (lStack_d0 == 1) {
        *puVar11 = *puStack_d8;
      }
      else {
        func_0x006168e0(puVar11,puStack_d8,lStack_d0);
      }
    }
    param_3[1] = uVar10;
    *(undefined1 *)(*param_3 + uVar10) = 0;
    if (puStack_d8 != auStack_c8) {
      func_0x00615360();
    }
    lVar5 = param_3[1];
    if ((lVar5 != 0) &&
       (plVar8 = (long *)*param_3,
       *(char *)((long)plVar8 + ((lVar5 << 0x20) + -0x100000000 >> 0x20)) != '\n')) {
      uVar10 = lVar5 + 1;
      uVar4 = 0xf;
      if (plVar8 != plVar6) {
        uVar4 = param_3[2];
      }
      if (uVar4 < uVar10) {
        uStack_38 = uVar10;
        _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0,0,1);
        plVar8 = (long *)*param_3;
        uVar10 = uStack_38;
      }
      *(undefined1 *)((long)plVar8 + lVar5) = 10;
      param_3[1] = uVar10;
      *(undefined1 *)(*param_3 + 1 + lVar5) = 0;
    }
    func_0x0234c5b0(&uStack_b0,param_1,0x223,100000,2,0xffffffff,0,0,0,0);
    lVar5 = param_3[1];
    puVar1 = puStack_a8 + lVar5;
    puVar9 = (undefined *)0xf;
    if ((long *)*param_3 != plVar6) {
      puVar9 = (undefined *)param_3[2];
    }
    if (puVar9 < puVar1) {
      _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_mutateEmmPKcm(param_3,lVar5,0);
    }
    else if (puStack_a8 != (undefined *)0x0) {
      puVar11 = (undefined1 *)(*param_3 + lVar5);
      if (puStack_a8 == (undefined *)0x1) {
        *puVar11 = *(undefined1 *)CONCAT44(uStack_ac,uStack_b0);
      }
      else {
        func_0x006168e0(puVar11,(undefined1 *)CONCAT44(uStack_ac,uStack_b0),puStack_a8);
      }
    }
    param_3[1] = (long)puVar1;
    puVar1[*param_3] = 0;
    if ((undefined1 **)CONCAT44(uStack_ac,uStack_b0) != &puStack_a0) {
      func_0x00615360();
    }
    lVar5 = lStack_b8;
  }
  return ((((lStack_40 + lVar3 + lStack_48) * lVar5) / 100000) * lVar12) / 100000;
}
