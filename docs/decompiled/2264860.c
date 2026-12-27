/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_02364860(long param_1,long param_2,undefined8 param_3,int param_4,undefined8 param_5)

{
  undefined8 *puVar1;
  uint uVar2;
  undefined4 uVar3;
  long lVar4;
  long lVar5;
  code *pcVar6;
  double dVar7;
  long *plVar8;
  char cVar9;
  int iVar10;
  long *plVar11;
  undefined1 *puVar12;
  undefined8 *puVar13;
  ulong uVar14;
  undefined8 uVar15;
  long lVar16;
  int *piVar17;
  long lVar18;
  ulong uVar19;
  uint uVar20;
  int iVar21;
  uint uVar22;
  long lVar23;
  uint uVar24;
  int iVar25;
  long lVar26;
  long lVar27;
  long in_FS_OFFSET;
  bool bVar28;
  long *plStack_90;
  undefined4 uStack_88;
  int iStack_7c;
  int iStack_78;
  int iStack_74;
  undefined1 *puStack_70;
  int iStack_64;
  undefined8 *puStack_60;
  ulong uStack_58;
  undefined8 uStack_50;
  long *plStack_48;
  char cStack_31;
  
  if ((param_1 == 0) || (param_2 == 0)) {
    if (cRam0000000004917e19 != '\0') {
      if ((param_1 == 0) && (DAT_046b79e7 == '\0')) {
        uStack_58 = (ulong)uStack_58._1_7_ << 8;
        DAT_046b79e7 = func_0x0371b810(&UNK_037979fd,&UNK_03bb2d22,0x8a4,1,&uStack_58,&DAT_046b79e7)
        ;
        if ((char)uStack_58 != '\0') {
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        if (cRam0000000004917e19 == '\0') {
          return;
        }
      }
      if ((param_2 == 0) && (DAT_046b79e8 == '\0')) {
        uStack_58 = uStack_58 & 0xffffffffffffff00;
        DAT_046b79e8 = func_0x0371b810(&UNK_037979ce,&UNK_03bb2d22,0x8a5,1,&uStack_58,&DAT_046b79e8)
        ;
        if ((char)uStack_58 != '\0') {
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
      }
    }
  }
  else {
    if (cRam0000000004917e19 != '\0') {
      bVar28 = true;
      if ((DAT_0464c9c8 == '\0') && (_DAT_046b6a70 == (long *)0x0)) {
        uStack_58 = (ulong)uStack_58._1_7_ << 8;
        DAT_0464c9c8 = func_0x0371b810(&UNK_0379088c,&UNK_03bb2d22,0x464,1,&uStack_58,&DAT_0464c9c8)
        ;
        if ((char)uStack_58 != '\0') {
          pcVar6 = (code *)swi(3);
          (*pcVar6)();
          return;
        }
        bVar28 = cRam0000000004917e19 != '\0';
      }
      if ((bVar28) && (DAT_0464c9c9 == '\0')) {
        if (PTR__ZTHN17CCurrentGameState18_ThreadForbidCountE_0461bd98 != (undefined *)0x0) {
          func_0x00617180();
        }
        if (*(int *)(in_FS_OFFSET + -0x1914) != 0) {
          uStack_58 = uStack_58 & 0xffffffffffffff00;
          DAT_0464c9c9 = func_0x0371b810(&UNK_037908b4,&UNK_03bb2d22,0x465,1,&uStack_58,
                                         &DAT_0464c9c9);
          if ((char)uStack_58 != '\0') {
            pcVar6 = (code *)swi(3);
            (*pcVar6)();
            return;
          }
        }
      }
    }
    plVar11 = (long *)(**(code **)(*_DAT_046b6a70 + 0x60))();
    func_0x03730b80(&plStack_90);
    plVar8 = plStack_90;
    uVar24 = param_4 + 0x1fU & 0xffffffe0;
    if (((cRam0000000004917e19 != '\0') && (DAT_0464d595 == '\0')) &&
       (iRam000000000491a168 < (int)((int)plStack_90[1] + uVar24))) {
      uStack_58 = uStack_58 & 0xffffffffffffff00;
      DAT_0464d595 = func_0x0371b810(&UNK_03793b2c,&UNK_03bb2d22,0x36,1,&uStack_58,&DAT_0464d595);
      if ((char)uStack_58 != '\0') {
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
    }
    puVar12 = (undefined1 *)((long)(int)plVar8[1] + *plVar8);
    *(uint *)(plVar8 + 1) = uVar24 + (int)plVar8[1];
    if (0 < param_4) {
      *puVar12 = 0;
      if (param_4 + -1 != 0) {
        func_0x00615230(puVar12 + 1,0,param_4 + -1);
      }
    }
    plVar8 = plStack_90;
    uVar24 = param_4 * 0x18 + 0x1fU & 0xffffffe0;
    puStack_70 = puVar12;
    if (((cRam0000000004917e19 != '\0') && (DAT_046b7cd8 == '\0')) &&
       (iRam000000000491a168 < (int)((int)plStack_90[1] + uVar24))) {
      uStack_58 = uStack_58 & 0xffffffffffffff00;
      DAT_046b7cd8 = func_0x0371b810(&UNK_03793b2c,&UNK_03bb2d22,0x36,1,&uStack_58,&DAT_046b7cd8);
      if ((char)uStack_58 != '\0') {
        pcVar6 = (code *)swi(3);
        (*pcVar6)();
        return;
      }
    }
    puVar13 = (undefined8 *)((long)(int)plVar8[1] + *plVar8);
    *(uint *)(plVar8 + 1) = uVar24 + (int)plVar8[1];
    if (0 < param_4) {
      *puVar13 = 0;
      puVar13[1] = 0;
      puVar13[2] = 0;
      if (param_4 - 1U != 0) {
        lVar23 = 0;
        do {
          *(undefined8 *)((long)puVar13 + lVar23 + 0x28) = puVar13[2];
          uVar15 = puVar13[1];
          puVar1 = (undefined8 *)((long)puVar13 + lVar23 + 0x18);
          *puVar1 = *puVar13;
          puVar1[1] = uVar15;
          lVar23 = lVar23 + 0x18;
        } while ((ulong)(param_4 - 1U) * 0x18 != lVar23);
      }
    }
    uStack_58 = 0;
    uStack_50 = 0;
    plStack_48 = (long *)&DAT_0461d128;
    uVar14 = (**(code **)(_DAT_0461d128 + 0x10))(&DAT_0461d128,0x1000,4);
    func_0x006168e0(uVar14,uStack_58,(long)(int)uStack_50._4_4_ << 3);
    (**(code **)(*plStack_48 + 0x18))(plStack_48,uStack_58);
    uVar24 = uStack_50._4_4_;
    uStack_50._0_4_ = 0x200;
    iStack_64 = *(int *)(lRam00000000046b7418 + 0x40);
    iVar25 = *(int *)(param_1 + 0xa4);
    puStack_70[iVar25] = 1;
    puVar13[(long)iVar25 * 3] = param_1;
    uVar19 = (ulong)uStack_50._4_4_;
    puStack_60 = puVar13;
    uStack_58 = uVar14;
    if (uStack_50._4_4_ == 0x200) {
      uVar2 = (int)(_DAT_037900f0 * 512.0);
      if ((int)(_DAT_037900f0 * 512.0) < 0x201) {
        uVar2 = 0x201;
      }
      uVar14 = (**(code **)(*plStack_48 + 0x10))(plStack_48,(ulong)uVar2 * 8,4);
      lVar23 = (long)(int)uStack_50._4_4_;
      *(undefined4 *)(uVar14 + lVar23 * 8) = 0;
      *(int *)(uVar14 + 4 + lVar23 * 8) = iVar25;
      func_0x006168e0(uVar14,uStack_58,lVar23 << 3);
      uVar20 = uStack_50._4_4_;
      (**(code **)(*plStack_48 + 0x18))(plStack_48,uStack_58);
      uStack_50._4_4_ = uVar20;
      uStack_58 = uVar14;
      uStack_50._0_4_ = uVar2;
    }
    else {
      *(undefined4 *)(uVar14 + (long)(int)uStack_50._4_4_ * 8) = 0;
      *(int *)(uVar14 + 4 + (long)(int)uStack_50._4_4_ * 8) = iVar25;
    }
    uStack_50._4_4_ = uStack_50._4_4_ + 1;
    if (0 < (int)uVar24) {
      uVar24 = *(uint *)(uStack_58 + uVar19 * 8);
      do {
        uVar20 = (int)uVar19 - 1;
        uVar22 = uVar20 >> 1;
        uVar14 = (ulong)uVar22;
        uVar2 = *(uint *)(uStack_58 + uVar14 * 8);
        if (uVar2 < uVar24) break;
        *(uint *)(uStack_58 + uVar19 * 8) = uVar2;
        *(uint *)(uStack_58 + uVar14 * 8) = uVar24;
        uVar3 = *(undefined4 *)(uStack_58 + 4 + uVar19 * 8);
        *(undefined4 *)(uStack_58 + 4 + uVar19 * 8) = *(undefined4 *)(uStack_58 + 4 + uVar14 * 8);
        *(undefined4 *)(uStack_58 + 4 + uVar14 * 8) = uVar3;
        uVar19 = (ulong)uVar22;
      } while (1 < uVar20);
    }
    uVar15 = func_0x00eb4dc0(param_2);
    if (uStack_50._4_4_ != 0) {
      iStack_78 = iStack_64 / 2;
      iStack_74 = -iStack_78;
      puVar12 = puStack_70;
      do {
        puVar13 = puStack_60;
        lVar16 = func_0x0237a660(&uStack_58);
        lVar16 = lVar16 >> 0x20;
        lVar23 = puVar13[lVar16 * 3];
        if (lVar23 == 0) {
          if ((cRam0000000004917e19 != '\0') && (DAT_046b79e9 == '\0')) {
            cStack_31 = '\0';
            DAT_046b79e9 = func_0x0371b810(&UNK_03797a30,&UNK_03bb2d22,0x8c5,1,&cStack_31,
                                           &DAT_046b79e9);
            if (cStack_31 != '\0') {
              pcVar6 = (code *)swi(3);
              (*pcVar6)();
              return;
            }
          }
        }
        else {
          puVar13 = puVar13 + lVar16 * 3;
          if (lVar23 == param_2) {
            func_0x0237a520(puVar13,param_3,1);
            break;
          }
          puVar12[*(int *)(lVar23 + 0xa4)] = 1;
          lVar4 = *(long *)(lVar23 + 0xd8);
          if ((long)*(int *)(lVar4 + 0x7c) != 0) {
            lVar27 = *(long *)(lVar4 + 0x70);
            lVar26 = (long)*(int *)(lVar4 + 0x7c) * 0x30 + lVar27;
            piVar17 = (int *)((long)puStack_60 + lVar16 * 0x18 + 0x14);
            do {
              if (puVar12[*(int *)(lVar27 + 8)] == '\0') {
                lVar16 = *(long *)(*plVar11 + (long)*(int *)(lVar27 + 8) * 8);
                lVar5 = *(long *)(lVar16 + 0xd8);
                cVar9 = func_0x02363710(lVar23,lVar16,param_5);
                if ((cVar9 != '\0') &&
                   (iVar25 = (uint)(0 < *(long *)(lVar27 + 0x18) % 100000) +
                             (int)(*(long *)(lVar27 + 0x18) / 100000) + *(int *)(lVar4 + 0xc0) + 1,
                   -1 < iVar25)) {
                  iVar10 = *(int *)(lVar27 + 8);
                  lVar18 = (long)iVar10;
                  if (puStack_60[lVar18 * 3] == 0) {
                    puStack_60[lVar18 * 3 + 2] = 0x7fffffff7fffffff;
                    uVar24 = iVar25 + *piVar17;
                    if (uVar24 < 0x7fffffff) {
                      iVar10 = (int)uVar15 - *(int *)(lVar5 + 0xb8);
                      iVar21 = (int)((ulong)uVar15 >> 0x20) - *(int *)(lVar5 + 0xbc);
                      iVar25 = 0;
                      if (iVar10 < iStack_74) {
                        iVar25 = iStack_64;
                      }
                      iVar25 = iVar25 + iVar10;
                      iVar10 = 0;
                      if (iStack_78 < iVar25) {
                        iVar10 = iStack_64;
                      }
                      iVar25 = iVar25 - iVar10;
                      dVar7 = (double)(uint)(iVar21 * iVar21 + iVar25 * iVar25);
                      if (dVar7 < _DAT_0379eb68) {
                        dVar7 = (double)func_0x00615330();
                      }
                      else {
                        dVar7 = SQRT(dVar7);
                      }
                      puVar1 = puStack_60 + lVar18 * 3;
                      iVar25 = (int)(long)dVar7;
                      iVar10 = *(int *)(lVar27 + 8);
                      goto LAB_02364f9e;
                    }
                  }
                  else {
                    uVar24 = iVar25 + *piVar17;
                    uVar2 = *(uint *)((long)puStack_60 + lVar18 * 0x18 + 0x14);
                    if (uVar24 < uVar2) {
                      puVar1 = puStack_60 + lVar18 * 3;
                      iVar25 = *(int *)(puStack_60 + lVar18 * 3 + 2) - uVar2;
LAB_02364f9e:
                      uVar2 = uStack_50._4_4_;
                      puStack_60[lVar18 * 3 + 1] = puVar13;
                      *(uint *)((long)puVar1 + 0x14) = uVar24;
                      puStack_60[lVar18 * 3] = lVar16;
                      iVar25 = iVar25 + uVar24;
                      *(int *)(puStack_60 + lVar18 * 3 + 2) = iVar25;
                      uVar14 = (ulong)uStack_50._4_4_;
                      if (uStack_50._4_4_ == (uint)uStack_50) {
                        uVar24 = (int)((float)(int)uStack_50._4_4_ * _DAT_037900f0);
                        if ((int)((float)(int)uStack_50._4_4_ * _DAT_037900f0) <
                            (int)(uStack_50._4_4_ + 1)) {
                          uVar24 = uStack_50._4_4_ + 1;
                        }
                        iStack_7c = iVar10;
                        uVar19 = (**(code **)(*plStack_48 + 0x10))(plStack_48,(ulong)uVar24 * 8,4);
                        lVar16 = (long)(int)uStack_50._4_4_;
                        *(int *)(uVar19 + lVar16 * 8) = iVar25;
                        *(int *)(uVar19 + 4 + lVar16 * 8) = iStack_7c;
                        func_0x006168e0(uVar19,uStack_58,lVar16 << 3);
                        uVar20 = uStack_50._4_4_;
                        uStack_50 = (ulong)(uint)uStack_50;
                        (**(code **)(*plStack_48 + 0x18))(plStack_48,uStack_58);
                        uStack_50._4_4_ = uVar20;
                        uStack_58 = uVar19;
                        uStack_50._0_4_ = uVar24;
                      }
                      else {
                        *(int *)(uStack_58 + (long)(int)uStack_50._4_4_ * 8) = iVar25;
                        *(int *)(uStack_58 + 4 + (long)(int)uStack_50._4_4_ * 8) = iVar10;
                      }
                      uStack_50._4_4_ = uStack_50._4_4_ + 1;
                      if (0 < (int)uVar2) {
                        uVar24 = *(uint *)(uStack_58 + uVar14 * 8);
                        do {
                          uVar20 = (int)uVar14 - 1;
                          uVar22 = uVar20 >> 1;
                          uVar19 = (ulong)uVar22;
                          uVar2 = *(uint *)(uStack_58 + uVar19 * 8);
                          if (uVar2 < uVar24) break;
                          *(uint *)(uStack_58 + uVar14 * 8) = uVar2;
                          *(uint *)(uStack_58 + uVar19 * 8) = uVar24;
                          uVar3 = *(undefined4 *)(uStack_58 + 4 + uVar14 * 8);
                          *(undefined4 *)(uStack_58 + 4 + uVar14 * 8) =
                               *(undefined4 *)(uStack_58 + 4 + uVar19 * 8);
                          *(undefined4 *)(uStack_58 + 4 + uVar19 * 8) = uVar3;
                          uVar14 = (ulong)uVar22;
                        } while (1 < uVar20);
                      }
                    }
                  }
                }
              }
              lVar27 = lVar27 + 0x30;
              puVar12 = puStack_70;
            } while (lVar27 != lVar26);
          }
        }
      } while (uStack_50._4_4_ != 0);
    }
    if (uStack_58 != 0) {
      uStack_50 = (ulong)(uint)uStack_50;
      (**(code **)(*plStack_48 + 0x18))();
    }
    *(undefined4 *)(plStack_90 + 1) = uStack_88;
  }
  return;
}
