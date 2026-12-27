long FUN_03144db0(long param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  long lVar2;
  long lVar3;
  int iVar4;
  ulong uVar5;
  long *plVar6;
  
  uVar5 = func_0x03757f20(param_2);
  plVar6 = *(long **)(*(long *)(param_1 + 0x108) +
                     ((uVar5 & 0xffffffff) % (ulong)*(uint *)(param_1 + 0x104)) * 8);
  if (plVar6 != (long *)0x0) {
    uVar1 = *param_2;
    lVar2 = param_2[1];
    do {
      lVar3 = *plVar6;
      if (*(long *)(lVar3 + 0x18) == lVar2) {
        if (lVar2 == 0) {
          return lVar3;
        }
        iVar4 = func_0x00616d30(*(undefined8 *)(lVar3 + 0x10),uVar1,lVar2);
        if (iVar4 == 0) {
          return lVar3;
        }
      }
      plVar6 = (long *)plVar6[1];
    } while (plVar6 != (long *)0x0);
  }
  return 0;
}
