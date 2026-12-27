void FUN_0372c4e0(long *param_1)

{
  undefined1 uVar1;
  long lVar2;
  int iVar3;
  
  if (*(char *)((long)param_1 + 0xc) == '\n') {
    *(int *)(param_1 + 1) = (int)param_1[1] + 1;
  }
  if (*(char *)((long)param_1 + 0xd) == '\0') {
    iVar3 = *(int *)((long)param_1 + 0x4c);
    lVar2 = (**(code **)(*param_1 + 0x78))(param_1);
    if (iVar3 < lVar2) {
      if ((long *)param_1[7] == (long *)0x0) {
        lVar2 = param_1[8];
      }
      else {
        lVar2 = *(long *)param_1[7];
      }
      iVar3 = *(int *)((long)param_1 + 0x4c);
      uVar1 = *(undefined1 *)(lVar2 + iVar3);
    }
    else {
      iVar3 = *(int *)((long)param_1 + 0x4c);
      uVar1 = 0xff;
    }
    *(int *)((long)param_1 + 0x4c) = iVar3 + 1;
    *(undefined1 *)((long)param_1 + 0xc) = uVar1;
  }
  else {
    *(undefined1 *)((long)param_1 + 0xd) = 0;
  }
  return;
}
