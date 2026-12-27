WARN  Decompiling 03772560, pcode error at 0491d388: Unable to disassemble EXTERNAL block location: 0491d388 (DecompileCallback)  
WARN  Decompiling 03772560, pcode error at 0491dec0: Unable to disassemble EXTERNAL block location: 0491dec0 (DecompileCallback)  

/* WARNING: Control flow encountered bad instruction data */
/* WARNING: Possible PIC construction at 0x0377261b: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d767: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d8ae: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d944: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d97e: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d813: Changing call to branch */
/* WARNING: Possible PIC construction at 0x0376d84b: Changing call to branch */
/* WARNING: Removing unreachable block (ram,0x0376d818) */
/* WARNING: Removing unreachable block (ram,0x0376d81e) */
/* WARNING: Removing unreachable block (ram,0x0376d7e0) */
/* WARNING: Removing unreachable block (ram,0x0376d983) */
/* WARNING: Removing unreachable block (ram,0x0376d8b3) */
/* WARNING: Removing unreachable block (ram,0x0376d8c9) */
/* WARNING: Removing unreachable block (ram,0x0376d8b9) */
/* WARNING: Removing unreachable block (ram,0x0376d76c) */
/* WARNING: Removing unreachable block (ram,0x0376d772) */
/* WARNING: Removing unreachable block (ram,0x0376d730) */
/* WARNING: Removing unreachable block (ram,0x0376d850) */
/* WARNING: Removing unreachable block (ram,0x0376d856) */
/* WARNING: Removing unreachable block (ram,0x00615660) */
/* WARNING: Removing unreachable block (ram,0x0491d388) */
/* WARNING: Removing unreachable block (ram,0x0376d709) */
/* WARNING: Removing unreachable block (ram,0x0376d712) */
/* WARNING: Removing unreachable block (ram,0x0376d71a) */
/* WARNING: Removing unreachable block (ram,0x0376d758) */
/* WARNING: Switch with 1 destination removed at 0x006169e0 */

ulong FUN_03772560(long *param_1,long param_2)

{
  byte bVar1;
  long *plVar2;
  code *pcVar3;
  uint uVar4;
  int iVar5;
  int *piVar6;
  long lVar7;
  ulong uVar8;
  undefined8 uVar9;
  long lVar10;
  undefined1 **ppuVar11;
  ulong uVar12;
  ulong uVar13;
  long lVar14;
  ulong unaff_R12;
  long lVar15;
  bool bVar16;
  undefined1 *puStack_50;
  undefined1 auStack_48 [8];
  long lStack_40;
  byte bStack_32;
  char cStack_31;
  
  lVar7 = *param_1;
  uVar8 = (ulong)*(uint *)((long)param_1 + 0x3c);
  if (uVar8 < 3) {
    lVar15 = 2 - uVar8;
  }
  else {
    uVar8 = 0x4917e18;
    lVar15 = 1;
    if ((cRam0000000004917e18 != '\0') && (DAT_0464e279 == '\0')) {
      cStack_31 = '\0';
      puStack_50 = (undefined1 *)0x37725d2;
      uVar8 = func_0x0371b810(&UNK_037aba34,&UNK_03bb2d22,0x208,0,&cStack_31,&DAT_0464e279);
      DAT_0464e279 = (char)uVar8;
      if (cStack_31 != '\0') {
        pcVar3 = (code *)swi(3);
        uVar8 = (*pcVar3)();
        return uVar8;
      }
    }
  }
  if (param_2 != 0) {
    lVar15 = lVar15 * 0x2c0;
    LOCK();
    piVar6 = (int *)(lVar7 + 0x140 + lVar15);
    iVar5 = *piVar6;
    *piVar6 = *piVar6 + 1;
    UNLOCK();
    if ((iVar5 == 0) && (*(int *)(lVar7 + 0x180 + lVar15) == 0)) {
      lVar14 = lVar15 + lVar7 + 0x100;
      ppuVar11 = &puStack_50;
      puStack_50 = (undefined1 *)0x3772620;
      uVar8 = 0;
code_r0x0376d6f0:
      *(undefined1 **)((long)ppuVar11 + -8) = auStack_48 + 0x40;
      *(long *)((long)ppuVar11 + -0x10) = lVar15;
      *(long **)((long)ppuVar11 + -0x18) = param_1;
      *(long *)((long)ppuVar11 + -0x20) = lVar7;
      *(ulong *)((long)ppuVar11 + -0x28) = unaff_R12;
      *(long *)((long)ppuVar11 + -0x30) = param_2;
      *(ulong *)((long)ppuVar11 + -0x38) = uVar8;
      *(long *)((long)ppuVar11 + -0x38) = lVar14;
      if (0 < (int)*(uint *)(lVar14 + 0x18)) {
        lVar15 = **(long **)((long)ppuVar11 + -0x38);
        lVar10 = 0x58;
        lVar7 = 0;
        do {
          if (*(char *)(lVar15 + lVar10) == '\x01') {
            lVar7 = lVar15 - lVar7;
            *(undefined **)((long)ppuVar11 + -0x40) = &UNK_0376d83b;
            uVar4 = func_0x00616a00(lVar7);
            if (uVar4 == 0) {
              *(undefined1 *)(lVar15 + lVar10) = 2;
              *(undefined **)((long)ppuVar11 + -0x40) = &UNK_0376d850;
              halt_baddata();
            }
            goto code_r0x0376d87f;
          }
          lVar7 = lVar7 + -0x60;
          lVar10 = lVar10 + 0x60;
        } while ((ulong)*(uint *)(lVar14 + 0x18) * 0x60 + lVar7 != 0);
      }
      uVar4 = *(uint *)(*(long *)((long)ppuVar11 + -0x38) + 0x18);
      if ((int)uVar4 < 1) {
        return (ulong)uVar4;
      }
      lVar7 = (ulong)uVar4 * 0x60;
      lVar10 = 0;
      lVar14 = **(long **)((long)ppuVar11 + -0x38);
      *(undefined **)((long)ppuVar11 + -0x40) = &UNK_0376d800;
      uVar4 = func_0x00616a00(lVar14);
      if (uVar4 == 0) {
        *(undefined1 *)(lVar14 + 0x58) = 2;
        *(undefined **)((long)ppuVar11 + -0x40) = &UNK_0376d818;
      }
      else {
code_r0x0376d87f:
        uVar8 = (ulong)uVar4;
        *(undefined **)((long)ppuVar11 + -0x40) = &UNK_0376d886;
        func_0x006152a0();
        *(undefined1 **)((long)ppuVar11 + -0x40) = (undefined1 *)((long)ppuVar11 + -8);
        *(long *)((long)ppuVar11 + -0x48) = lVar7;
        *(long *)((long)ppuVar11 + -0x50) = lVar10;
        *(undefined **)((long)ppuVar11 + -0x58) = &UNK_0376d89f;
        uVar4 = func_0x00616a00();
        if (uVar4 == 0) {
          *(undefined1 *)(uVar8 + 0x58) = 2;
          *(undefined **)((long)ppuVar11 + -0x58) = &UNK_0376d8b3;
        }
        else {
          uVar12 = (ulong)uVar4;
          *(undefined **)((long)ppuVar11 + -0x58) = &UNK_0376d8d5;
          func_0x006152a0();
          *(undefined1 **)((long)ppuVar11 + -0x58) = (undefined1 *)((long)ppuVar11 + -0x40);
          *(long *)((long)ppuVar11 + -0x60) = lVar15;
          *(long *)((long)ppuVar11 + -0x68) = lVar7;
          *(ulong *)((long)ppuVar11 + -0x70) = uVar8;
          *(ulong *)((long)ppuVar11 + -0x80) = uVar12;
          *(undefined **)((long)ppuVar11 + -0x90) = &UNK_0376d8f9;
          uVar4 = func_0x00616a00();
          if (uVar4 == 0) {
            *(undefined1 *)((long)ppuVar11 + -0x78) = 1;
            if (*(char *)(uVar12 + 0x58) != '\x02') {
              *(undefined1 *)(uVar12 + 0x58) = 1;
              do {
                *(undefined **)((long)ppuVar11 + -0x90) = &UNK_0376d92b;
                uVar8 = func_0x00616c90(uVar12 + 0x28,(undefined1 *)((long)ppuVar11 + -0x80));
              } while (*(char *)(uVar12 + 0x58) != '\x02');
              if ((*(char *)((long)ppuVar11 + -0x78) == '\0') ||
                 (*(long *)((long)ppuVar11 + -0x80) == 0)) {
                return uVar8;
              }
            }
            *(undefined **)((long)ppuVar11 + -0x90) = &UNK_0376d949;
          }
          else {
            uVar13 = (ulong)uVar4;
            *(undefined **)((long)ppuVar11 + -0x90) = &UNK_0376d95b;
            func_0x006152a0();
            *(undefined1 **)((long)ppuVar11 + -0x90) = (undefined1 *)((long)ppuVar11 + -0x58);
            *(ulong *)((long)ppuVar11 + -0x98) = uVar12;
            *(ulong *)((long)ppuVar11 + -0xa0) = uVar8;
            *(undefined **)((long)ppuVar11 + -0xa8) = &UNK_0376d96f;
            uVar4 = func_0x00616a00();
            if (uVar4 == 0) {
              *(undefined **)((long)ppuVar11 + -0xa8) = &UNK_0376d983;
            }
            else {
              uVar8 = (ulong)uVar4;
              *(undefined **)((long)ppuVar11 + -0xa8) = &UNK_0376d992;
              uVar9 = func_0x006152a0();
              *(undefined1 **)((long)ppuVar11 + -0xa8) = (undefined1 *)((long)ppuVar11 + -0x90);
              *(ulong *)((long)ppuVar11 + -0xb0) = uVar13;
              *(undefined8 *)((long)ppuVar11 + -0xb8) = uVar9;
              *(undefined **)((long)ppuVar11 + -0xc0) = &UNK_0376d9ae;
              iVar5 = func_0x00616a00();
              if (iVar5 != 0) {
                *(undefined **)((long)ppuVar11 + -0xc0) = &UNK_0376d9d1;
                func_0x006152a0(iVar5);
                *(undefined1 **)((long)ppuVar11 + -0xc0) = (undefined1 *)((long)ppuVar11 + -0xa8);
                if (((cRam0000000004917e19 != '\0') && (cRam000000000491a440 == '\0')) &&
                   (uRam000000000491a438 == 0)) {
                  *(undefined1 *)((long)ppuVar11 + -0xc1) = 0;
                  *(undefined **)((long)ppuVar11 + -0xd8) = &UNK_0376da35;
                  cRam000000000491a440 =
                       func_0x0371b810(&UNK_0379111f,&UNK_03bb2d22,0x77,1,
                                       (undefined1 *)((long)ppuVar11 + -0xc1),0x491a440);
                  if (*(char *)((long)ppuVar11 + -0xc1) != '\0') {
                    pcVar3 = (code *)swi(3);
                    uVar8 = (*pcVar3)();
                    return uVar8;
                  }
                }
                return uRam000000000491a438;
              }
              if (*(char *)(uVar8 + 0x58) == '\x02') {
                *(undefined1 *)(uVar8 + 0x58) = 0;
              }
            }
          }
        }
      }
                    /* WARNING: Bad instruction - Truncating control flow here */
      halt_baddata();
    }
    bVar1 = *(byte *)((long)param_1 + 0x14);
    unaff_R12 = CONCAT71((int7)(unaff_R12 >> 8),bVar1);
    *(undefined1 *)((long)param_1 + 0x14) = 1;
    puStack_50 = (undefined1 *)0x377262e;
    lStack_40 = func_0x00615ca0();
    LOCK();
    bVar16 = *(char *)(param_2 + 0x40) == '\0';
    if (bVar16) {
      *(char *)(param_2 + 0x40) = '\x01';
    }
    UNLOCK();
    if (bVar16) {
      if (*(long *)(param_2 + 0x10) == 0) {
        puStack_50 = (undefined1 *)0x37726fa;
        uVar9 = func_0x006167d0();
        puStack_50 = (undefined1 *)0x3772702;
        param_2 = func_0x007d6070(uVar9);
        puStack_50 = (undefined1 *)0x377270a;
        lVar14 = func_0x00615ca0();
        LOCK();
        param_1[8] = param_1[8] + (lVar14 - lStack_40) / 1000;
        UNLOCK();
        *(byte *)((long)param_1 + 0x14) = bVar1;
        puStack_50 = &UNK_0377273a;
        lVar14 = param_2;
        uVar8 = func_0x00616490();
        ppuVar11 = (undefined1 **)auStack_48;
        LOCK();
        piVar6 = (int *)(lVar14 + 0x80);
        *piVar6 = *piVar6 + -1;
        UNLOCK();
        if (*piVar6 != 0) {
          return uVar8;
        }
        puStack_50 = auStack_48 + 0x40;
        goto code_r0x0376d6f0;
      }
      puStack_50 = (undefined1 *)0x377264e;
      (**(code **)(param_2 + 0x18))(param_2);
      LOCK();
      *(undefined1 *)(param_2 + 0x40) = 2;
      UNLOCK();
    }
    LOCK();
    piVar6 = (int *)(param_2 + 0x44);
    *piVar6 = *piVar6 + -1;
    UNLOCK();
    if (*piVar6 == 0) {
      LOCK();
      *(undefined1 *)(param_2 + 0x40) = 3;
      UNLOCK();
      plVar2 = *(long **)(param_2 + 0x38);
      bStack_32 = bVar1;
      if (*(code **)(param_2 + 0x10) != (code *)0x0) {
        puStack_50 = (undefined1 *)0x377267d;
        (**(code **)(param_2 + 0x10))(param_2,param_2,3);
      }
      puStack_50 = (undefined1 *)0x377268a;
      (**(code **)(*plVar2 + 0x18))(plVar2,param_2);
      unaff_R12 = (ulong)bStack_32;
    }
    puStack_50 = (undefined1 *)0x377269a;
    func_0x03772d50(param_1 + 0x20);
    puStack_50 = (undefined1 *)0x37726ab;
    func_0x03772e70(*(long *)(lVar7 + 0x398 + lVar15) + 0x80);
    piVar6 = (int *)(lVar15 + lVar7 + 0x140);
    LOCK();
    *piVar6 = *piVar6 + -1;
    UNLOCK();
    puStack_50 = (undefined1 *)0x37726be;
    lVar7 = func_0x00615ca0();
    uVar8 = -(lVar7 - lStack_40 >> 0x3f);
    LOCK();
    param_1[8] = param_1[8] + (lVar7 - lStack_40) / 1000;
    UNLOCK();
    *(char *)((long)param_1 + 0x14) = (char)unaff_R12;
  }
  return uVar8;
}
