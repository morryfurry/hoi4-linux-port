/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_022ffc00(long *param_1,uint *param_2)

{
  long lVar1;
  int *piVar2;
  int *piVar3;
  int *piVar4;
  int *piVar5;
  ushort uVar6;
  ushort uVar7;
  ushort uVar8;
  long lVar9;
  code *pcVar10;
  undefined1 auVar11 [16];
  long *plVar12;
  int iVar13;
  ulong uVar14;
  long lVar15;
  ulong uVar16;
  ulong uVar17;
  uint uVar18;
  uint uVar19;
  uint uVar20;
  long lVar21;
  int iVar22;
  uint uVar23;
  long lVar24;
  ulong uVar25;
  int iVar26;
  long lVar27;
  uint uVar28;
  long lVar29;
  undefined1 auVar30 [16];
  undefined1 auVar31 [16];
  undefined1 auVar32 [16];
  undefined1 auVar33 [16];
  uint uVar34;
  undefined1 auVar35 [16];
  undefined1 auVar36 [16];
  undefined1 auVar37 [16];
  undefined1 auVar38 [16];
  undefined1 auVar39 [16];
  undefined1 auVar40 [16];
  undefined1 auVar41 [16];
  undefined1 auVar42 [16];
  undefined1 auVar43 [16];
  undefined1 auVar44 [16];
  long *plStack_98;
  undefined4 uStack_90;
  long lStack_88;
  uint *puStack_80;
  undefined8 uStack_78;
  uint uStack_6c;
  long lStack_68;
  uint uStack_5c;
  long lStack_58;
  long lStack_50;
  long lStack_48;
  undefined8 uStack_40;
  char cStack_31;
  
  puStack_80 = param_2;
  func_0x03730b80(&plStack_98);
  plVar12 = plStack_98;
  uVar18 = *(uint *)(param_1 + 3);
  uVar28 = uVar18 * 8 + 0x1f & 0xffffffe0;
  if (((cRam0000000004917e19 != '\0') && (DAT_046b7566 == '\0')) &&
     (iRam000000000491a168 < (int)((int)plStack_98[1] + uVar28))) {
    cStack_31 = '\0';
    DAT_046b7566 = func_0x0371b810(&UNK_03793b2c,&UNK_03bb2d22,0x36,1,&cStack_31,&DAT_046b7566);
    if (cStack_31 != '\0') {
      pcVar10 = (code *)swi(3);
      (*pcVar10)();
      return;
    }
  }
  uStack_40 = *plVar12;
  iVar13 = (int)plVar12[1];
  lVar1 = uStack_40 + iVar13;
  *(uint *)(plVar12 + 1) = uVar28 + iVar13;
  if (0 < (int)uVar18) {
    func_0x00615230(lVar1,0,(ulong)uVar18 << 3);
  }
  lStack_58 = lVar1;
  uStack_78 = func_0x02fdafc0();
  uVar18 = *puStack_80;
  uStack_6c = puStack_80[1];
  if (uVar18 != uStack_6c) {
    lVar1 = iVar13 + uStack_40;
    lVar21 = lStack_58;
    do {
      uVar16 = (ulong)uVar18;
      if (*(int *)(param_1[2] + 0x274) <= (int)uVar18) {
        uVar16 = 0;
      }
      if ((int)uVar18 < 1) {
        uVar16 = 0;
      }
      lVar9 = *(long *)(*(long *)(param_1[2] + 0x268) + uVar16 * 8);
      uStack_5c = uVar18;
      if ((*(int *)(lVar9 + 100) != 0) && ((*(byte *)(lVar9 + 0xd2) & 1) != 0)) {
        func_0x02fdd600(uStack_78,0xd,uVar18,puStack_80[1] - *puStack_80,0);
        auVar11 = _DAT_037952d0;
        iVar13 = *(int *)(lVar9 + 100);
        if (0 < iVar13) {
          uVar18 = *(uint *)(lVar9 + 0xc4);
          uStack_40 = CONCAT44(uStack_40._4_4_,uVar18);
          lVar24 = 0;
          uVar16 = 0;
          do {
            lVar15 = *(long *)(lVar9 + 0x58);
            uVar14 = (ulong)*(ushort *)(lVar15 + 4 + lVar24 * 6);
            if (uVar14 != 0) {
              uVar6 = *(ushort *)(lVar15 + 2 + lVar24 * 6);
              uVar25 = (ulong)uVar6;
              uVar17 = (ulong)*(ushort *)(lVar15 + lVar24 * 6);
              uVar14 = uVar14 + uVar17;
              lStack_50 = uVar25 - 1;
              lStack_48 = uVar25 + 1;
              do {
                uVar28 = (uint)uVar6;
                iVar13 = (int)uVar17;
                if (((uVar17 == 0) || (lVar15 = param_1[2], uVar17 == *(int *)(lVar15 + 0x40) - 1))
                   || ((uVar6 == 0 || (uVar20 = (uint)uVar6, *(int *)(lVar15 + 0x44) - 1U == uVar20)
                       ))) {
LAB_022fffc0:
                  iVar22 = (int)uVar16;
                  uVar16 = (ulong)(iVar22 + 1);
                  *(ulong *)(lVar21 + (long)iVar22 * 8) = uVar25 << 0x20 | uVar17;
                  *(undefined4 *)
                   (*param_1 + (long)(int)(*(int *)(param_1[2] + 0x40) * uVar28 + iVar13) * 4) = 1;
                }
                else {
                  lVar27 = uVar17 - 1;
                  lVar15 = *(long *)(lVar15 + 0x830);
                  iVar22 = *(int *)(lVar15 + 0x30);
                  lVar29 = (long)iVar22;
                  uVar19 = 0;
                  uVar23 = *(uint *)(lVar15 + 0x34);
                  if (((long)uVar17 <= lVar29) && (uVar23 != uVar28 && (int)uVar20 <= (int)uVar23))
                  {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) + (lVar29 * uVar25 + lVar27) * 2);
                  }
                  lVar21 = lStack_58;
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar19 = 0;
                  uVar34 = (uint)uVar6;
                  if (((long)uVar17 <= lVar29) && ((int)uVar28 <= (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) + (lVar29 * lStack_50 + lVar27) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar19 = 0;
                  if (((long)uVar17 <= lVar29) && ((int)lStack_48 < (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) + (lVar27 + lVar29 * lStack_48) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar19 = 0;
                  if (((long)uVar17 < lVar29) && ((int)uVar34 <= (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) +
                                    (long)(iVar22 * (int)lStack_50 + iVar13) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar19 = 0;
                  if (((long)uVar17 < lVar29) && ((int)lStack_48 < (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) +
                                    (long)(iVar22 * (int)lStack_48 + iVar13) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  lVar27 = uVar17 + 1;
                  uVar19 = 0;
                  iVar26 = (int)lVar27;
                  if ((lVar27 < lVar29) && ((int)uVar34 <= (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) +
                                    (long)(iVar22 * (int)lStack_50 + iVar26) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar19 = 0;
                  if ((lVar27 < lVar29) && (uVar23 != uVar20 && (int)uVar34 <= (int)uVar23)) {
                    uVar19 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) +
                                    (long)(int)(iVar22 * uVar20 + iVar26) * 2);
                  }
                  if (uVar19 != uVar18) goto LAB_022fffc0;
                  uVar20 = 0;
                  if ((lVar27 < lVar29) && ((int)lStack_48 < (int)uVar23)) {
                    uVar20 = (uint)*(ushort *)
                                    (*(long *)(lVar15 + 0x18) +
                                    (long)(iVar26 + iVar22 * (int)lStack_48) * 2);
                  }
                  if (uVar20 != uVar18) goto LAB_022fffc0;
                }
                uVar17 = uVar17 + 1;
              } while (uVar17 < uVar14);
              iVar13 = *(int *)(lVar9 + 100);
              lStack_68 = lVar24;
            }
            lVar24 = lVar24 + 1;
          } while (lVar24 < iVar13);
          lStack_88 = lVar9;
          if (0 < iVar13) {
            lVar24 = *(long *)(lVar9 + 0x58);
            lStack_68 = param_1[1];
            lStack_50 = param_1[2];
            uVar18 = (uint)uVar16;
            lVar15 = 0;
            uStack_40 = (ulong)uStack_40._4_4_ << 0x20;
            do {
              uVar6 = *(ushort *)(lVar24 + 4 + lVar15 * 6);
              if (uVar6 != 0) {
                uVar7 = *(ushort *)(lVar24 + 2 + lVar15 * 6);
                uVar8 = *(ushort *)(lVar24 + lVar15 * 6);
                uVar28 = (uint)uVar8;
                lStack_48 = *param_1;
                uVar20 = (uint)uVar7;
                do {
                  lVar27 = (long)(int)(*(int *)(lStack_50 + 0x40) * uVar20 + uVar28);
                  if (*(char *)(lStack_68 + lVar27) == '\0') {
                    if ((int)uVar18 < 1) {
                      uVar23 = 0xffffffff;
                    }
                    else {
                      if (uVar18 < 8) {
                        uVar23 = 0xffffffff;
                        uVar14 = 0;
                      }
                      else {
                        auVar31._8_4_ = 0xffffffff;
                        auVar31._0_8_ = 0xffffffffffffffff;
                        auVar31._12_4_ = 0xffffffff;
                        uVar14 = 0;
                        auVar32._8_4_ = 0xffffffff;
                        auVar32._0_8_ = 0xffffffffffffffff;
                        auVar32._12_4_ = 0xffffffff;
                        do {
                          piVar3 = (int *)(lVar1 + uVar14);
                          piVar4 = (int *)(lVar1 + 0x10 + uVar14);
                          piVar2 = (int *)(lVar1 + 0x20 + uVar14);
                          piVar5 = (int *)(lVar1 + 0x30 + uVar14);
                          auVar41._0_4_ = *piVar3 - uVar28;
                          auVar41._4_4_ = piVar3[2] - uVar28;
                          auVar41._8_4_ = *piVar4 - uVar28;
                          auVar41._12_4_ = piVar4[2] - uVar28;
                          auVar37._0_4_ = *piVar2 - uVar28;
                          auVar37._4_4_ = piVar2[2] - uVar28;
                          auVar37._8_4_ = *piVar5 - uVar28;
                          auVar37._12_4_ = piVar5[2] - uVar28;
                          auVar38._0_4_ = piVar3[1] - uVar20;
                          auVar38._4_4_ = piVar3[3] - uVar20;
                          auVar38._8_4_ = piVar4[1] - uVar20;
                          auVar38._12_4_ = piVar4[3] - uVar20;
                          auVar43._0_4_ = piVar2[1] - uVar20;
                          auVar43._4_4_ = piVar2[3] - uVar20;
                          auVar43._8_4_ = piVar5[1] - uVar20;
                          auVar43._12_4_ = piVar5[3] - uVar20;
                          auVar39._0_4_ =
                               auVar38._0_4_ * auVar38._0_4_ + auVar41._0_4_ * auVar41._0_4_;
                          auVar39._4_4_ =
                               auVar38._4_4_ * auVar38._4_4_ + auVar41._4_4_ * auVar41._4_4_;
                          auVar39._8_4_ =
                               (int)((auVar38._8_8_ & 0xffffffff) * (auVar38._8_8_ & 0xffffffff)) +
                               (int)((auVar41._8_8_ & 0xffffffff) * (auVar41._8_8_ & 0xffffffff));
                          auVar39._12_4_ =
                               auVar38._12_4_ * auVar38._12_4_ + auVar41._12_4_ * auVar41._12_4_;
                          auVar42._4_4_ = auVar43._4_4_;
                          auVar42._0_4_ = auVar43._4_4_;
                          auVar42._8_4_ = auVar43._12_4_;
                          auVar42._12_4_ = auVar43._12_4_;
                          auVar35._0_4_ =
                               auVar43._0_4_ * auVar43._0_4_ + auVar37._0_4_ * auVar37._0_4_;
                          auVar35._4_4_ =
                               auVar43._4_4_ * auVar43._4_4_ + auVar37._4_4_ * auVar37._4_4_;
                          auVar35._8_4_ =
                               (int)((auVar43._8_8_ & 0xffffffff) * (auVar43._8_8_ & 0xffffffff)) +
                               (int)((auVar37._8_8_ & 0xffffffff) * (auVar37._8_8_ & 0xffffffff));
                          auVar35._12_4_ =
                               (int)((auVar42._8_8_ & 0xffffffff) * (auVar42._8_8_ & 0xffffffff)) +
                               auVar37._12_4_ * auVar37._12_4_;
                          auVar38 = auVar39 ^ auVar11;
                          auVar43 = auVar31 ^ auVar11;
                          auVar44._0_4_ = -(uint)(auVar38._0_4_ < auVar43._0_4_);
                          auVar44._4_4_ = -(uint)(auVar38._4_4_ < auVar43._4_4_);
                          auVar44._8_4_ = -(uint)(auVar38._8_4_ < auVar43._8_4_);
                          auVar44._12_4_ = -(uint)(auVar38._12_4_ < auVar43._12_4_);
                          auVar31 = ~auVar44 & auVar31 | auVar39 & auVar44;
                          auVar38 = auVar35 ^ auVar11;
                          auVar39 = auVar32 ^ auVar11;
                          auVar40._0_4_ = -(uint)(auVar38._0_4_ < auVar39._0_4_);
                          auVar40._4_4_ = -(uint)(auVar38._4_4_ < auVar39._4_4_);
                          auVar40._8_4_ = -(uint)(auVar38._8_4_ < auVar39._8_4_);
                          auVar40._12_4_ = -(uint)(auVar38._12_4_ < auVar39._12_4_);
                          auVar32 = ~auVar40 & auVar32 | auVar35 & auVar40;
                          uVar14 = uVar14 + 0x40;
                        } while ((uVar16 * 8 & 0xffffffffffffffc0) != uVar14);
                        auVar38 = auVar31 ^ auVar11;
                        auVar39 = auVar32 ^ auVar11;
                        auVar36._0_4_ = -(uint)(auVar38._0_4_ < auVar39._0_4_);
                        auVar36._4_4_ = -(uint)(auVar38._4_4_ < auVar39._4_4_);
                        auVar36._8_4_ = -(uint)(auVar38._8_4_ < auVar39._8_4_);
                        auVar36._12_4_ = -(uint)(auVar38._12_4_ < auVar39._12_4_);
                        auVar38 = ~auVar36 & auVar32 | auVar31 & auVar36;
                        auVar30._0_8_ = auVar38._8_8_;
                        auVar30._8_4_ = auVar38._8_4_;
                        auVar30._12_4_ = auVar38._12_4_;
                        auVar31 = auVar38 ^ auVar11;
                        auVar32 = auVar30 ^ auVar11;
                        auVar33._0_4_ = -(uint)(auVar31._0_4_ < auVar32._0_4_);
                        auVar33._4_4_ = -(uint)(auVar31._4_4_ < auVar32._4_4_);
                        auVar33._8_4_ = -(uint)(auVar31._8_4_ < auVar32._8_4_);
                        auVar33._12_4_ = -(uint)(auVar31._12_4_ < auVar32._12_4_);
                        auVar31 = ~auVar33 & auVar30 | auVar38 & auVar33;
                        uVar19 = auVar31._4_4_;
                        uVar23 = auVar31._0_4_;
                        uVar34 = -(uint)((int)(uVar23 ^ auVar11._0_4_) <
                                        (int)(uVar19 ^ auVar11._0_4_));
                        uVar23 = ~uVar34 & uVar19 | uVar23 & uVar34;
                        uVar14 = (ulong)(uVar18 & 0xfffffff8);
                        if ((uVar18 & 0xfffffff8) == uVar16) goto LAB_023000cb;
                      }
                      uVar19 = uVar23;
                      do {
                        iVar13 = *(int *)(lVar1 + uVar14 * 8) - uVar28;
                        iVar22 = *(int *)(lVar1 + 4 + uVar14 * 8) - (uint)uVar7;
                        uVar23 = iVar22 * iVar22 + iVar13 * iVar13;
                        if (uVar19 <= uVar23) {
                          uVar23 = uVar19;
                        }
                        uVar14 = uVar14 + 1;
                        uVar19 = uVar23;
                      } while (uVar16 != uVar14);
                    }
LAB_023000cb:
                    uVar19 = (uint)uStack_40;
                    if ((uint)uStack_40 < uVar23) {
                      uVar19 = uVar23;
                    }
                    uStack_40 = CONCAT44(uStack_40._4_4_,uVar19);
                    *(uint *)(lStack_48 + lVar27 * 4) = uVar23;
                    lVar21 = lStack_58;
                  }
                  uVar28 = uVar28 + 1;
                } while (uVar28 < (uint)uVar6 + (uint)uVar8);
                iVar13 = *(int *)(lVar9 + 100);
              }
              lVar15 = lVar15 + 1;
            } while (lVar15 < iVar13);
            if (((uint)uStack_40 != 0) && (0 < iVar13)) {
              lVar24 = 0;
              do {
                lVar15 = *(long *)(lVar9 + 0x58);
                uVar6 = *(ushort *)(lVar15 + 4 + lVar24 * 6);
                if (uVar6 != 0) {
                  uVar7 = *(ushort *)(lVar15 + 2 + lVar24 * 6);
                  uVar8 = *(ushort *)(lVar15 + lVar24 * 6);
                  uVar16 = (ulong)uVar8;
                  do {
                    lVar15 = (long)*(int *)(param_1[2] + 0x40) * (ulong)uVar7;
                    uVar14 = ((long)*(int *)(*param_1 + (uVar16 + lVar15) * 4) * 10000000000) /
                             ((long)(int)(uint)uStack_40 * 100000);
                    if ((long)uVar14 < 0) {
                      uVar17 = 0;
LAB_02300372:
                      uVar14 = uVar17;
                    }
                    else {
                      uVar17 = 100000;
                      if (100000 < uVar14) goto LAB_02300372;
                    }
                    *(char *)(uVar16 + lVar15 + param_1[1]) =
                         (char)((ulong)((uint)((int)uVar14 * 0xff) >> 5) / 0xc35);
                    uVar16 = uVar16 + 1;
                  } while ((uint)uVar16 < (uint)uVar6 + (uint)uVar8);
                  iVar13 = *(int *)(lVar9 + 100);
                }
                lVar24 = lVar24 + 1;
              } while (lVar24 < iVar13);
            }
          }
        }
      }
      uVar18 = uStack_5c + 1;
    } while (uVar18 != uStack_6c);
  }
  func_0x02fdd600(uStack_78,0xd,1,1,0);
  *(undefined4 *)(plStack_98 + 1) = uStack_90;
  return;
}
