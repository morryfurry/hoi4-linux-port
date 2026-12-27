/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

long FUN_02349c10(undefined8 *param_1,uint param_2)

{
  bool bVar1;
  uint uVar2;
  uint *puVar3;
  long lVar4;
  ulong uVar5;
  ulong uVar6;
  uint *puVar7;
  long lVar8;
  
  puVar7 = (uint *)*param_1;
  uVar5 = (ulong)*(int *)((long)param_1 + 0xc);
  puVar3 = puVar7 + uVar5 * 4;
  if (0 < (long)uVar5) {
    uVar5 = uVar5 & 0xfffffffffffffff;
    do {
      uVar6 = uVar5 >> 1;
      if (puVar7[uVar6 * 4] < param_2) {
        lVar8 = ((uint)uVar5 & 1) + uVar6;
      }
      else {
        lVar8 = 0;
      }
      puVar7 = puVar7 + lVar8 * 4;
      bVar1 = 1 < uVar5;
      uVar5 = uVar6;
    } while (bVar1);
  }
  if (((puVar7 == puVar3) || (param_2 < *puVar7)) ||
     ((lVar8 = (long)(int)param_2 * 0x78, *(int *)(_DAT_0464ca28 + 0x68 + lVar8) != 0 &&
      ((_DAT_046b76a8 == (code *)0x0 ||
       (lVar4 = _DAT_0464ca28 + lVar8, uVar2 = (*_DAT_046b76a8)(),
       (*(uint *)(lVar4 + 0x68) & uVar2) == 0)))))) {
    lVar4 = 0;
  }
  else {
    lVar4 = *(long *)(puVar7 + 2);
    if ((*(byte *)(_DAT_0464ca28 + 0x60 + lVar8) & 0x10) != 0) {
      lVar8 = 100000;
      if (lVar4 < 100000) {
        lVar8 = lVar4;
      }
      lVar4 = 0;
      if (-1 < lVar8) {
        lVar4 = lVar8;
      }
    }
  }
  return lVar4;
}
