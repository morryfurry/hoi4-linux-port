/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_028c2e50(long param_1,uint param_2,long *param_3)

{
  byte *pbVar1;
  undefined4 *puVar2;
  undefined4 uVar3;
  int iVar4;
  code *pcVar5;
  long *plVar6;
  long *plVar7;
  char cVar8;
  ushort uVar9;
  int iVar10;
  undefined8 uVar11;
  long lVar12;
  undefined1 *puVar13;
  ushort *puVar14;
  long lVar15;
  long lVar16;
  undefined4 *puVar17;
  ulong *puVar18;
  ulong *puVar19;
  byte bVar20;
  uint uVar21;
  ulong uVar22;
  int *piVar23;
  long lVar24;
  int *piVar25;
  ulong uVar26;
  ulong uVar27;
  uint uVar28;
  ulong uVar29;
  undefined4 *puVar30;
  undefined4 *puVar31;
  long in_FS_OFFSET;
  bool bVar32;
  long *plStack_120;
  code *pcStack_118;
  undefined4 *puStack_110;
  ulong uStack_108;
  long *plStack_100;
  undefined4 uStack_f8;
  undefined4 auStack_f0 [2];
  ulong uStack_e8;
  int *piStack_e0;
  long lStack_d8;
  long *plStack_d0;
  long lStack_c8;
  int aiStack_c0 [2];
  ulong uStack_b8;
  undefined1 *puStack_b0;
  long *plStack_a8;
  long lStack_a0;
  undefined1 auStack_98 [16];
  long *plStack_88;
  uint uStack_7c;
  char cStack_78;
  undefined7 uStack_77;
  long lStack_70;
  ushort uStack_68;
  undefined2 uStack_66;
  short sStack_64;
  short sStack_62;
  undefined4 uStack_60;
  ulong uStack_58;
  long lStack_50;
  undefined2 uStack_48;
  ushort uStack_46;
  short sStack_44;
  short sStack_42;
  undefined1 uStack_40;
  byte bStack_3f;
  uint uStack_34;
  
  plStack_d0 = param_3;
  uStack_7c = param_2;
  func_0x00f70d60(&plStack_120);
  auStack_98 = (undefined1  [16])0x0;
  plStack_88 = plStack_120;
  uVar11 = (**(code **)(*plStack_120 + 0x10))(plStack_120,0x2000,8);
  func_0x006168e0(uVar11,auStack_98._0_8_,(long)(int)auStack_98._12_4_ << 5);
  (**(code **)(*plStack_88 + 0x18))(plStack_88,auStack_98._0_8_);
  auStack_98._8_4_ = 0x100;
  auStack_98._0_8_ = uVar11;
  if (cRam0000000004917e19 != '\0') {
    bVar32 = true;
    if ((DAT_0464c9c8 == '\0') && (_DAT_046b6a70 == (long *)0x0)) {
      cStack_78 = '\0';
      DAT_0464c9c8 = func_0x0371b810(&UNK_0379088c,&UNK_03bb2d22,0x464,1,&cStack_78,&DAT_0464c9c8);
      if (cStack_78 != '\0') {
        pcVar5 = (code *)swi(3);
        (*pcVar5)();
        return;
      }
      bVar32 = cRam0000000004917e19 != '\0';
    }
    if ((bVar32) && (DAT_0464c9c9 == '\0')) {
      if (PTR__ZTHN17CCurrentGameState18_ThreadForbidCountE_0461bd98 != (undefined *)0x0) {
        func_0x00617180();
      }
      if (*(int *)(in_FS_OFFSET + -0x1914) != 0) {
        cStack_78 = '\0';
        DAT_0464c9c9 = func_0x0371b810(&UNK_037908b4,&UNK_03bb2d22,0x465,1,&cStack_78,&DAT_0464c9c9)
        ;
        if (cStack_78 != '\0') {
          pcVar5 = (code *)swi(3);
          (*pcVar5)();
          return;
        }
      }
    }
  }
  lStack_d8 = _DAT_046b6a70[0x7a];
  plStack_a8 = _DAT_046b6a70;
  lVar12 = (**(code **)(*_DAT_046b6a70 + 0x50))(_DAT_046b6a70,uStack_7c);
  if (*(int *)(lVar12 + 0x1a8) == 0) {
    lVar12 = 0;
  }
  else {
    iVar10 = func_0x00eaa930(lVar12 + 0x1a8);
    lVar12 = (long)iVar10;
  }
  lStack_c8 = *(long *)(*(long *)(*(long *)(lStack_d8 + 0x100) + lVar12 * 8) + 0x80);
  func_0x03730b80(&plStack_100);
  plVar6 = plStack_100;
  iVar10 = *(int *)((long)plStack_a8 + 700);
  uVar21 = iVar10 * 4 + 0x1fU & 0xffffffe0;
  if (((cRam0000000004917e19 != '\0') && (DAT_046bacfe == '\0')) &&
     (iRam000000000491a168 < (int)((int)plStack_100[1] + uVar21))) {
    cStack_78 = '\0';
    DAT_046bacfe = func_0x0371b810(&UNK_03793b2c,&UNK_03bb2d22,0x36,1,&cStack_78,&DAT_046bacfe);
    if (cStack_78 != '\0') {
      pcVar5 = (code *)swi(3);
      (*pcVar5)();
      return;
    }
  }
  plVar7 = plStack_100;
  lVar12 = *plVar6;
  lVar24 = (long)(int)plVar6[1];
  puVar31 = (undefined4 *)(lVar12 + lVar24);
  *(uint *)(plVar6 + 1) = uVar21 + (int)plVar6[1];
  if (0 < iVar10) {
    *puVar31 = 0;
    if (iVar10 - 1U != 0) {
      uVar26 = (ulong)(iVar10 - 1U);
      puVar31[1] = 0;
      if ((uVar26 != 1) && (puVar31[2] = 0, uVar26 != 2)) {
        puVar30 = puVar31 + uVar26 + 1;
        puVar31[3] = 0;
        if (puVar30 != puVar31 + 4) {
          puVar31[4] = 0;
          if (puVar30 != puVar31 + 5) {
            puVar31[5] = 0;
            if (puVar30 != puVar31 + 6) {
              puVar31[6] = 0;
              puVar17 = puVar31 + 7;
              if (puVar30 != puVar17) {
                uVar27 = uVar26 + 0x3ffffffffffffff9 & 0x3fffffffffffffff;
                if ((6 < uVar27) &&
                   ((lVar24 + lVar12 + 4U <= lVar24 + lVar12 + 0x1cU ||
                    ((undefined4 *)(lVar24 + uVar26 * 4 + lVar12 + 4) <= puVar31)))) {
                  uVar27 = uVar27 + 1;
                  uVar29 = uVar27 & 0xfffffffffffffff8;
                  uVar26 = (uVar29 - 8 >> 3) + 1;
                  if (uVar29 - 8 == 0) {
                    lVar12 = 0;
                  }
                  else {
                    uVar22 = uVar26 & 0x3ffffffffffffffe;
                    uVar3 = *(undefined4 *)(lVar12 + lVar24);
                    lVar24 = lVar24 + lVar12;
                    lVar12 = 0;
                    do {
                      puVar2 = (undefined4 *)(lVar24 + 0x1c + lVar12 * 4);
                      *puVar2 = uVar3;
                      puVar2[1] = uVar3;
                      puVar2[2] = uVar3;
                      puVar2[3] = uVar3;
                      puVar2 = (undefined4 *)(lVar24 + 0x2c + lVar12 * 4);
                      *puVar2 = uVar3;
                      puVar2[1] = uVar3;
                      puVar2[2] = uVar3;
                      puVar2[3] = uVar3;
                      puVar2 = (undefined4 *)(lVar24 + 0x3c + lVar12 * 4);
                      *puVar2 = uVar3;
                      puVar2[1] = uVar3;
                      puVar2[2] = uVar3;
                      puVar2[3] = uVar3;
                      puVar2 = (undefined4 *)(lVar24 + 0x4c + lVar12 * 4);
                      *puVar2 = uVar3;
                      puVar2[1] = uVar3;
                      puVar2[2] = uVar3;
                      puVar2[3] = uVar3;
                      lVar12 = lVar12 + 0x10;
                      uVar22 = uVar22 - 2;
                    } while (uVar22 != 0);
                  }
                  if ((uVar26 & 1) != 0) {
                    uVar3 = *puVar31;
                    puVar2 = puVar17 + lVar12;
                    *puVar2 = uVar3;
                    puVar2[1] = uVar3;
                    puVar2[2] = uVar3;
                    puVar2[3] = uVar3;
                    puVar2 = puVar31 + lVar12 + 0xb;
                    *puVar2 = uVar3;
                    puVar2[1] = uVar3;
                    puVar2[2] = uVar3;
                    puVar2[3] = uVar3;
                  }
                  if (uVar27 == uVar29) goto LAB_028c323f;
                  puVar17 = puVar17 + uVar29;
                }
                do {
                  *puVar17 = *puVar31;
                  puVar17 = puVar17 + 1;
                } while (puVar17 != puVar30);
              }
            }
          }
        }
      }
    }
  }
LAB_028c323f:
  iVar10 = *(int *)((long)plStack_a8 + 700);
  uVar21 = iVar10 + 0x1fU & 0xffffffe0;
  if (((cRam0000000004917e19 != '\0') && (DAT_0464d595 == '\0')) &&
     (iRam000000000491a168 < (int)((int)plStack_100[1] + uVar21))) {
    cStack_78 = '\0';
    DAT_0464d595 = func_0x0371b810(&UNK_03793b2c,&UNK_03bb2d22,0x36,1,&cStack_78,&DAT_0464d595);
    if (cStack_78 != '\0') {
      pcVar5 = (code *)swi(3);
      (*pcVar5)();
      return;
    }
  }
  puVar13 = (undefined1 *)((long)(int)plVar7[1] + *plVar7);
  *(uint *)(plVar7 + 1) = uVar21 + (int)plVar7[1];
  if (0 < iVar10) {
    *puVar13 = 0;
    if (iVar10 + -1 != 0) {
      func_0x00615230(puVar13 + 1,0,iVar10 + -1);
    }
  }
  puStack_b0 = puVar13;
  if ((long)*(int *)(param_1 + 0xc) != 0) {
    lVar12 = (long)*(int *)(param_1 + 0xc) << 5;
    do {
      func_0x028c4a70(auStack_98);
      lVar12 = lVar12 + -0x20;
    } while (lVar12 != 0);
  }
  if (auStack_98._12_4_ != 0) {
    puVar13 = puStack_b0;
    puStack_110 = puVar31;
    do {
      func_0x028c4c20(&cStack_78,auStack_98);
      bVar20 = 1;
      if ((uStack_60 & 0x100) == 0) {
        if ((uStack_60 & 0x400) == 0) {
          bVar20 = 4;
          if ((uStack_60 & 0x800) != 0) goto LAB_028c3362;
          if ((cRam0000000004917e19 != '\0') && (DAT_046bacfd == '\0')) {
            uStack_58 = uStack_58 & 0xffffffffffffff00;
            DAT_046bacfd = func_0x0371b810(&UNK_03aa2021,&UNK_03bb2d22,0x4c,1,&uStack_58,
                                           &DAT_046bacfd);
            if ((char)uStack_58 != '\0') {
              pcVar5 = (code *)swi(3);
              (*pcVar5)();
              return;
            }
          }
        }
        bVar20 = 2;
      }
LAB_028c3362:
      uVar26 = (ulong)uStack_68;
      if ((puVar13[uVar26] & bVar20) == 0) {
        if ((uStack_60 & 0x400) == 0) {
          if ((uStack_60 & 0x800) != 0) {
            if (((cRam0000000004917e19 != '\0') && (DAT_046bacf9 == '\0')) &&
               (*(short *)((long)puVar31 + uVar26 * 4 + 2) != 0)) {
              uStack_58 = (ulong)uStack_58._1_7_ << 8;
              DAT_046bacf9 = func_0x0371b810(&UNK_03aa1f4e,&UNK_03bb2d22,0x5d,1,&uStack_58,
                                             &DAT_046bacf9);
              if ((char)uStack_58 != '\0') {
                pcVar5 = (code *)swi(3);
                (*pcVar5)();
                return;
              }
              uVar26 = (ulong)uStack_68;
            }
            *(undefined2 *)((long)puVar31 + uVar26 * 4 + 2) = uStack_66;
          }
        }
        else {
          if (((cRam0000000004917e19 != '\0') && (DAT_046bacf8 == '\0')) &&
             (*(short *)(puVar31 + uVar26) != 0)) {
            uStack_58 = (ulong)uStack_58._1_7_ << 8;
            DAT_046bacf8 = func_0x0371b810(&UNK_03aa1f10,&UNK_03bb2d22,0x58,1,&uStack_58,
                                           &DAT_046bacf8);
            if ((char)uStack_58 != '\0') {
              pcVar5 = (code *)swi(3);
              (*pcVar5)();
              return;
            }
            uVar26 = (ulong)uStack_68;
          }
          *(undefined2 *)(puVar31 + uVar26) = uStack_66;
        }
        puVar13[uVar26] = puVar13[uVar26] | bVar20;
        if (((uStack_60 & 0x100) == 0) || (uStack_68 == uStack_7c)) {
          lVar12 = (**(code **)(*plStack_a8 + 0x50))();
          auStack_f0[0] = *(undefined4 *)(lVar12 + 0x1a8);
          uVar11 = func_0x00eaa230(auStack_f0);
          lVar24 = func_0x00e88e40(uVar11);
          uStack_58 = 0;
          uVar21 = *(uint *)(lVar24 + 0x94);
          uVar26 = (ulong)((uint)uStack_68 + (uint)uStack_68 * 0xc + 2 & uVar21);
          lVar12 = *(long *)(lVar24 + 0x88);
          if (*(char *)(lVar12 + 4 + uVar26 * 0x18) != '\0') {
            bVar20 = 1;
            lVar15 = lVar12 + uVar26 * 0x18;
            do {
              if ((*(uint *)(lVar15 + 8) == (uint)uStack_68) && (*(int *)(lVar15 + 0xc) == 2)) {
                uVar28 = (uint)*(byte *)(lVar24 + 0x98);
                lVar24 = (long)(int)(uVar21 + uVar28 + 1);
                goto LAB_028c3896;
              }
              bVar20 = bVar20 + 1;
              pbVar1 = (byte *)(lVar15 + 0x1c);
              lVar15 = lVar15 + 0x18;
            } while (bVar20 <= *pbVar1);
          }
          uVar28 = (uint)*(byte *)(lVar24 + 0x98);
          lVar24 = (long)(int)(uVar21 + uVar28 + 1);
          lVar15 = lVar12 + lVar24 * 0x18;
LAB_028c3896:
          puVar19 = (ulong *)(lVar15 + 0x10);
          if (lVar15 == lVar12 + lVar24 * 0x18) {
            puVar19 = &uStack_58;
          }
          uStack_58 = 0;
          uVar26 = (ulong)((uint)uStack_68 + (uint)uStack_68 * 0xc + 3 & uVar21);
          if (*(char *)(lVar12 + 4 + uVar26 * 0x18) != '\0') {
            bVar20 = 1;
            lVar24 = lVar12 + uVar26 * 0x18;
            do {
              if ((*(uint *)(lVar24 + 8) == (uint)uStack_68) && (*(int *)(lVar24 + 0xc) == 3)) {
                lVar15 = (long)(int)(uVar28 + uVar21 + 1);
                goto LAB_028c391b;
              }
              bVar20 = bVar20 + 1;
              pbVar1 = (byte *)(lVar24 + 0x1c);
              lVar24 = lVar24 + 0x18;
            } while (bVar20 <= *pbVar1);
          }
          lVar15 = (long)(int)(uVar28 + uVar21 + 1);
          lVar24 = lVar12 + lVar15 * 0x18;
LAB_028c391b:
          puVar18 = (ulong *)(lVar24 + 0x10);
          if (lVar24 == lVar12 + lVar15 * 0x18) {
            puVar18 = &uStack_58;
          }
          uStack_108 = *puVar18;
          if ((long)*puVar18 < (long)*puVar19) {
            uStack_108 = *puVar19;
          }
          bVar20 = uStack_60._1_1_;
          uVar26 = (ulong)uStack_60._1_1_;
          if ((uStack_60 & 0x500) != 0) {
            if (cRam0000000004917e19 != '\0') {
              bVar32 = true;
              if ((DAT_0464c9c8 == '\0') && (_DAT_046b6a70 == (long *)0x0)) {
                uStack_58 = 0;
                DAT_0464c9c8 = func_0x0371b810(&UNK_0379088c,&UNK_03bb2d22,0x464,1,&uStack_58,
                                               &DAT_0464c9c8);
                if ((char)uStack_58 != '\0') {
                  pcVar5 = (code *)swi(3);
                  (*pcVar5)();
                  return;
                }
                bVar32 = cRam0000000004917e19 != '\0';
              }
              if ((bVar32) && (DAT_0464c9c9 == '\0')) {
                if (PTR__ZTHN17CCurrentGameState18_ThreadForbidCountE_0461bd98 != (undefined *)0x0)
                {
                  func_0x00617180();
                }
                if (*(int *)(in_FS_OFFSET + -0x1914) != 0) {
                  uStack_58 = uStack_58 & 0xffffffffffffff00;
                  DAT_0464c9c9 = func_0x0371b810(&UNK_037908b4,&UNK_03bb2d22,0x465,1,&uStack_58,
                                                 &DAT_0464c9c9);
                  if ((char)uStack_58 != '\0') {
                    pcVar5 = (code *)swi(3);
                    (*pcVar5)();
                    return;
                  }
                }
              }
            }
            lVar12 = _DAT_046b6a70[0x7b];
            lVar24 = *(long *)(*(long *)(lVar12 + 8) + (ulong)uStack_68 * 8);
            if ((((lVar24 != 0) && (*(int *)(lVar24 + 0x68) < 1)) &&
                (lVar15 = func_0x01315f80(lVar24), 0 < lVar15)) &&
               ((long)*(int *)(lVar24 + 0x44) != 0)) {
              piVar23 = *(int **)(lVar24 + 0x38);
              piVar25 = piVar23 + (long)*(int *)(lVar24 + 0x44) * 2;
              uStack_e8 = CONCAT71(uStack_e8._1_7_,bVar20);
              piStack_e0 = piVar25;
              lStack_a0 = lVar15;
              do {
                iVar10 = *piVar23;
                uVar27 = (ulong)iVar10;
                lVar24 = *(long *)(*(long *)(lVar12 + 8) + uVar27 * 8);
                if (((lVar24 != 0) && (*(int *)(lVar24 + 0x68) < 1)) &&
                   ((puStack_b0[uVar27 & 0xffff] & 2) == 0)) {
                  uStack_34 = piVar23[1];
                  lVar24 = (**(code **)(*plStack_a8 + 0x50))(plStack_a8,iVar10);
                  aiStack_c0[0] = *(int *)(lVar24 + 0x1a8);
                  uStack_b8 = CONCAT62(uStack_b8._2_6_,(short)iVar10);
                  if (aiStack_c0[0] == 0) {
                    iVar10 = 0;
                  }
                  else {
                    iVar10 = func_0x00eaa930(aiStack_c0);
                  }
                  if (*(char *)(*(long *)(lStack_c8 + 0xc0) + (long)iVar10) == '\0') {
                    iVar10 = *(int *)(lStack_c8 + 0xe4);
                    if (0 < iVar10) {
                      lVar15 = 0;
                      lVar24 = 0;
                      do {
                        iVar4 = *(int *)(*(long *)(lStack_c8 + 0xd8) + lVar15);
                        if (iVar4 == aiStack_c0[0]) {
LAB_028c4001:
                          if ((int)lVar24 != -1) goto LAB_028c3f2b;
                          break;
                        }
                        if ((iVar4 != 0) && (aiStack_c0[0] != 0)) {
                          cVar8 = func_0x00eab2a0(*(long *)(lStack_c8 + 0xd8) + lVar15);
                          if (cVar8 != '\0') goto LAB_028c4001;
                          iVar10 = *(int *)(lStack_c8 + 0xe4);
                        }
                        lVar24 = lVar24 + 1;
                        lVar15 = lVar15 + 4;
                      } while (lVar24 < iVar10);
                    }
                  }
                  else {
LAB_028c3f2b:
                    lVar15 = lStack_a0;
                    lVar24 = *(long *)(lStack_d8 + 0x10);
                    lVar16 = uVar27 * 0x20;
                    bVar32 = true;
                    if (*(char *)(lVar24 + 0x14 + lVar16) == '\0' &&
                        *(char *)(lVar24 + 0x15 + lVar16) == '\0') {
                      bVar32 = *(short *)(lVar24 + 0x12 + lVar16) != 0;
                    }
                    bVar20 = *(byte *)(lVar24 + 0x18 + lVar16);
                    lVar24 = func_0x01356440(uStack_34,lStack_a0);
                    lStack_50 = lVar15;
                    if (CONCAT71(uStack_77,cStack_78) <= lVar24) {
                      uStack_34 = uStack_60;
                      lVar24 = CONCAT71(uStack_77,cStack_78);
                      lStack_50 = lStack_70;
                    }
                    sStack_44 = -1;
                    uStack_48 = (undefined2)uStack_b8;
                    uStack_46 = uStack_68;
                    uStack_58 = lVar24 - uStack_108;
                    uStack_40 = (undefined1)uStack_34;
                    bStack_3f = bStack_3f & 0xf0 | bVar32 | bVar20 & 1 | 4;
                    sStack_42 = sStack_62 + 1;
                    func_0x028c4f30(auStack_98,&uStack_58);
                  }
                  uVar26 = uStack_e8 & 0xff;
                  piVar25 = piStack_e0;
                }
                piVar23 = piVar23 + 2;
              } while (piVar23 != piVar25);
            }
          }
          if ((uVar26 & 9) != 0) {
            piStack_e0 = piRam00000000046b7418;
            lStack_a0 = *(long *)(*(long *)(piRam00000000046b7418 + 0x9a) + (ulong)uStack_68 * 8);
            if ((*(int *)(lStack_a0 + 0x34) != 0) && ((long)*(int *)(lStack_a0 + 0x7c) != 0)) {
              lVar12 = *(long *)(lStack_a0 + 0x70);
              lVar24 = (long)*(int *)(lStack_a0 + 0x7c) * 0x30 + lVar12;
              do {
                uVar21 = *(uint *)(lVar12 + 8);
                if ((puStack_b0[(ulong)uVar21 & 0xffff] & 4) == 0) {
                  uVar26 = *(ulong *)(*(long *)(piStack_e0 + 0x9a) + (long)(int)uVar21 * 8);
                  if (*(int *)(uVar26 + 0x34) != 0) {
                    lVar15 = *(long *)(lStack_d8 + 0x10);
                    lVar16 = (long)(int)uVar21 * 0x20;
                    uStack_34._0_1_ = true;
                    if (*(char *)(lVar15 + 0x14 + lVar16) == '\0' &&
                        *(char *)(lVar15 + 0x15 + lVar16) == '\0') {
                      uStack_34._0_1_ = *(short *)(lVar15 + 0x12 + lVar16) != 0;
                    }
                    bVar20 = *(byte *)(lVar15 + 0x18 + lVar16);
                    uVar27 = CONCAT71(uStack_77,cStack_78);
                    uStack_b8 = (ulong)uVar21;
                    uVar29 = func_0x01356440(uRam00000000046b4b58);
                    uStack_34 = CONCAT31(uStack_34._1_3_,(byte)uStack_34 | bVar20 & 1);
                    if ((long)uVar27 < (long)uVar29) {
                      uVar29 = uVar27;
                    }
                    if ((uStack_60 & 0x100) == 0) {
                      if (((cRam0000000004917e19 != '\0') && (DAT_046bacfb == '\0')) &&
                         (sStack_64 < 0)) {
                        uStack_58 = uStack_58 & 0xffffffffffffff00;
                        DAT_046bacfb = func_0x0371b810(&UNK_03aa1fc3,&UNK_03bb2d22,0x126,1,
                                                       &uStack_58,&DAT_046bacfb);
                        if ((char)uStack_58 != '\0') {
                          pcVar5 = (code *)swi(3);
                          (*pcVar5)();
                          return;
                        }
                      }
                      if (0 < (int)*(uint *)(uVar26 + 0x34)) {
                        uVar27 = 0;
                        do {
                          if (*(int *)(*(long *)(uVar26 + 0x28) + uVar27 * 4) == (int)sStack_64) {
                            if ((int)uVar27 != -1) {
                              lStack_50 = 0;
                              uStack_48 = (undefined2)uStack_b8;
                              uStack_46 = uStack_68;
                              uVar21 = uRam00000000046b4b58;
                              if ((int)(uStack_60 & 0xff) < (int)uRam00000000046b4b58) {
                                uVar21 = uStack_60 & 0xff;
                              }
                              uStack_40 = (undefined1)uVar21;
                              bStack_3f = (bStack_3f & 0xf0) + (byte)uStack_34 | 8;
                              sStack_44 = sStack_64;
                              sStack_42 = sStack_62 + 1;
                              uStack_58 = uVar29;
                              func_0x028c4f30(auStack_98,&uStack_58);
                            }
                            break;
                          }
                          uVar27 = uVar27 + 1;
                        } while (*(uint *)(uVar26 + 0x34) != uVar27);
                      }
                    }
                    else if ((long)*(int *)(lStack_a0 + 0x34) != 0) {
                      piVar23 = *(int **)(lStack_a0 + 0x28);
                      piVar25 = piVar23 + *(int *)(lStack_a0 + 0x34);
                      uVar29 = uVar29 - uStack_108;
                      uVar27 = uStack_b8;
                      uStack_e8 = uVar26;
                      do {
                        if (0 < (int)*(uint *)(uVar26 + 0x34)) {
                          uVar22 = 0;
                          do {
                            if (*(int *)(*(long *)(uVar26 + 0x28) + uVar22 * 4) == *piVar23) {
                              if ((int)uVar22 != -1) {
                                uStack_48 = (undefined2)uVar27;
                                uStack_46 = uStack_68;
                                uVar21 = uRam00000000046b4b58;
                                if ((int)(uStack_60 & 0xff) < (int)uRam00000000046b4b58) {
                                  uVar21 = uStack_60 & 0xff;
                                }
                                uStack_40 = (undefined1)uVar21;
                                lStack_50 = 100000;
                                bStack_3f = (bStack_3f & 0xf0) + (byte)uStack_34 | 8;
                                sStack_44 = (short)*piVar23;
                                sStack_42 = sStack_62 + 1;
                                uStack_58 = uVar29;
                                func_0x028c4f30(auStack_98,&uStack_58);
                                uVar27 = uStack_b8;
                                uVar26 = uStack_e8;
                              }
                              break;
                            }
                            uVar22 = uVar22 + 1;
                          } while (*(uint *)(uVar26 + 0x34) != uVar22);
                        }
                        piVar23 = piVar23 + 1;
                      } while (piVar23 != piVar25);
                    }
                  }
                }
                lVar12 = lVar12 + 0x30;
              } while (lVar12 != lVar24);
            }
          }
          puVar31 = puStack_110;
          puVar13 = puStack_b0;
        }
        else {
          uVar21 = (uint)uStack_68 * 0x45d9f3b;
          uVar21 = (uVar21 >> 0x10 ^ uVar21) * 0x45d9f3b;
          lVar12 = *plStack_d0;
          lVar24 = (long)(int)((uVar21 >> 0x10 ^ uVar21) & *(uint *)((long)plStack_d0 + 0xc)) * 0xa0
          ;
          if (*(char *)(lVar12 + 4 + lVar24) != '\0') {
            bVar20 = 1;
            lVar24 = lVar24 + lVar12;
            do {
              if (*(uint *)(lVar24 + 8) == (uint)uStack_68) goto LAB_028c357b;
              bVar20 = bVar20 + 1;
              pbVar1 = (byte *)(lVar24 + 0xa4);
              lVar24 = lVar24 + 0xa0;
            } while (bVar20 <= *pbVar1);
          }
          lVar24 = lVar12 + (long)(int)(*(uint *)((long)plStack_d0 + 0xc) +
                                        (uint)*(byte *)(plStack_d0 + 2) + 1) * 0xa0;
LAB_028c357b:
          if (*(char *)(lVar24 + 4) == -1) {
            lVar12 = func_0x028c4d00(plStack_d0,&uStack_68);
            *(short *)(lVar12 + 0x90) = (short)uStack_7c;
            *(ushort *)(lVar12 + 0x92) = uStack_68;
            *(undefined1 *)(lVar12 + 0x96) = (undefined1)uStack_60;
            *(ulong *)(lVar12 + 0x80) = CONCAT71(uStack_77,cStack_78);
            *(long *)(lVar12 + 0x88) = lStack_70;
            *(byte *)(lVar12 + 0x98) = uStack_60._1_1_ >> 2 & 1;
            *(byte *)(lVar12 + 0x99) = uStack_60._1_1_ >> 3 & 1;
            *(byte *)(lVar12 + 0x97) = uStack_60._1_1_ >> 1 & 1;
            *(short *)(lVar12 + 0x94) = sStack_64;
            uVar9 = uStack_68;
            if ((uStack_60 & 0xc00) != 0) {
              while (puVar13 = puStack_b0, uVar9 != 0) {
                iVar10 = *(int *)(lVar12 + 0x1c);
                uVar21 = (uint)uVar9;
                if (iVar10 == *(int *)(lVar12 + 0x18)) {
                  uVar28 = iVar10 + 1U;
                  if ((int)(iVar10 + 1U) <= (int)((float)iVar10 * _DAT_037900f0)) {
                    uVar28 = (int)((float)iVar10 * _DAT_037900f0);
                  }
                  lVar24 = (**(code **)(**(long **)(lVar12 + 0x20) + 0x10))
                                     (*(long **)(lVar12 + 0x20),(ulong)uVar28 * 4,4);
                  *(uint *)(lVar24 + (long)*(int *)(lVar12 + 0x1c) * 4) = uVar21;
                  func_0x006168e0(lVar24,*(undefined8 *)(lVar12 + 0x10),
                                  (long)*(int *)(lVar12 + 0x1c) << 2);
                  iVar10 = *(int *)(lVar12 + 0x1c);
                  *(undefined4 *)(lVar12 + 0x1c) = 0;
                  (**(code **)(**(long **)(lVar12 + 0x20) + 0x18))
                            (*(long **)(lVar12 + 0x20),*(undefined8 *)(lVar12 + 0x10));
                  *(long *)(lVar12 + 0x10) = lVar24;
                  *(uint *)(lVar12 + 0x18) = uVar28;
                }
                else {
                  *(uint *)(*(long *)(lVar12 + 0x10) + (long)iVar10 * 4) = uVar21;
                  iVar10 = *(int *)(lVar12 + 0x1c);
                }
                *(int *)(lVar12 + 0x1c) = iVar10 + 1;
                lVar24 = (**(code **)(*plStack_a8 + 0x50))(plStack_a8,uVar21);
                if (*(int *)(lVar24 + 0x1a8) == 0) {
                  iVar10 = 0;
                }
                else {
                  iVar10 = func_0x00eaa930(lVar24 + 0x1a8);
                }
                uVar21 = *(uint *)(lVar12 + 0x54);
                if (0 < (long)(int)uVar21) {
                  uVar26 = 0;
                  do {
                    if (*(int *)(*(long *)(lVar12 + 0x48) + uVar26 * 4) == iVar10) {
                      if ((int)uVar26 != -1) goto LAB_028c3623;
                      break;
                    }
                    uVar26 = uVar26 + 1;
                  } while (uVar21 != uVar26);
                }
                if (uVar21 == *(uint *)(lVar12 + 0x50)) {
                  uVar28 = uVar21 + 1;
                  if ((int)(uVar21 + 1) <= (int)((float)(int)uVar21 * _DAT_037900f0)) {
                    uVar28 = (int)((float)(int)uVar21 * _DAT_037900f0);
                  }
                  lVar24 = (**(code **)(**(long **)(lVar12 + 0x58) + 0x10))
                                     (*(long **)(lVar12 + 0x58),(ulong)uVar28 * 4,4);
                  *(int *)(lVar24 + (long)*(int *)(lVar12 + 0x54) * 4) = iVar10;
                  func_0x006168e0(lVar24,*(undefined8 *)(lVar12 + 0x48),
                                  (long)*(int *)(lVar12 + 0x54) << 2);
                  iVar10 = *(int *)(lVar12 + 0x54);
                  *(undefined4 *)(lVar12 + 0x54) = 0;
                  (**(code **)(**(long **)(lVar12 + 0x58) + 0x18))
                            (*(long **)(lVar12 + 0x58),*(undefined8 *)(lVar12 + 0x48));
                  *(long *)(lVar12 + 0x48) = lVar24;
                  *(uint *)(lVar12 + 0x50) = uVar28;
                }
                else {
                  *(int *)(*(long *)(lVar12 + 0x48) + (long)(int)uVar21 * 4) = iVar10;
                  iVar10 = *(int *)(lVar12 + 0x54);
                }
                *(int *)(lVar12 + 0x54) = iVar10 + 1;
LAB_028c3623:
                puVar14 = (ushort *)((long)puStack_110 + (ulong)uVar9 * 4 + 2);
                if ((uStack_60 & 0x800) == 0) {
                  puVar14 = (ushort *)(puStack_110 + uVar9);
                }
                puVar31 = puStack_110;
                uVar9 = *puVar14;
              }
              if (((cRam0000000004917e19 != '\0') && (DAT_046bacfa == '\0')) &&
                 (*(uint *)(*(long *)(lVar12 + 0x10) + -4 + (long)*(int *)(lVar12 + 0x1c) * 4) !=
                  uStack_7c)) {
                uStack_58 = uStack_58 & 0xffffffffffffff00;
                DAT_046bacfa = func_0x0371b810(&UNK_03aa1f8d,&UNK_03bb2d22,0x88,1,&uStack_58,
                                               &DAT_046bacfa);
                if ((char)uStack_58 != '\0') {
                  pcVar5 = (code *)swi(3);
                  (*pcVar5)();
                  return;
                }
              }
            }
          }
        }
      }
    } while (auStack_98._12_4_ != 0);
  }
  *(undefined4 *)(plStack_100 + 1) = uStack_f8;
  if (auStack_98._0_8_ != 0) {
    auStack_98._12_4_ = 0;
    (**(code **)(*plStack_88 + 0x18))();
  }
  if (pcStack_118 != (code *)0x0) {
    (*pcStack_118)(plStack_120);
  }
  return;
}
