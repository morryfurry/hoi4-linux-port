/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_015b4b10(long *param_1,int *param_2)

{
  int iVar1;
  long lVar2;
  long lVar3;
  long lVar4;
  int *piVar5;
  uint uVar6;
  float fVar7;
  int iVar8;
  char cVar9;
  int iVar10;
  byte bVar11;
  long lVar12;
  long lVar13;
  long lVar14;
  long lVar15;
  bool bVar16;
  uint uVar17;
  uint uVar18;
  float fVar19;
  float fVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  float fVar24;
  float fVar25;
  float fVar26;
  
  fVar7 = _UNK_03a64de8;
  uVar6 = _DAT_03875ef8;
  lVar14 = (long)*param_2;
  iVar1 = param_2[1];
  if (*param_2 != iVar1) {
    lVar2 = *param_1;
    do {
      lVar3 = *(long *)(*(long *)param_1[1] + lVar14 * 8);
      fVar24 = (float)*(int *)(lVar3 + 0x88);
      fVar25 = (float)*(int *)(lVar3 + 0x8c);
      fVar26 = (float)(*(int *)(lVar3 + 0x88) + *(int *)(lVar3 + 0x90));
      lVar4 = *(long *)(lVar2 + 0x20);
      fVar23 = (float)(*(int *)(lVar3 + 0x8c) + *(int *)(lVar3 + 0x94));
      lVar12 = lVar4 + 0x10;
      bVar16 = false;
      iVar10 = 0;
      iVar8 = 0;
      lVar13 = lVar12;
      fVar22 = _DAT_03875ef4;
      do {
        cVar9 = (char)iVar10;
        if (iVar8 == 2) {
          if ((*(char *)(lVar4 + 0x6f8) == '\0') ||
             (lVar15 = lVar4 + 0x450, *(char *)(lVar4 + 0x671) == '\0')) break;
LAB_015b4c43:
          fVar19 = *(float *)(lVar15 + 0x180) - (float)*(int *)(lVar3 + 0xb8);
          fVar21 = (*(float *)(lVar15 + 0x184) - fVar7) * _DAT_03799194;
          fVar20 = *(float *)(lVar15 + 0x188) - (float)*(int *)(lVar3 + 0xbc);
          fVar19 = fVar20 * fVar20 + fVar19 * fVar19 + fVar21 * fVar21;
          uVar17 = -(uint)(0.0 < *(float *)(lVar15 + 0x1c0));
          uVar18 = -(uint)(0.0 < *(float *)(lVar15 + 0x1b8));
          lVar12 = lVar15;
          if ((0.0 < (float)(~uVar17 & (uint)fVar23 | uVar17 & (uint)fVar25) *
                     *(float *)(lVar15 + 0x1c0) +
                     (float)(~uVar18 & (uint)fVar26 | uVar18 & (uint)fVar24) *
                     *(float *)(lVar15 + 0x1b8) +
                     (float)(~-(uint)(0.0 < *(float *)(lVar15 + 0x1bc)) & uVar6) *
                     *(float *)(lVar15 + 0x1bc) + *(float *)(lVar15 + 0x1c4)) ||
             (((uVar17 = -(uint)(0.0 < *(float *)(lVar15 + 0x1d0)),
               uVar18 = -(uint)(0.0 < *(float *)(lVar15 + 0x1c8)),
               0.0 < (float)(~uVar17 & (uint)fVar23 | uVar17 & (uint)fVar25) *
                     *(float *)(lVar15 + 0x1d0) +
                     (float)(~uVar18 & (uint)fVar26 | uVar18 & (uint)fVar24) *
                     *(float *)(lVar15 + 0x1c8) +
                     (float)(~-(uint)(0.0 < *(float *)(lVar15 + 0x1cc)) & uVar6) *
                     *(float *)(lVar15 + 0x1cc) + *(float *)(lVar15 + 0x1d4) ||
               (uVar17 = -(uint)(0.0 < *(float *)(lVar15 + 0x1e0)),
               uVar18 = -(uint)(0.0 < *(float *)(lVar15 + 0x1d8)),
               0.0 < (float)(~uVar17 & (uint)fVar23 | uVar17 & (uint)fVar25) *
                     *(float *)(lVar15 + 0x1e0) +
                     (float)(~uVar18 & (uint)fVar26 | uVar18 & (uint)fVar24) *
                     *(float *)(lVar15 + 0x1d8) +
                     (float)(~-(uint)(0.0 < *(float *)(lVar15 + 0x1dc)) & uVar6) *
                     *(float *)(lVar15 + 0x1dc) + *(float *)(lVar15 + 0x1e4))) ||
              (uVar17 = -(uint)(0.0 < *(float *)(lVar15 + 0x1f0)),
              uVar18 = -(uint)(0.0 < *(float *)(lVar15 + 0x1e8)),
              0.0 < (float)(~uVar17 & (uint)fVar23 | uVar17 & (uint)fVar25) *
                    *(float *)(lVar15 + 0x1f0) +
                    (float)(~uVar18 & (uint)fVar26 | uVar18 & (uint)fVar24) *
                    *(float *)(lVar15 + 0x1e8) +
                    (float)(~-(uint)(0.0 < *(float *)(lVar15 + 0x1ec)) & uVar6) *
                    *(float *)(lVar15 + 0x1ec) + *(float *)(lVar15 + 500))))) {
            if (0.0 <= fVar22) goto LAB_015b4be6;
          }
          else {
            if ((bVar16) && (fVar22 <= fVar19)) goto LAB_015b4be6;
            bVar16 = true;
            lVar13 = lVar15;
            iVar10 = iVar8;
          }
        }
        else {
          if (iVar8 != 1) {
            lVar15 = lVar12;
            goto LAB_015b4c43;
          }
          if ((*(char *)(lVar4 + 0x6f8) != '\0') &&
             (lVar15 = lVar4 + 0x230, *(char *)(lVar4 + 0x670) != '\0')) goto LAB_015b4c43;
          lVar15 = lVar12;
LAB_015b4be6:
          lVar12 = lVar15;
          fVar19 = fVar22;
        }
        cVar9 = (char)iVar10;
        iVar8 = iVar8 + 1;
        fVar22 = fVar19;
      } while (iVar8 != 3);
      bVar11 = *(byte *)(*(long *)(*(long *)(lVar2 + 0x68) + lVar14 * 8) + 0x1761) & 2;
      *(byte *)(*(long *)param_1[2] + lVar14) =
           *(byte *)(*(long *)param_1[2] + lVar14) |
           (byte)(1 << (cVar9 + 2U & 0x1f)) | bVar16 * '\x02';
      if (bVar16 != false || bVar11 != 0) {
        piVar5 = (int *)param_1[3];
        LOCK();
        iVar10 = *piVar5;
        *piVar5 = *piVar5 + 1;
        UNLOCK();
        lVar12 = *(long *)param_1[4];
        *(int *)(lVar12 + (long)iVar10 * 0x10) = (int)lVar14;
        *(long *)(lVar12 + 8 + (long)iVar10 * 0x10) = lVar13;
      }
      if ((!bVar16 & bVar11 >> 1) != 0) {
        piVar5 = (int *)param_1[5];
        LOCK();
        iVar10 = *piVar5;
        *piVar5 = *piVar5 + 1;
        UNLOCK();
        *(int *)(*(long *)param_1[6] + (long)iVar10 * 4) = (int)lVar14;
      }
      lVar14 = lVar14 + 1;
    } while (iVar1 != (int)lVar14);
  }
  return;
}
