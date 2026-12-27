long * FUN_013bd990(long param_1,undefined8 param_2,undefined8 param_3)

{
  uint uVar1;
  long lVar2;
  char cVar3;
  long *plVar4;
  ulong uVar5;
  undefined1 auStack_50 [16];
  undefined8 uStack_40;
  undefined8 uStack_38;
  
  plVar4 = (long *)0x0;
  uStack_40 = param_2;
  uStack_38 = param_3;
  func_0x037382e0(auStack_50,0,&UNK_0384062b,1);
  if (param_1 != 0) {
    uVar1 = *(uint *)(param_1 + 0x1c);
    if (0 < (int)uVar1) {
      uVar5 = 0;
      do {
        plVar4 = *(long **)(*(long *)(param_1 + 0x10) + uVar5 * 8);
        lVar2 = *plVar4;
        if ((char)plVar4[2] == '\x01') {
          cVar3 = func_0x00f6ee20(uStack_40,plVar4,1);
          if (cVar3 == '\0') {
            if (lVar2 != 0) {
              cVar3 = func_0x01c06e80(lVar2,uStack_40);
              if (cVar3 == '\0') goto LAB_013bd9f8;
            }
            cVar3 = func_0x00f6ee20(uStack_38,plVar4,1);
            if (cVar3 == '\0') {
              if (lVar2 != 0) {
                cVar3 = func_0x01c06e80(lVar2,uStack_38);
                goto LAB_013bd9f0;
              }
              goto LAB_013bda9d;
            }
          }
        }
        else {
          if (lVar2 == 0) goto LAB_013bda9d;
          cVar3 = func_0x01c06e80(lVar2,uStack_40);
          if (cVar3 != '\0') {
            cVar3 = func_0x01c06e80(lVar2,uStack_38);
LAB_013bd9f0:
            if (cVar3 != '\0') goto LAB_013bda9d;
          }
        }
LAB_013bd9f8:
        uVar5 = uVar5 + 1;
      } while (uVar1 != uVar5);
    }
    plVar4 = (long *)0x0;
  }
LAB_013bda9d:
  func_0x037383a0(auStack_50);
  return plVar4;
}
