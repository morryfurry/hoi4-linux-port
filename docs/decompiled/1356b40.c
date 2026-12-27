/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

long FUN_01456b40(long param_1,long param_2)

{
  int iVar1;
  long *plVar2;
  char in_AL;
  undefined1 uVar3;
  long *plVar4;
  long lVar5;
  long *plVar6;
  int iVar7;
  long *plVar8;
  char acStack_38 [8];
  
  if (param_1 == param_2) {
    return param_1;
  }
  acStack_38[0] = in_AL;
  func_0x0145c3e0(param_1 + 8,param_2 + 8);
  *(undefined8 *)(param_1 + 0x20) = *(undefined8 *)(param_2 + 0x20);
  if (*(char *)(param_2 + 0x30) == '\0') {
    if (*(char *)(param_1 + 0x30) == '\0') goto LAB_01456b97;
    *(undefined1 *)(param_1 + 0x28) = 0xaa;
    uVar3 = 0;
  }
  else {
    *(undefined8 *)(param_1 + 0x28) = *(undefined8 *)(param_2 + 0x28);
    uVar3 = 1;
  }
  *(undefined1 *)(param_1 + 0x30) = uVar3;
LAB_01456b97:
  _ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE9_M_assignERKS4_
            (param_1 + 0x38,param_2 + 0x38);
  if (_DAT_04652450 == (long *)0x0) {
    plVar4 = (long *)func_0x00616950(0x60);
    *plVar4 = 0;
    plVar4[1] = 0;
    plVar4[2] = (long)&DAT_0461d128;
    *(undefined4 *)(plVar4 + 4) = 0;
    plVar4[5] = 0;
    plVar4[6] = (long)(plVar4 + 4);
    plVar4[7] = (long)(plVar4 + 4);
    plVar4[8] = 0;
    plVar4[9] = 0;
    plVar4[10] = 0;
    plVar4[0xb] = (long)&DAT_0461d128;
    lVar5 = (**(code **)(_DAT_0461d128 + 0x10))(&DAT_0461d128,16000,8);
    func_0x006168e0(lVar5,*plVar4,(long)*(int *)((long)plVar4 + 0xc) << 3);
    (**(code **)(*(long *)plVar4[2] + 0x18))((long *)plVar4[2],*plVar4);
    *plVar4 = lVar5;
    *(undefined4 *)(plVar4 + 1) = 2000;
    _DAT_04652450 = plVar4;
  }
  plVar2 = _DAT_04652450;
  func_0x0145c290(acStack_38);
  plVar6 = (long *)*plVar2;
  iVar1 = *(int *)((long)plVar2 + 0xc);
  plVar4 = plVar6 + iVar1;
  if ((long)iVar1 == 0) {
    plVar8 = plVar4;
  }
  else {
    do {
      while (*plVar6 != param_2) {
        plVar6 = plVar6 + 1;
        plVar8 = plVar6;
        if (plVar6 == plVar4) goto LAB_01456c8e;
      }
      plVar8 = plVar4 + -1;
      plVar4 = plVar4 + -1;
      *plVar6 = *plVar8;
      plVar8 = plVar6;
    } while (plVar6 != plVar4);
LAB_01456c8e:
    plVar6 = (long *)*plVar2;
  }
  iVar7 = (int)((ulong)((long)plVar8 - (long)plVar6) >> 3);
  if (iVar7 < iVar1) {
    *(int *)((long)plVar2 + 0xc) = iVar7;
  }
  if (acStack_38[0] != '\0') {
    func_0x0376c930(0x4652458);
  }
  if (iVar7 < iVar1) {
    func_0x01454710(plVar2,param_1);
  }
  return param_1;
}
