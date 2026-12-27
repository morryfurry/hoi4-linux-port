/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_037058b0(long param_1)

{
  long *plVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  undefined4 uVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  long lVar9;
  byte *pbVar10;
  ulong uVar11;
  ulong *puVar12;
  undefined8 *puVar13;
  byte bVar14;
  byte bVar15;
  long lVar16;
  long lVar17;
  char *pcVar18;
  undefined4 uVar19;
  uint uVar20;
  uint uVar21;
  byte bVar22;
  ulong *puStack_1f0;
  ulong uStack_1e8;
  ulong auStack_1e0 [48];
  undefined8 uStack_60;
  undefined4 uStack_58;
  long lStack_50;
  ulong uStack_48;
  long lStack_40;
  long lStack_38;
  
  lStack_38 = param_1 + 0x18;
LAB_037058d6:
  do {
    if (cRam0000000004917ec8 != '\0') {
      uVar7 = func_0x03722eb0(*(undefined8 *)(param_1 + 8));
      func_0x03722590(uVar7,*(undefined4 *)(*(long *)(param_1 + 8) + 8));
    }
    if (*(char *)(param_1 + 100) != '\0') {
      *(undefined1 *)(param_1 + 100) = 0;
      return *(undefined4 *)(param_1 + 0x10);
    }
    plVar1 = *(long **)(param_1 + 8);
    cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
    while( true ) {
      if (cVar2 == -1) {
        return 0;
      }
      iVar3 = func_0x00616ac0((short)cVar2);
      if (iVar3 == 0) break;
      cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
    }
    func_0x037149a0(lStack_38);
    iVar3 = *(int *)(param_1 + 0x2c);
    if (iVar3 == *(int *)(param_1 + 0x28)) {
      iVar4 = iVar3 + 1;
      if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
        iVar4 = (int)((float)iVar3 * _DAT_037900f0);
      }
      lStack_50 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                            (*(long **)(param_1 + 0x30),iVar4,1);
      *(char *)(lStack_50 + *(int *)(param_1 + 0x2c)) = cVar2;
      func_0x006168e0(lStack_50,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
      uStack_48 = (ulong)*(uint *)(param_1 + 0x2c);
      *(undefined4 *)(param_1 + 0x2c) = 0;
      (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
      *(long *)(param_1 + 0x20) = lStack_50;
      *(int *)(param_1 + 0x28) = iVar4;
      iVar3 = (int)uStack_48;
    }
    else {
      *(char *)(*(long *)(param_1 + 0x20) + (long)iVar3) = cVar2;
      iVar3 = *(int *)(param_1 + 0x2c);
    }
    iVar4 = (int)((long)iVar3 + 1);
    *(int *)(param_1 + 0x2c) = iVar4;
    uVar6 = 1;
    switch((short)cVar2) {
    case 0x21:
    case 0x23:
    case 0x3b:
      *(undefined4 *)(param_1 + 0x18) = 9;
      *(undefined1 *)(param_1 + 0x1c) = 0;
      do {
        cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
        if (cVar2 == -1) break;
      } while (cVar2 != '\n');
      goto LAB_037058d6;
    case 0x22:
      *(undefined4 *)(param_1 + 0x18) = 2;
      *(undefined1 *)(param_1 + 0x1c) = 0;
      if (iVar4 != 0) {
        *(int *)(param_1 + 0x2c) = iVar3;
      }
      uVar6 = (**(code **)(*plVar1 + 0x10))(plVar1);
      if ((char)uVar6 == -1) goto LAB_03705f1e;
      uVar19 = 0;
      goto LAB_03705da3;
    default:
      *(undefined4 *)(param_1 + 0x18) = 0;
      *(undefined1 *)(param_1 + 0x1c) = 0;
      if (cVar2 == '?') goto LAB_03705ab3;
      cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
      uVar6 = 0;
      lStack_40 = param_1;
      goto joined_r0x03705fb2;
    case 0x28:
      uVar6 = 5;
      break;
    case 0x29:
      uVar6 = 6;
      break;
    case 0x2c:
      uVar6 = 8;
      break;
    case 0x3c:
      uVar6 = 0x1d4;
      break;
    case 0x3d:
      break;
    case 0x3e:
      uVar6 = 0x1d3;
      break;
    case 0x7b:
      uVar6 = 3;
      break;
    case 0x7d:
      uVar6 = 4;
    }
    *(undefined4 *)(param_1 + 0x18) = uVar6;
    *(undefined1 *)(param_1 + 0x1c) = 0;
    if (cVar2 != '?') {
      if (iVar4 == *(int *)(param_1 + 0x28)) {
        iVar5 = iVar3 + 2;
        if (iVar3 + 2 <= (int)((float)iVar4 * _DAT_037900f0)) {
          iVar5 = (int)((float)iVar4 * _DAT_037900f0);
        }
        lVar9 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                          (*(long **)(param_1 + 0x30),iVar5,1);
        *(undefined1 *)(lVar9 + *(int *)(param_1 + 0x2c)) = 0;
        func_0x006168e0(lVar9,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
        iVar3 = *(int *)(param_1 + 0x2c);
        *(undefined4 *)(param_1 + 0x2c) = 0;
        (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                  (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
        *(long *)(param_1 + 0x20) = lVar9;
        *(int *)(param_1 + 0x28) = iVar5;
      }
      else {
        *(undefined1 *)(*(long *)(param_1 + 0x20) + (long)iVar3 + 1) = 0;
        iVar3 = *(int *)(param_1 + 0x2c);
      }
      *(int *)(param_1 + 0x2c) = iVar3 + 1;
      return 1;
    }
LAB_03705ab3:
    cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
    if (cVar2 == '=') {
      iVar3 = *(int *)(param_1 + 0x2c);
      if (iVar3 == *(int *)(param_1 + 0x28)) {
        iVar4 = iVar3 + 1;
        if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
          iVar4 = (int)((float)iVar3 * _DAT_037900f0);
        }
        lVar9 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                          (*(long **)(param_1 + 0x30),iVar4,1);
        *(undefined1 *)(lVar9 + *(int *)(param_1 + 0x2c)) = 0x3d;
        func_0x006168e0(lVar9,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
        iVar3 = *(int *)(param_1 + 0x2c);
        *(undefined4 *)(param_1 + 0x2c) = 0;
        (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                  (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
        *(long *)(param_1 + 0x20) = lVar9;
        *(int *)(param_1 + 0x28) = iVar4;
      }
      else {
        *(undefined1 *)(*(long *)(param_1 + 0x20) + (long)iVar3) = 0x3d;
        iVar4 = *(int *)(param_1 + 0x28);
        iVar3 = *(int *)(param_1 + 0x2c);
      }
      iVar5 = (int)((long)iVar3 + 1);
      *(int *)(param_1 + 0x2c) = iVar5;
      if (iVar5 == iVar4) {
        iVar5 = iVar3 + 2;
        if (iVar3 + 2 <= (int)((float)iVar4 * _DAT_037900f0)) {
          iVar5 = (int)((float)iVar4 * _DAT_037900f0);
        }
        lVar9 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                          (*(long **)(param_1 + 0x30),iVar5,1);
        *(undefined1 *)(lVar9 + *(int *)(param_1 + 0x2c)) = 0;
        func_0x006168e0(lVar9,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
        iVar3 = *(int *)(param_1 + 0x2c);
        *(undefined4 *)(param_1 + 0x2c) = 0;
        (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                  (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
        *(long *)(param_1 + 0x20) = lVar9;
        *(int *)(param_1 + 0x28) = iVar5;
      }
      else {
        *(undefined1 *)(*(long *)(param_1 + 0x20) + (long)iVar3 + 1) = 0;
        iVar3 = *(int *)(param_1 + 0x2c);
      }
      *(int *)(param_1 + 0x2c) = iVar3 + 1;
      *(undefined4 *)(param_1 + 0x18) = 0x318;
      return 1;
    }
    func_0x03722e90(plVar1,(int)cVar2);
    uVar7 = func_0x037277b0();
    func_0x03727970(&puStack_1f0,uVar7,&UNK_03bb2d22,0x24f,0x1000);
    uVar7 = func_0x03727ab0(&puStack_1f0,&UNK_03bf70b3);
    uVar8 = func_0x03722eb0(plVar1);
    uVar7 = func_0x03757fb0(uVar7,uVar8);
    func_0x00615690(uVar7,&UNK_0383e6f4,1);
    uVar7 = func_0x00615a20(uVar7,(int)plVar1[1]);
    func_0x00615690(uVar7,&UNK_03bf7136,0x43);
    func_0x03726720(&puStack_1f0);
  } while( true );
joined_r0x03705fb2:
  if (cVar2 == -1) goto LAB_037060cf;
  uVar21 = (uint)cVar2;
  iVar3 = func_0x00616ac0(uVar21 & 0xffff);
  if (iVar3 != 0) {
LAB_037060a5:
    uVar6 = 1;
    switch(uVar21) {
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x28:
    case 0x29:
    case 0x2c:
    case 0x3b:
    case 0x3c:
    case 0x3d:
    case 0x3e:
    case 0x7b:
    case 0x7d:
      func_0x03722e90(plVar1,uVar21);
    }
    goto LAB_037060cf;
  }
  switch(uVar21) {
  case 0x21:
  case 0x22:
  case 0x23:
  case 0x28:
  case 0x29:
  case 0x2c:
  case 0x3b:
  case 0x3c:
  case 0x3d:
  case 0x3e:
  case 0x7b:
  case 0x7d:
    goto LAB_037060a5;
  default:
    iVar3 = *(int *)(param_1 + 0x2c);
    if (iVar3 == *(int *)(param_1 + 0x28)) {
      iVar4 = iVar3 + 1;
      if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
        iVar4 = (int)((float)iVar3 * _DAT_037900f0);
      }
      lStack_38 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                            (*(long **)(param_1 + 0x30),iVar4,1);
      *(char *)(lStack_38 + *(int *)(param_1 + 0x2c)) = cVar2;
      func_0x006168e0(lStack_38,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
      iVar3 = *(int *)(param_1 + 0x2c);
      *(undefined4 *)(param_1 + 0x2c) = 0;
      (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
      *(long *)(param_1 + 0x20) = lStack_38;
      *(int *)(param_1 + 0x28) = iVar4;
    }
    else {
      *(char *)(*(long *)(param_1 + 0x20) + (long)iVar3) = cVar2;
      iVar3 = *(int *)(param_1 + 0x2c);
    }
    *(int *)(param_1 + 0x2c) = iVar3 + 1;
    cVar2 = (**(code **)(*plVar1 + 0x10))(plVar1);
  }
  goto joined_r0x03705fb2;
  while( true ) {
    if ((char)uVar19 == '\\') {
      if ((cVar2 == '\\') || (cVar2 == '\"')) {
        if (*(int *)(param_1 + 0x2c) != 0) {
          *(int *)(param_1 + 0x2c) = *(int *)(param_1 + 0x2c) + -1;
        }
        uVar6 = 0;
      }
      else {
        func_0x03722eb0(plVar1);
        uVar7 = func_0x037277b0();
        func_0x03727970(&puStack_1f0,uVar7,&UNK_03bb2d22,0x229,0x1000);
        uVar7 = func_0x03727ab0(&puStack_1f0,&UNK_03bf70b3);
        uVar8 = func_0x03722eb0(plVar1);
        uVar7 = func_0x03757fb0(uVar7,uVar8);
        func_0x00615690(uVar7,&UNK_0383e6f4,1);
        uVar7 = func_0x00615a20(uVar7,(int)plVar1[1]);
        func_0x00615690(uVar7,&UNK_03bf70be,0x77);
        func_0x03726720(&puStack_1f0);
      }
    }
    iVar3 = *(int *)(param_1 + 0x2c);
    if (iVar3 == *(int *)(param_1 + 0x28)) {
      iVar4 = iVar3 + 1;
      if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
        iVar4 = (int)((float)iVar3 * _DAT_037900f0);
      }
      lVar9 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))(*(long **)(param_1 + 0x30),iVar4,1);
      lStack_38 = CONCAT44(lStack_38._4_4_,uVar6);
      *(char *)(lVar9 + *(int *)(param_1 + 0x2c)) = cVar2;
      func_0x006168e0(lVar9,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
      iVar3 = *(int *)(param_1 + 0x2c);
      *(undefined4 *)(param_1 + 0x2c) = 0;
      (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
      *(long *)(param_1 + 0x20) = lVar9;
      *(int *)(param_1 + 0x28) = iVar4;
      uVar19 = (undefined4)lStack_38;
    }
    else {
      *(char *)(*(long *)(param_1 + 0x20) + (long)iVar3) = cVar2;
      iVar3 = *(int *)(param_1 + 0x2c);
      uVar19 = uVar6;
    }
    *(int *)(param_1 + 0x2c) = iVar3 + 1;
    uVar6 = (**(code **)(*plVar1 + 0x10))(plVar1);
    if ((char)uVar6 == -1) break;
LAB_03705da3:
    cVar2 = (char)uVar6;
    if (((char)uVar19 != '\\') && (cVar2 == '\"')) break;
  }
LAB_03705f1e:
  iVar3 = *(int *)(param_1 + 0x2c);
  if (iVar3 == *(int *)(param_1 + 0x28)) {
    iVar4 = iVar3 + 1;
    if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
      iVar4 = (int)((float)iVar3 * _DAT_037900f0);
    }
    lVar9 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))(*(long **)(param_1 + 0x30),iVar4,1);
    *(undefined1 *)(lVar9 + *(int *)(param_1 + 0x2c)) = 0;
    func_0x006168e0(lVar9,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c));
    iVar3 = *(int *)(param_1 + 0x2c);
    *(undefined4 *)(param_1 + 0x2c) = 0;
    (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
              (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
    *(long *)(param_1 + 0x20) = lVar9;
    *(int *)(param_1 + 0x28) = iVar4;
  }
  else {
    *(undefined1 *)(*(long *)(param_1 + 0x20) + (long)iVar3) = 0;
    iVar3 = *(int *)(param_1 + 0x2c);
  }
  *(int *)(param_1 + 0x2c) = iVar3 + 1;
  *(undefined4 *)(param_1 + 0x18) = 0xf;
  *(undefined1 *)(param_1 + 0x1c) = 1;
  return 1;
LAB_037060cf:
  lVar9 = lStack_40;
  iVar3 = *(int *)(lStack_40 + 0x2c);
  if (iVar3 == *(int *)(lStack_40 + 0x28)) {
    iVar4 = iVar3 + 1;
    if (iVar3 + 1 <= (int)((float)iVar3 * _DAT_037900f0)) {
      iVar4 = (int)((float)iVar3 * _DAT_037900f0);
    }
    pbVar10 = (byte *)(**(code **)(**(long **)(lStack_40 + 0x30) + 0x10))
                                (*(long **)(lStack_40 + 0x30),iVar4,1);
    pbVar10[*(int *)(lVar9 + 0x2c)] = 0;
    func_0x006168e0(pbVar10,*(undefined8 *)(lVar9 + 0x20),(long)*(int *)(lVar9 + 0x2c));
    iVar3 = *(int *)(lVar9 + 0x2c);
    *(undefined4 *)(lVar9 + 0x2c) = 0;
    (**(code **)(**(long **)(lVar9 + 0x30) + 0x18))
              (*(long **)(lVar9 + 0x30),*(undefined8 *)(lVar9 + 0x20));
    *(byte **)(lVar9 + 0x20) = pbVar10;
    *(int *)(lVar9 + 0x28) = iVar4;
  }
  else {
    *(undefined1 *)(*(long *)(lStack_40 + 0x20) + (long)iVar3) = 0;
    iVar3 = *(int *)(lStack_40 + 0x2c);
    pbVar10 = *(byte **)(lStack_40 + 0x20);
  }
  *(int *)(lVar9 + 0x2c) = iVar3 + 1;
  if (iVar3 + 1 == 0) {
    pbVar10 = &UNK_03bb2d22;
  }
  uVar19 = 0xc;
  if ((9 < (int)(char)*pbVar10 - 0x30U) && (*pbVar10 != 0x2d)) {
    puVar12 = auStack_1e0;
    puStack_1f0 = puVar12;
    uVar11 = func_0x006162f0(pbVar10);
    if (0xf < uVar11) {
      if ((long)uVar11 < 0) {
LAB_03706428:
        uVar7 = func_0x006153a0(&UNK_03790846);
        uVar7 = func_0x007d6070(uVar7);
        uVar7 = func_0x007d6070(uVar7);
        if (puStack_1f0 != auStack_1e0) {
          func_0x00615360();
        }
        puVar13 = (undefined8 *)func_0x00616490(uVar7);
        func_0x03726720(&puStack_1f0);
        func_0x00616490();
        func_0x03703630();
        *puVar13 = &UNK_04619168;
        return 0x4619168;
      }
      if ((long)(uVar11 + 1) < 0) {
        func_0x006168b0();
        goto LAB_03706428;
      }
      puVar12 = (ulong *)func_0x00616950();
      puStack_1f0 = puVar12;
      auStack_1e0[0] = uVar11;
    }
    if (uVar11 != 0) {
      if (uVar11 == 1) {
        *(byte *)puVar12 = *pbVar10;
      }
      else {
        func_0x006168e0(puVar12,pbVar10,uVar11);
      }
    }
    *(byte *)((long)puVar12 + uVar11) = 0;
    uStack_1e8 = uVar11;
    func_0x03759850(&puStack_1f0);
    uStack_60 = 0x4917d70;
    uStack_58 = 0;
    func_0x0376d300();
    uVar21 = (uint)uStack_1e8;
    if ((int)uVar21 < 1) {
      uVar20 = 0x811c9dc5;
    }
    else {
      puVar12 = puStack_1f0;
      if (uVar21 == 1) {
        uVar20 = 0x811c9dc5;
      }
      else {
        uVar21 = uVar21 & 0xfffffffe;
        uVar20 = 0x811c9dc5;
        do {
          bVar22 = (byte)*puVar12;
          bVar14 = bVar22 + 0x20;
          if (0x19 < (byte)(bVar22 + 0xbf)) {
            bVar14 = bVar22;
          }
          bVar22 = *(byte *)((long)puVar12 + 1);
          puVar12 = (ulong *)((long)puVar12 + 2);
          bVar15 = bVar22 + 0x20;
          if (0x19 < (byte)(bVar22 + 0xbf)) {
            bVar15 = bVar22;
          }
          uVar20 = ((uint)bVar15 ^ (bVar14 ^ uVar20) * 0x1000193) * 0x1000193;
          uVar21 = uVar21 - 2;
        } while (uVar21 != 0);
      }
      if ((uStack_1e8 & 1) != 0) {
        bVar22 = (byte)*puVar12;
        bVar14 = bVar22 + 0x20;
        if (0x19 < (byte)(bVar22 + 0xbf)) {
          bVar14 = bVar22;
        }
        uVar20 = (uVar20 ^ bVar14) * 0x1000193;
      }
    }
    lVar16 = (long)(int)(uVar20 & _DAT_0464bda4) * 0x30;
    if (*(char *)(_DAT_0464bd98 + 4 + lVar16) == '\0') {
LAB_03706366:
      lVar17 = (long)(int)(DAT_0464bda8 + _DAT_0464bda4 + 1);
      lVar16 = lVar17 * 0x30 + _DAT_0464bd98;
    }
    else {
      lVar16 = _DAT_0464bd98 + lVar16;
      bVar22 = 2;
      lVar17 = lVar16;
      if (uStack_1e8 != *(ulong *)(lVar16 + 0x10)) goto LAB_03706353;
      while (iVar3 = func_0x0375a920(uStack_1e8,puStack_1f0,uStack_1e8,*(undefined8 *)(lVar16 + 8)),
            lVar17 = lVar16, iVar3 != 0) {
LAB_03706353:
        do {
          if (*(byte *)(lVar17 + 0x34) < bVar22) goto LAB_03706366;
          lVar16 = lVar17 + 0x30;
          bVar22 = bVar22 + 1;
          puVar12 = (ulong *)(lVar17 + 0x40);
          lVar17 = lVar16;
        } while (uStack_1e8 != *puVar12);
      }
      lVar17 = (long)(int)(_DAT_0464bda4 + DAT_0464bda8 + 1);
    }
    if (lVar16 == lVar17 * 0x30 + _DAT_0464bd98) {
      func_0x0376d330(0x4917d70);
      pcVar18 = "";
      if (*(int *)(lVar9 + 0x2c) != 0) {
        pcVar18 = *(char **)(lVar9 + 0x20);
      }
      do {
        cVar2 = *pcVar18;
        if (cVar2 == 0) {
          uVar19 = 0xc;
          goto LAB_03706402;
        }
        pcVar18 = pcVar18 + 1;
      } while (((int)cVar2 - 0x30U < 10) || ((byte)(cVar2 - 0x2dU) < 2));
      uVar19 = 0xf;
    }
    else {
      uVar19 = *(undefined4 *)(lVar16 + 0x28);
      func_0x0376d330(0x4917d70);
    }
LAB_03706402:
    if (puStack_1f0 != auStack_1e0) {
      func_0x00615360();
    }
  }
  *(undefined4 *)(lVar9 + 0x18) = uVar19;
  return uVar6;
}
