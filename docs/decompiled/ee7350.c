/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_00fe7350(long param_1)

{
  uint uVar1;
  char cVar2;
  long lVar3;
  long lVar4;
  int iVar5;
  int iVar6;
  ulong uVar7;
  long lVar8;
  long lVar9;
  undefined1 auStack_70 [16];
  long lStack_60;
  long lStack_58;
  long lStack_50;
  int iStack_44;
  undefined4 auStack_40 [2];
  long lStack_38;
  
  func_0x037382e0(auStack_70,0,&UNK_0380a832,1);
  auStack_40[0] = *(undefined4 *)(*(long *)(param_1 + 8) + 8);
  lStack_58 = (long)*(int *)(param_1 + 0xf4);
  lVar8 = 0;
  if (lStack_58 != 0) {
    lVar4 = *(long *)(param_1 + 0xe8);
    lStack_58 = lStack_58 << 3;
    lVar9 = 0;
    lStack_38 = 0;
    iVar6 = 0;
    uVar7 = 0;
    lStack_60 = lVar4;
    lStack_50 = param_1;
    do {
      lVar8 = *(long *)(lVar4 + lVar9);
      if (*(char *)(lVar8 + 0x2d) == '\0') {
        lVar3 = *(long *)(lVar8 + 0x10) + 0x18;
        if (*(char *)(*(long *)(lVar8 + 0x10) + 0x110) == '\0') {
          cVar2 = func_0x024c8260(lVar3,auStack_40,lVar8 + 0x20);
        }
        else {
          cVar2 = func_0x024c8430(lVar3,auStack_40,*(undefined4 *)(lVar8 + 0x24));
        }
        if (cVar2 == '\0') goto LAB_00fe7435;
      }
      else {
LAB_00fe7435:
        iVar5 = (int)uVar7;
        if (iVar6 == iVar5) {
          uVar1 = (int)((float)iVar5 * _DAT_037900f0);
          if ((int)((float)iVar5 * _DAT_037900f0) < (int)(iVar5 + 1U)) {
            uVar1 = iVar5 + 1U;
          }
          uVar7 = (ulong)uVar1;
          iStack_44 = iVar6;
          lVar3 = (**(code **)(_DAT_0461d128 + 0x10))(&DAT_0461d128,uVar7 * 8,8);
          lVar4 = lStack_38;
          *(long *)(lVar3 + (long)iVar5 * 8) = lVar8;
          func_0x006168e0(lVar3,lStack_38,(long)iVar5 << 3);
          (**(code **)(_DAT_0461d128 + 0x18))(&DAT_0461d128,lVar4);
          iVar6 = iStack_44 + 1;
          lVar4 = lStack_60;
          lStack_38 = lVar3;
        }
        else {
          *(long *)(lStack_38 + (long)iVar6 * 8) = lVar8;
          iVar6 = iVar6 + 1;
        }
      }
      lVar8 = lStack_38;
      param_1 = lStack_50;
      lVar9 = lVar9 + 8;
    } while (lStack_58 != lVar9);
    if (iVar6 != 0) {
      lVar4 = 0;
      do {
        func_0x00feb9b0(param_1,*(undefined8 *)(lVar8 + lVar4),0);
        lVar4 = lVar4 + 8;
      } while ((long)iVar6 * 8 != lVar4);
    }
  }
  func_0x00febd80(param_1);
  func_0x00febf60(param_1);
  *(undefined4 *)(param_1 + 0x16c) = 0;
  *(undefined4 *)(param_1 + 0x184) = 0;
  *(undefined4 *)(param_1 + 0x19c) = 0;
  *(undefined4 *)(param_1 + 0x1b4) = 0;
  if (lVar8 != 0) {
    (**(code **)(_DAT_0461d128 + 0x18))(&DAT_0461d128,lVar8);
  }
  func_0x037383a0(auStack_70);
  return;
}
