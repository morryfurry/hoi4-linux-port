/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined4 FUN_0356eb00(long param_1,byte *param_2,char *param_3,int param_4,int param_5)

{
  ulong uVar1;
  char *pcVar2;
  uint uVar3;
  long lVar4;
  uint uVar5;
  long lVar6;
  int iVar7;
  int iVar8;
  long lVar9;
  int iVar10;
  ulong *puVar11;
  byte bVar12;
  int iVar13;
  ulong uVar14;
  int *piVar15;
  int iVar16;
  ulong uVar17;
  byte *pbVar18;
  ulong uVar19;
  ulong *puVar20;
  long lVar21;
  char *pcVar22;
  char cVar23;
  int iVar24;
  long lVar25;
  char *pcVar26;
  int iStack_58;
  undefined4 uStack_3c;
  
  uVar17 = 0xcbf29ce484222325;
  iVar24 = *(int *)(_DAT_048f1bb0 + 0x2c);
  iVar7 = func_0x006162f0(param_2);
  iVar8 = func_0x006162f0(param_3);
  bVar12 = *param_2;
  if (bVar12 == 0) {
    uVar17 = 0xcbf29ce484222325;
  }
  else {
    pbVar18 = param_2;
    do {
      pbVar18 = pbVar18 + 1;
      uVar17 = (bVar12 ^ uVar17) * 0x100000001b3;
      bVar12 = *pbVar18;
    } while (bVar12 != 0);
  }
  iVar7 = iVar7 + 1;
  uVar14 = (ulong)*(int *)(param_1 + 0x2c);
  if (uVar14 == 0) {
LAB_0356ed5f:
    iVar16 = iVar24 + iVar7;
    iVar13 = *(int *)(param_1 + 0x44);
    lVar21 = (long)iVar13;
    if (iVar13 == *(int *)(param_1 + 0x40)) {
      uVar3 = iVar13 + 1U;
      if ((int)(iVar13 + 1U) <= (int)((float)iVar13 * _DAT_037900f0)) {
        uVar3 = (int)((float)iVar13 * _DAT_037900f0);
      }
      lVar21 = (**(code **)(**(long **)(param_1 + 0x48) + 0x10))
                         (*(long **)(param_1 + 0x48),(ulong)uVar3 * 0x18,8);
      lVar9 = (long)*(int *)(param_1 + 0x44);
      *(ulong *)(lVar21 + lVar9 * 0x18) = uVar17;
      *(int *)(lVar21 + 8 + lVar9 * 0x18) = iVar24;
      *(int *)(lVar21 + 0xc + lVar9 * 0x18) = iVar16;
      *(int *)(lVar21 + 0x10 + lVar9 * 0x18) = param_4;
      *(int *)(lVar21 + 0x14 + lVar9 * 0x18) = param_5;
      func_0x006168e0(lVar21,*(undefined8 *)(param_1 + 0x38),(long)*(int *)(param_1 + 0x44) * 0x18);
      iVar13 = *(int *)(param_1 + 0x44);
      *(undefined4 *)(param_1 + 0x44) = 0;
      (**(code **)(**(long **)(param_1 + 0x48) + 0x18))
                (*(long **)(param_1 + 0x48),*(undefined8 *)(param_1 + 0x38));
      *(long *)(param_1 + 0x38) = lVar21;
      *(uint *)(param_1 + 0x40) = uVar3;
    }
    else {
      lVar9 = *(long *)(param_1 + 0x38);
      *(ulong *)(lVar9 + lVar21 * 0x18) = uVar17;
      *(int *)(lVar9 + 8 + lVar21 * 0x18) = iVar24;
      *(int *)(lVar9 + 0xc + lVar21 * 0x18) = iVar16;
      *(int *)(lVar9 + 0x10 + lVar21 * 0x18) = param_4;
      *(int *)(lVar9 + 0x14 + lVar21 * 0x18) = param_5;
      iVar13 = *(int *)(param_1 + 0x44);
    }
    piVar15 = (int *)(param_1 + 0x2c);
    *(int *)(param_1 + 0x44) = iVar13 + 1;
    iVar13 = *(int *)(param_1 + 0x2c);
    if (iVar13 == *(int *)(param_1 + 0x28)) {
      uVar3 = iVar13 + 1U;
      if ((int)(iVar13 + 1U) <= (int)((float)iVar13 * _DAT_037900f0)) {
        uVar3 = (int)((float)iVar13 * _DAT_037900f0);
      }
      lVar21 = (**(code **)(**(long **)(param_1 + 0x30) + 0x10))
                         (*(long **)(param_1 + 0x30),(ulong)uVar3 << 4,8);
      lVar9 = (long)*(int *)(param_1 + 0x2c) * 0x10;
      *(ulong *)(lVar21 + lVar9) = uVar17;
      *(int *)(lVar21 + 8 + lVar9) = iVar16;
      func_0x006168e0(lVar21,*(undefined8 *)(param_1 + 0x20),(long)*(int *)(param_1 + 0x2c) << 4);
      iVar13 = *(int *)(param_1 + 0x2c);
      *(undefined4 *)(param_1 + 0x2c) = 0;
      (**(code **)(**(long **)(param_1 + 0x30) + 0x18))
                (*(long **)(param_1 + 0x30),*(undefined8 *)(param_1 + 0x20));
      *(long *)(param_1 + 0x20) = lVar21;
      *(uint *)(param_1 + 0x28) = uVar3;
    }
    else {
      lVar21 = *(long *)(param_1 + 0x20);
      *(ulong *)(lVar21 + (long)iVar13 * 0x10) = uVar17;
      *(int *)(lVar21 + 8 + (long)iVar13 * 0x10) = iVar16;
      iVar13 = *(int *)(param_1 + 0x2c);
    }
    uStack_3c = (undefined4)CONCAT71((int7)((ulong)lVar21 >> 8),1);
  }
  else {
    puVar11 = *(ulong **)(param_1 + 0x20);
    puVar20 = puVar11 + uVar14 * 2;
    if (0 < *(int *)(param_1 + 0x2c)) {
      uVar14 = uVar14 & 0xfffffffffffffff;
      do {
        uVar19 = uVar14 >> 1;
        if ((puVar11[uVar19 * 2] != uVar17) && (puVar11[uVar19 * 2] < uVar17)) {
          puVar11 = puVar11 + uVar19 * 2 + 2;
          uVar19 = ~uVar19 + uVar14;
        }
        uVar14 = uVar19;
      } while (0 < (long)uVar19);
    }
    if ((puVar11 == puVar20) || (iVar13 = iVar24 + iVar7, *puVar11 != uVar17)) goto LAB_0356ed5f;
    *(int *)(puVar11 + 1) = iVar13;
    uVar3 = *(uint *)(param_1 + 0x44);
    lVar21 = (long)(int)uVar3;
    if (lVar21 < 1) {
      if (uVar3 != 0) {
LAB_0356f21d:
        uStack_3c = 0;
        goto LAB_0356ef33;
      }
    }
    else {
      piVar15 = (int *)(*(long *)(param_1 + 0x38) + 0x14);
      uVar14 = 0;
      do {
        if ((*(ulong *)(piVar15 + -5) == uVar17) && (piVar15[-1] == param_4)) {
          piVar15[-3] = iVar24;
          piVar15[-2] = iVar13;
          if (-1 < param_5) {
            *piVar15 = param_5;
          }
          if ((uint)uVar14 != uVar3) goto LAB_0356f21d;
          break;
        }
        uVar14 = uVar14 + 1;
        piVar15 = piVar15 + 6;
      } while (uVar3 != uVar14);
    }
    piVar15 = (int *)(param_1 + 0x44);
    if (uVar3 == *(uint *)(param_1 + 0x40)) {
      uVar5 = uVar3 + 1;
      if ((int)(uVar3 + 1) <= (int)((float)(int)uVar3 * _DAT_037900f0)) {
        uVar5 = (int)((float)(int)uVar3 * _DAT_037900f0);
      }
      lVar21 = (**(code **)(**(long **)(param_1 + 0x48) + 0x10))
                         (*(long **)(param_1 + 0x48),(ulong)uVar5 * 0x18,8);
      lVar9 = (long)*(int *)(param_1 + 0x44);
      *(ulong *)(lVar21 + lVar9 * 0x18) = uVar17;
      *(int *)(lVar21 + 8 + lVar9 * 0x18) = iVar24;
      *(int *)(lVar21 + 0xc + lVar9 * 0x18) = iVar13;
      *(int *)(lVar21 + 0x10 + lVar9 * 0x18) = param_4;
      *(int *)(lVar21 + 0x14 + lVar9 * 0x18) = param_5;
      func_0x006168e0(lVar21,*(undefined8 *)(param_1 + 0x38),(long)*(int *)(param_1 + 0x44) * 0x18);
      iVar13 = *(int *)(param_1 + 0x44);
      *(undefined4 *)(param_1 + 0x44) = 0;
      (**(code **)(**(long **)(param_1 + 0x48) + 0x18))
                (*(long **)(param_1 + 0x48),*(undefined8 *)(param_1 + 0x38));
      *(long *)(param_1 + 0x38) = lVar21;
      *(uint *)(param_1 + 0x40) = uVar5;
    }
    else {
      lVar9 = *(long *)(param_1 + 0x38);
      *(ulong *)(lVar9 + lVar21 * 0x18) = uVar17;
      *(int *)(lVar9 + 8 + lVar21 * 0x18) = iVar24;
      *(int *)(lVar9 + 0xc + lVar21 * 0x18) = iVar13;
      *(int *)(lVar9 + 0x10 + lVar21 * 0x18) = param_4;
      *(int *)(lVar9 + 0x14 + lVar21 * 0x18) = param_5;
      iVar13 = *(int *)(param_1 + 0x44);
    }
    uStack_3c = 0;
  }
  *piVar15 = iVar13 + 1;
LAB_0356ef33:
  lVar21 = _DAT_048f1bb0;
  iVar16 = iVar8 + 1 + iVar24 + iVar7;
  iVar13 = *(int *)(_DAT_048f1bb0 + 0x2c);
  if (iVar13 < iVar16) {
    if (*(int *)(_DAT_048f1bb0 + 0x28) < iVar16) {
      iVar13 = (int)((float)*(int *)(_DAT_048f1bb0 + 0x28) * _DAT_037900f0);
      if (iVar13 < iVar16) {
        iVar13 = iVar16;
      }
      lVar9 = (**(code **)(**(long **)(_DAT_048f1bb0 + 0x30) + 0x10))
                        (*(long **)(_DAT_048f1bb0 + 0x30),iVar13,1);
      func_0x006168e0(lVar9,*(undefined8 *)(lVar21 + 0x20),(long)*(int *)(lVar21 + 0x2c));
      (**(code **)(**(long **)(lVar21 + 0x30) + 0x18))
                (*(long **)(lVar21 + 0x30),*(undefined8 *)(lVar21 + 0x20));
      *(long *)(lVar21 + 0x20) = lVar9;
      *(int *)(lVar21 + 0x28) = iVar13;
      iVar13 = *(int *)(lVar21 + 0x2c);
    }
    else {
      lVar9 = *(long *)(_DAT_048f1bb0 + 0x20);
    }
    if (iVar16 - iVar13 != 0 && iVar13 <= iVar16) {
      *(undefined1 *)(lVar9 + iVar13) = 0;
      iVar10 = (iVar16 - iVar13) + -1;
      if (iVar10 != 0) {
        func_0x00615230((undefined1 *)(lVar9 + iVar13) + 1,0,iVar10);
      }
    }
  }
  *(int *)(lVar21 + 0x2c) = iVar16;
  lVar25 = (long)iVar24 + *(long *)(_DAT_048f1bb0 + 0x20);
  func_0x006168e0(lVar25,param_2,(long)iVar7);
  lVar9 = _DAT_048f1bb0;
  pcVar26 = (char *)(lVar25 + iVar7);
  cVar23 = *param_3;
  pcVar22 = pcVar26;
  if (cVar23 == '\0') {
LAB_0356f130:
    *pcVar22 = '\0';
    iStack_58 = (int)pcVar26;
    iVar13 = ((int)pcVar22 - iStack_58) + 1;
    if (iVar8 + 1 != iVar13) {
      iVar13 = iVar24 + iVar7 + iVar13;
      iVar24 = *(int *)(lVar21 + 0x2c);
      if (iVar24 < iVar13) {
        if (*(int *)(lVar21 + 0x28) < iVar13) {
          iVar24 = (int)((float)*(int *)(lVar21 + 0x28) * _DAT_037900f0);
          if (iVar24 < iVar13) {
            iVar24 = iVar13;
          }
          lVar9 = (**(code **)(**(long **)(lVar21 + 0x30) + 0x10))
                            (*(long **)(lVar21 + 0x30),iVar24,1);
          func_0x006168e0(lVar9,*(undefined8 *)(lVar21 + 0x20),(long)*(int *)(lVar21 + 0x2c));
          (**(code **)(**(long **)(lVar21 + 0x30) + 0x18))
                    (*(long **)(lVar21 + 0x30),*(undefined8 *)(lVar21 + 0x20));
          *(long *)(lVar21 + 0x20) = lVar9;
          *(int *)(lVar21 + 0x28) = iVar24;
          iVar24 = *(int *)(lVar21 + 0x2c);
        }
        else {
          lVar9 = *(long *)(lVar21 + 0x20);
        }
        if (iVar13 - iVar24 != 0 && iVar24 <= iVar13) {
          *(undefined1 *)(lVar9 + iVar24) = 0;
          iVar7 = (iVar13 - iVar24) + -1;
          if (iVar7 != 0) {
            func_0x00615230((undefined1 *)(lVar9 + iVar24) + 1,0,iVar7);
          }
        }
      }
      *(int *)(lVar21 + 0x2c) = iVar13;
    }
    return uStack_3c;
  }
  uVar3 = *(uint *)(_DAT_048f1bb0 + 0x4c);
LAB_0356f068:
  if (0 < (int)uVar3) {
    lVar4 = *(long *)(lVar9 + 0x40);
    lVar25 = lVar4 + 5;
    uVar17 = 0;
    do {
      uVar14 = (ulong)*(uint *)(lVar4 + uVar17 * 8);
      if (uVar14 == 0) break;
      if (*(char *)(lVar4 + 4 + uVar17 * 8) == cVar23) {
        uVar19 = 0;
        do {
          if (uVar14 - 1 == uVar19) goto LAB_0356f0d0;
          pcVar2 = (char *)(lVar25 + uVar19);
          uVar1 = uVar19 + 1;
          lVar6 = uVar19 + 1;
          uVar19 = uVar1;
        } while (*pcVar2 == param_3[lVar6]);
        if (uVar14 <= uVar1) {
LAB_0356f0d0:
          cVar23 = *(char *)(lVar4 + 4 + (uVar17 & 0xffffffff) * 8);
          if (cVar23 != param_3[uVar14]) goto LAB_0356f120;
          uVar19 = 0;
          goto LAB_0356f0f0;
        }
      }
      uVar17 = uVar17 + 1;
      lVar25 = lVar25 + 8;
    } while (uVar17 != uVar3);
  }
  goto LAB_0356f04e;
  while (pcVar2 = (char *)(lVar25 + uVar19), uVar1 = uVar19 + 1, lVar6 = uVar19 + uVar14 + 1,
        uVar19 = uVar1, *pcVar2 == param_3[lVar6]) {
LAB_0356f0f0:
    if (uVar14 - 1 == uVar19) goto LAB_0356f04b;
  }
  if (uVar1 < uVar14) {
LAB_0356f120:
    *pcVar22 = *(char *)(lVar4 + 6 + (uVar17 & 0xffffffff) * 8);
    param_3 = param_3 + uVar14;
  }
  else {
LAB_0356f04b:
    param_3 = param_3 + uVar14;
LAB_0356f04e:
    *pcVar22 = cVar23;
    param_3 = param_3 + 1;
  }
  pcVar22 = pcVar22 + 1;
  cVar23 = *param_3;
  if (cVar23 == '\0') goto LAB_0356f130;
  goto LAB_0356f068;
}
