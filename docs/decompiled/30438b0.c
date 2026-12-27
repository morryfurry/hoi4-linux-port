/* WARNING: Type propagation algorithm not settling */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_031438b0(long *param_1,ulong param_2)

{
  long *plVar1;
  long lVar2;
  long *plVar3;
  byte bVar4;
  long lVar5;
  uint uVar6;
  byte *pbVar7;
  int iVar8;
  long lVar9;
  
  lVar2 = *param_1;
  lVar9 = (param_2 & 0xffffffff) * 0x30;
  plVar1 = (long *)(lVar2 + lVar9);
  pbVar7 = (byte *)(lVar2 + lVar9 + 0x2c);
  bVar4 = *(byte *)(lVar2 + 0x2c + lVar9);
  if ((bVar4 & 1) != 0) {
    plVar3 = (long *)param_1[1];
    iVar8 = *(int *)((long)plVar3 + 0xc);
    if (iVar8 == (int)plVar3[1]) {
      uVar6 = iVar8 + 1U;
      if ((int)(iVar8 + 1U) <= (int)((float)iVar8 * _DAT_037900f0)) {
        uVar6 = (int)((float)iVar8 * _DAT_037900f0);
      }
      lVar5 = (**(code **)(*(long *)plVar3[2] + 0x10))((long *)plVar3[2],(ulong)uVar6 * 8,8);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(long *)(lVar5 + (long)iVar8 * 8) = *plVar1;
      func_0x006168e0(lVar5,*plVar3,(long)iVar8 << 3);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(undefined4 *)((long)plVar3 + 0xc) = 0;
      (**(code **)(*(long *)plVar3[2] + 0x18))((long *)plVar3[2],*plVar3);
      *plVar3 = lVar5;
      *(uint *)(plVar3 + 1) = uVar6;
      bVar4 = *pbVar7;
    }
    else {
      *(long *)(*plVar3 + (long)iVar8 * 8) = *plVar1;
    }
    *(int *)((long)plVar3 + 0xc) = iVar8 + 1;
  }
  if ((bVar4 & 4) != 0) {
    plVar3 = (long *)param_1[2];
    iVar8 = *(int *)((long)plVar3 + 0xc);
    if (iVar8 == (int)plVar3[1]) {
      uVar6 = iVar8 + 1U;
      if ((int)(iVar8 + 1U) <= (int)((float)iVar8 * _DAT_037900f0)) {
        uVar6 = (int)((float)iVar8 * _DAT_037900f0);
      }
      lVar5 = (**(code **)(*(long *)plVar3[2] + 0x10))((long *)plVar3[2],(ulong)uVar6 * 8,8);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(long *)(lVar5 + (long)iVar8 * 8) = *plVar1;
      func_0x006168e0(lVar5,*plVar3,(long)iVar8 << 3);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(undefined4 *)((long)plVar3 + 0xc) = 0;
      (**(code **)(*(long *)plVar3[2] + 0x18))((long *)plVar3[2],*plVar3);
      *plVar3 = lVar5;
      *(uint *)(plVar3 + 1) = uVar6;
      bVar4 = *pbVar7;
    }
    else {
      *(long *)(*plVar3 + (long)iVar8 * 8) = *plVar1;
    }
    *(int *)((long)plVar3 + 0xc) = iVar8 + 1;
  }
  if ((bVar4 & 2) != 0) {
    plVar3 = (long *)param_1[3];
    iVar8 = *(int *)((long)plVar3 + 0xc);
    if (iVar8 == (int)plVar3[1]) {
      uVar6 = iVar8 + 1U;
      if ((int)(iVar8 + 1U) <= (int)((float)iVar8 * _DAT_037900f0)) {
        uVar6 = (int)((float)iVar8 * _DAT_037900f0);
      }
      lVar5 = (**(code **)(*(long *)plVar3[2] + 0x10))((long *)plVar3[2],(ulong)uVar6 * 8,8);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(long *)(lVar5 + (long)iVar8 * 8) = *plVar1;
      func_0x006168e0(lVar5,*plVar3,(long)iVar8 << 3);
      iVar8 = *(int *)((long)plVar3 + 0xc);
      *(undefined4 *)((long)plVar3 + 0xc) = 0;
      (**(code **)(*(long *)plVar3[2] + 0x18))((long *)plVar3[2],*plVar3);
      *plVar3 = lVar5;
      *(uint *)(plVar3 + 1) = uVar6;
      bVar4 = *pbVar7;
    }
    else {
      *(long *)(*plVar3 + (long)iVar8 * 8) = *plVar1;
    }
    *(int *)((long)plVar3 + 0xc) = iVar8 + 1;
  }
  if ((bVar4 & 8) != 0) {
    uVar6 = *(uint *)(lVar2 + 0xc + lVar9);
    iVar8 = *(int *)(*plVar1 + 0xcc);
    if (uVar6 < iVar8 + uVar6) {
      do {
        FUN_031438b0(param_1,uVar6);
        uVar6 = uVar6 + 1;
        iVar8 = iVar8 + -1;
      } while (iVar8 != 0);
    }
  }
  return;
}
