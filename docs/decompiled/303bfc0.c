/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulong FUN_0313bfc0(long *param_1,byte param_2,int *param_3,float *param_4,float *param_5,
                  byte param_6,long *param_7,float *param_8,long *param_9)

{
  uint uVar1;
  undefined1 auVar2 [16];
  long lVar3;
  int extraout_var;
  int iVar4;
  ulong uVar5;
  undefined7 uVar6;
  char cVar7;
  ulong uVar8;
  bool bVar9;
  bool bVar10;
  float fVar11;
  undefined8 extraout_XMM0_Qb;
  undefined1 auVar12 [16];
  float fVar13;
  float fVar14;
  float fVar15;
  float fVar16;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined1 auStack_58 [16];
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined8 uStack_38;
  undefined4 uStack_30;
  
  bVar9 = (char)param_1[0x25] != '\0';
  bVar10 = *(int *)((long)param_1 + 0xcc) != 0;
  cVar7 = *(char *)((long)param_1 + 0x144);
  if ((cVar7 == '\0') && (!bVar10 || !bVar9)) {
    return 0;
  }
  fVar11 = param_8[2];
  fVar13 = fVar11;
  if (((cVar7 == '\0') && (bVar10 && bVar9)) &&
     (_DAT_038755f8 < (float)(_DAT_037a8cd0 & (uint)*(float *)((long)param_1 + 0x114)))) {
    fVar13 = *(float *)((long)param_1 + 0x114) * fVar11;
    param_8[2] = fVar13;
  }
  fVar15 = *(float *)(param_1 + 0xe) + *param_8;
  *param_8 = fVar15;
  fVar14 = *(float *)((long)param_1 + 0x74) + param_8[1];
  param_8[1] = fVar14;
  fVar16 = _DAT_03799194;
  fVar11 = fVar11 + _DAT_03875ef4;
  if (_DAT_038755f8 < (float)(_DAT_037a8cd0 & (uint)fVar11)) {
    if (*(char *)((long)param_1 + 0x134) == '\0') {
      *param_8 = ((float)*param_3 * _DAT_03799194 + *(float *)(param_1 + 0xe)) * fVar11 + fVar15;
      fVar16 = *(float *)((long)param_1 + 0x74) - (float)param_3[1] * fVar16;
    }
    else {
      *param_8 = *(float *)(param_1 + 0xe) * fVar11 + fVar15;
      fVar16 = *(float *)((long)param_1 + 0x74);
    }
    param_8[1] = fVar16 * fVar11 + fVar14;
  }
  *(float *)(param_1 + 0x10) = fVar13;
  *(float *)((long)param_1 + 0x94) = fVar13;
  *(float *)(param_1 + 0x16) = *param_8;
  *(float *)((long)param_1 + 0xb4) = param_8[1];
  *(undefined4 *)(param_1 + 0x17) = 0;
  uVar1 = *(uint *)(param_1 + 0x2b);
  uVar5 = (ulong)uVar1;
  if (uVar1 == 1) {
    lVar3 = param_1[0x2a];
    *param_9 = param_1[0x29];
    param_9[1] = lVar3;
    if (param_7 != (long *)0x0) {
      iVar4 = (int)*param_9;
      if ((int)*param_9 < (int)*param_7) {
        iVar4 = (int)*param_7;
      }
      *(int *)param_9 = iVar4;
      iVar4 = *(int *)((long)param_9 + 4);
      if (*(int *)((long)param_9 + 4) < *(int *)((long)param_7 + 4)) {
        iVar4 = *(int *)((long)param_7 + 4);
      }
      *(int *)((long)param_9 + 4) = iVar4;
      iVar4 = (int)param_9[1];
      if ((int)param_7[1] < (int)param_9[1]) {
        iVar4 = (int)param_7[1];
      }
      *(int *)(param_9 + 1) = iVar4;
      uVar1 = *(uint *)((long)param_9 + 0xc);
      if ((int)*(uint *)((long)param_7 + 0xc) < (int)*(uint *)((long)param_9 + 0xc)) {
        uVar1 = *(uint *)((long)param_7 + 0xc);
      }
      uVar5 = (ulong)uVar1;
      *(uint *)((long)param_9 + 0xc) = uVar1;
      goto LAB_0313c1a1;
    }
    cVar7 = *(char *)((long)param_1 + 0x144);
LAB_0313c1d3:
    uVar5 = CONCAT71((int7)(uVar5 >> 8),0x10);
LAB_0313c1d5:
    uVar8 = uVar5 & 0xff | 8;
    if (!bVar10 || !bVar9) {
      uVar8 = uVar5 & 0xff;
    }
    if (cVar7 == '\0') {
      return uVar8;
    }
  }
  else {
    if ((uVar1 != 0) || (param_7 == (long *)0x0)) {
      uVar5 = 0;
      goto LAB_0313c1d5;
    }
    lVar3 = param_7[1];
    *param_9 = *param_7;
    param_9[1] = lVar3;
LAB_0313c1a1:
    cVar7 = '\0';
    if (*(char *)((long)param_1 + 0x144) == '\0') goto LAB_0313c1d3;
    lVar3 = param_9[1];
    param_1[0x29] = *param_9;
    param_1[0x2a] = lVar3;
    *(undefined1 *)((long)param_1 + 0x145) = 1;
    uVar8 = (ulong)(byte)((bVar10 && bVar9) << 3 | 0x10);
  }
  uVar6 = (undefined7)(uVar5 >> 8);
  uVar5 = CONCAT71(uVar6,(param_1[0x27] != 0 & param_2) * '\x02' | (byte)uVar8) | 1;
  if ((param_2 & 2) == 0) {
    return uVar5;
  }
  param_6 = *(char *)((long)param_1 + 0x31) == '\0' | param_6;
  if (((param_6 == 1) && (param_1[0x27] != 0)) &&
     ((*(char *)((long)param_1 + 0x145) == '\0' ||
      (((((float)(int)param_1[0x29] <= *param_5 * *param_4 &&
         (*param_5 * *param_4 <= (float)(int)param_1[0x2a])) &&
        ((float)*(int *)((long)param_1 + 0x14c) <= param_5[1] * param_4[1])) &&
       (param_5[1] * param_4[1] <= (float)*(int *)((long)param_1 + 0x154))))))) {
    if (_DAT_038755f8 < (float)((uint)(param_8[2] + _DAT_03875ef4) & _DAT_037a8cd0)) {
      uStack_60 = 0;
      uStack_68 = *(undefined8 *)param_5;
      uStack_48 = (**(code **)(*param_1 + 0x150))(param_1);
      auStack_58 = ZEXT416((uint)param_8[2]);
      uStack_40 = extraout_XMM0_Qb;
      (**(code **)(*param_1 + 0x160))(param_1);
      auVar12._0_4_ = (float)uStack_68 - (float)uStack_48;
      auVar12._4_4_ = uStack_68._4_4_ - (uStack_48._4_4_ + (float)extraout_var);
      auVar12._8_4_ = (float)uStack_60 - (float)uStack_40;
      auVar12._12_4_ = uStack_60._4_4_ - uStack_40._4_4_;
      auVar2._4_4_ = param_8[2];
      auVar2._0_4_ = auStack_58._0_4_;
      auVar2._8_4_ = auStack_58._4_4_;
      auVar2._12_4_ = 0;
      divps(auVar12,auVar2);
    }
    uStack_30 = 0;
    uStack_38 = 0;
    uStack_78 = 0;
    uStack_70 = 0;
    uStack_88 = 0;
    uStack_80 = 0;
    uStack_98 = 0;
    uStack_90 = 0;
    uStack_a8 = 0;
    uStack_a0 = 0;
    fVar11 = (float)(**(code **)(*param_1 + 0x80))(param_1,&uStack_a8,&uStack_38,0);
    if ((fVar11 != _DAT_03793474) || (NAN(fVar11) || NAN(_DAT_03793474))) goto LAB_0313c37c;
  }
  if (param_6 != 0) {
    return uVar5;
  }
LAB_0313c37c:
  return CONCAT71(uVar6,(char)uVar5) | 4;
}
