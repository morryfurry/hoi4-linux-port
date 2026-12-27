/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_01314500(long *param_1,long param_2)

{
  byte bVar1;
  byte bVar2;
  byte bVar3;
  long *plVar4;
  long lVar5;
  long lVar6;
  long lVar7;
  long lVar8;
  byte bVar9;
  ulong uVar10;
  long lVar11;
  long lVar12;
  ushort uVar13;
  ushort uVar14;
  ushort uVar15;
  uint uVar16;
  uint uVar17;
  long lVar18;
  ushort uVar19;
  int iVar20;
  ulong uVar21;
  bool bVar22;
  bool bVar23;
  undefined1 uStack_5c;
  
  lVar18 = *param_1;
  uVar16 = *(uint *)(param_2 + 4);
  uVar21 = (ulong)(int)uVar16;
  uVar19 = *(ushort *)(*(long *)(lVar18 + 0x220) + uVar21 * 2);
  uVar14 = uVar19;
  if (((short)uVar19 < 0) &&
     (uVar14 = *(ushort *)(*(long *)(lVar18 + 0x238) + uVar21 * 2), (short)uVar14 < 0)) {
    return;
  }
  if (*(short *)(*(long *)(lVar18 + 0x250) + (long)*(short *)param_1[1] * 2) !=
      *(short *)(*(long *)(lVar18 + 0x250) + (ulong)uVar14 * 2)) {
    return;
  }
  plVar4 = (long *)param_1[2];
  uVar14 = *(ushort *)(plVar4 + 3);
  if ((short)uVar19 < 0) {
    bVar23 = true;
  }
  else {
    bVar23 = *(ushort *)(*(long *)(lVar18 + 0x220) + (ulong)uVar14 * 2) != uVar19;
  }
  lVar18 = (lRam00000000046b4968 * *(long *)(param_2 + 0x50)) / 100000 + lRam00000000046b4958;
  if (*(long *)param_1[3] < lVar18) {
    lVar18 = *(long *)param_1[3];
  }
  if (lVar18 <= lRam00000000046b4948) {
    lVar18 = lRam00000000046b4948;
  }
  lVar5 = *(long *)(param_2 + 0x48);
  lVar12 = plVar4[1];
  if (*plVar4 < lVar18) {
    lVar18 = *plVar4;
  }
  lVar18 = lVar18 - lVar5;
  lVar6 = plVar4[2];
  bVar1 = *(byte *)((long)plVar4 + 0x1c);
  bVar9 = *(char *)param_1[4] != '\0' | bVar23;
  uVar17 = *(ushort *)((long)plVar4 + 0x1d) & 0x20;
  uVar19 = (ushort)uVar16;
  uVar10 = uVar21 & 0xffff;
  bVar2 = *(byte *)(*(long *)param_1[5] + uVar10);
  if ((bVar2 & 1) == 0) goto LAB_013146c6;
  lVar7 = *(long *)param_1[6];
  lVar11 = uVar10 * 0x20;
  uVar13 = *(ushort *)(lVar7 + 0x1d + lVar11);
  uVar15 = uVar13 >> 8 & 1;
  bVar22 = uVar15 < bVar9;
  if (uVar15 == bVar9) {
    if (*(long *)(lVar7 + lVar11) != lVar18) {
      if (lVar18 < *(long *)(lVar7 + lVar11)) {
        return;
      }
      goto LAB_013146c6;
    }
    if ((uVar13 & 0x80) == 0) {
      return;
    }
    uVar15 = uVar13 >> 5 & 1;
    uVar13 = (ushort)(uVar17 >> 5);
    if (uVar15 != uVar13) {
      if (uVar13 < uVar15) {
        return;
      }
      goto LAB_013146c6;
    }
    lVar8 = *(long *)(lVar7 + 8 + lVar11);
    if (lVar8 != lVar12) {
      if (lVar8 < lVar12) {
        return;
      }
      goto LAB_013146c6;
    }
    bVar3 = *(byte *)(lVar7 + 0x1c + lVar11);
    bVar22 = bVar3 < bVar1;
    if (bVar3 == bVar1) {
      bVar22 = *(ushort *)(lVar7 + 0x18 + lVar11) < uVar19;
    }
  }
  if (bVar22) {
    return;
  }
LAB_013146c6:
  if (uVar16 == uVar14) {
    lVar11 = 0;
  }
  else {
    lVar7 = param_1[7];
    uVar13 = *(ushort *)(*(long *)(lVar7 + 0x2c0) + (ulong)uVar14 * 2);
    lVar11 = 0x1869e7960;
    if ((-1 < (short)uVar13) &&
       (uVar15 = *(ushort *)(*(long *)(lVar7 + 0x2c0) + uVar21 * 2), -1 < (short)uVar15)) {
      uVar16 = (uint)uVar15;
      if ((uint)uVar13 < (uint)uVar15) {
        uVar16 = (uint)uVar13;
      }
      lVar11 = (ulong)*(ushort *)
                       (*(long *)(lVar7 + 0x2a8) +
                       (long)(int)((((uVar15 ^ uVar13) ^ uVar16) -
                                   (((int)((uVar16 - 1) * uVar16) >> 1) + uVar16)) +
                                  *(int *)(lVar7 + 0x2a0) * uVar16) * 2) * 100000;
    }
  }
  lVar12 = lVar12 + lVar11;
  if ((bVar2 & 1) != 0) {
    lVar7 = *(long *)param_1[6];
    lVar11 = uVar10 * 0x20;
    uVar13 = *(ushort *)(lVar7 + 0x1d + lVar11);
    uVar15 = uVar13 >> 8 & 1;
    if (uVar15 == bVar9) {
      if (*(long *)(lVar7 + lVar11) == lVar18) {
        if ((uVar13 & 0x80) == 0) {
          return;
        }
        uVar15 = uVar13 >> 5 & 1;
        uVar13 = (ushort)(uVar17 >> 5);
        if (uVar15 == uVar13) {
          lVar8 = *(long *)(lVar7 + 8 + lVar11);
          if (lVar8 == lVar12) {
            bVar3 = *(byte *)(lVar7 + 0x1c + lVar11);
            bVar22 = bVar3 < bVar1;
            if (bVar3 == bVar1) {
              bVar22 = *(ushort *)(lVar7 + 0x18 + lVar11) < uVar19;
            }
            if (bVar22) {
              return;
            }
          }
          else if (lVar8 < lVar12) {
            return;
          }
        }
        else if (uVar13 < uVar15) {
          return;
        }
      }
      else if (lVar18 < *(long *)(lVar7 + lVar11)) {
        return;
      }
    }
    else if (uVar15 < bVar9) {
      return;
    }
  }
  uStack_5c = (undefined1)*(ushort *)((long)plVar4 + 0x1d);
  *(byte *)(*(long *)param_1[5] + uVar10) = bVar2 | 1;
  lVar7 = *(long *)param_1[6];
  lVar11 = uVar10 * 0x20;
  *(long *)(lVar7 + lVar11) = lVar18;
  *(long *)(lVar7 + 8 + lVar11) = lVar12;
  *(long *)(lVar7 + 0x10 + lVar11) = lVar5 + lVar6;
  *(ushort *)(lVar7 + 0x18 + lVar11) = uVar19;
  *(ushort *)(lVar7 + 0x1a + lVar11) = uVar14;
  *(byte *)(lVar7 + 0x1c + lVar11) = bVar1;
  *(ushort *)(lVar7 + 0x1d + lVar11) = CONCAT11(bVar9,uStack_5c) | 0x80;
  plVar4 = (long *)param_1[8];
  iVar20 = *(int *)((long)plVar4 + 0xc);
  if (iVar20 == (int)plVar4[1]) {
    uVar16 = iVar20 + 1U;
    if ((int)(iVar20 + 1U) <= (int)((float)iVar20 * _DAT_037900f0)) {
      uVar16 = (int)((float)iVar20 * _DAT_037900f0);
    }
    lVar12 = (**(code **)(*(long *)plVar4[2] + 0x10))((long *)plVar4[2],(ulong)uVar16 * 4,4);
    *(int *)(lVar12 + (long)*(int *)((long)plVar4 + 0xc) * 4) = (int)uVar10;
    func_0x006168e0(lVar12,*plVar4,(long)*(int *)((long)plVar4 + 0xc) << 2);
    iVar20 = *(int *)((long)plVar4 + 0xc);
    *(undefined4 *)((long)plVar4 + 0xc) = 0;
    (**(code **)(*(long *)plVar4[2] + 0x18))((long *)plVar4[2],*plVar4);
    *plVar4 = lVar12;
    *(uint *)(plVar4 + 1) = uVar16;
  }
  else {
    *(int *)(*plVar4 + (long)iVar20 * 4) = (int)uVar10;
    iVar20 = *(int *)((long)plVar4 + 0xc);
  }
  *(int *)((long)plVar4 + 0xc) = iVar20 + 1;
  *(long *)param_1[9] = lVar18;
  *(byte *)param_1[10] = *(byte *)param_1[10] != 0 & bVar23;
  return;
}
