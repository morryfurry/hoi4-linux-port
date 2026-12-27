/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_0145be90(undefined8 *param_1)

{
  long lVar1;
  undefined8 *puVar2;
  char cVar3;
  int iVar4;
  undefined8 in_RAX;
  undefined8 uVar5;
  undefined8 *puVar6;
  undefined8 *puVar7;
  int iVar8;
  long lVar9;
  undefined8 *puVar10;
  undefined8 uStack_38;
  
  uStack_38._0_1_ = (char)in_RAX;
  *param_1 = &UNK_044d0d20;
  iVar8 = *(int *)((long)param_1 + 0x14);
  if ((long)iVar8 != 0) {
    lVar1 = param_1[1];
    lVar9 = 0;
    uStack_38 = in_RAX;
    do {
      if (*(long **)(lVar1 + lVar9) != (long *)0x0) {
        (**(code **)(**(long **)(lVar1 + lVar9) + 8))();
      }
      lVar9 = lVar9 + 8;
    } while ((long)iVar8 * 8 != lVar9);
  }
  *(undefined4 *)((long)param_1 + 0x14) = 0;
  if (*(int *)(param_1 + 2) != 0) {
    cVar3 = (**(code **)(*(long *)param_1[3] + 0x20))((long *)param_1[3],param_1[1]);
    if (cVar3 == '\0') {
      if ((ulong)*(uint *)((long)param_1 + 0x14) == 0) {
        (**(code **)(*(long *)param_1[3] + 0x18))((long *)param_1[3],param_1[1]);
        param_1[1] = 0;
        iVar8 = 0;
      }
      else {
        uVar5 = (**(code **)(*(long *)param_1[3] + 0x10))
                          ((long *)param_1[3],(ulong)*(uint *)((long)param_1 + 0x14) << 3,8);
        iVar8 = *(int *)((long)param_1 + 0x14);
        func_0x006168e0(uVar5,param_1[1],(long)iVar8 << 3);
        (**(code **)(*(long *)param_1[3] + 0x18))((long *)param_1[3],param_1[1]);
        param_1[1] = uVar5;
      }
      *(int *)(param_1 + 2) = iVar8;
    }
  }
  if (_DAT_04652450 == (undefined8 *)0x0) {
    puVar6 = (undefined8 *)func_0x00616950(0x60);
    *puVar6 = 0;
    puVar6[1] = 0;
    puVar6[2] = &DAT_0461d128;
    *(undefined4 *)(puVar6 + 4) = 0;
    puVar6[5] = 0;
    puVar6[6] = puVar6 + 4;
    puVar6[7] = puVar6 + 4;
    puVar6[8] = 0;
    puVar6[9] = 0;
    puVar6[10] = 0;
    puVar6[0xb] = &DAT_0461d128;
    uVar5 = (**(code **)(_DAT_0461d128 + 0x10))(&DAT_0461d128,16000,8);
    func_0x006168e0(uVar5,*puVar6,(long)*(int *)((long)puVar6 + 0xc) << 3);
    (**(code **)(*(long *)puVar6[2] + 0x18))((long *)puVar6[2],*puVar6);
    *puVar6 = uVar5;
    *(undefined4 *)(puVar6 + 1) = 2000;
    _DAT_04652450 = puVar6;
  }
  puVar2 = _DAT_04652450;
  func_0x0145c290(&uStack_38);
  puVar7 = (undefined8 *)*puVar2;
  iVar8 = *(int *)((long)puVar2 + 0xc);
  puVar6 = puVar7 + iVar8;
  if ((long)iVar8 == 0) {
    puVar10 = puVar7;
  }
  else {
    do {
      while ((undefined8 *)*puVar7 == param_1) {
        puVar10 = puVar6 + -1;
        puVar6 = puVar6 + -1;
        *puVar7 = *puVar10;
        if (puVar7 == puVar6) goto LAB_0145c04e;
      }
      puVar7 = puVar7 + 1;
    } while (puVar7 != puVar6);
LAB_0145c04e:
    puVar10 = (undefined8 *)*puVar2;
    puVar6 = puVar7;
  }
  iVar4 = (int)((ulong)((long)puVar6 - (long)puVar10) >> 3);
  if (iVar4 < iVar8) {
    *(int *)((long)puVar2 + 0xc) = iVar4;
  }
  if ((char)uStack_38 != '\0') {
    func_0x0376c930(0x4652458);
  }
  func_0x03738040(param_1);
  if ((undefined8 *)param_1[7] != param_1 + 9) {
    func_0x00615360();
  }
  if (*(char *)(param_1 + 6) != '\0') {
    *(undefined1 *)(param_1 + 5) = 0xaa;
    *(undefined1 *)(param_1 + 6) = 0;
  }
  if (param_1[1] != 0) {
    *(undefined4 *)((long)param_1 + 0x14) = 0;
    (**(code **)(*(long *)param_1[3] + 0x18))();
    param_1[1] = 0;
    *(undefined4 *)(param_1 + 2) = 0;
  }
  return;
}
