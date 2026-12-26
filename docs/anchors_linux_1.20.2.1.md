# HOI4 Linux 原生 ELF — 字符串锚点解析表（v1.20.2.1, build-id 4b8afdfd67524b45a4fc1231d1d63377cd506bde）

来源：`./hoi4` 真实进程内由 `libhoi4_perf_accel_linux.so` 的 `ResolveAllAnchors()` 解析（LD_PRELOAD）+ `build/anchor_explore --all`（xref/func RVA）；入口已用 `.eh_frame` FDE 起点校正（`[anchor] ehframe fns=130506 snapped=1`）。

| anchor | xref RVA | func RVA | 状态 |
|---|---|---|---|
| `country.calc_modifier` | 0xd52297 | 0xd52280 | resolved |
| `countryHourlyUpdateOnlyChangeSafePrivateAndCache` | 0x2102f1c | 0x2102c40 | resolved |
| `adjacency.tick` | 0x12bd9ac | 0x12bd990 | resolved |
| `Decision.UpdateTargetedDecisions` | 0xee7364 | 0xee7350 | resolved |
| `country.daily_parallel` | 0x20fe596 | 0x20faba0 | resolved |
| `Hourly tick on` | 0x20f8430 | 0x20f7c10 | resolved |
| `Naval base province without sea province` | 0x11ecdc4 | 0x11ec840 | resolved |
| `!_NonLocalNodes.Contains( NodeProvince )` | 0x11eb734 | 0x11eb520 | resolved |
| `Unknown node type` | 0x27c33b8 | 0x27c2e50 | resolved |
| `scripted_gui.window` | 0x25d90e4 | 0x25d90d0 | resolved |
| `theatremanager.endbundle` | 0x2526e95 | 0x2526e00 | resolved |
| `PEACE_TREATY_THREAT` | 0xe98135 | 0xe97520 | resolved |
| `RESOURCES_ADDITIONAL_TOOLTIP` | 0xdcabb0 | 0xdca910 | resolved |
| `NewController:` | — | — | UNRESOLVED: 字符串唯一但引用 2 处 |
| `Specified path was invalid, fallback not enabled` | 0x12171a9 | 0x1216aa0 | resolved |
| `Packet of` | 0x34ccb9d | 0x34ccb30 | resolved |
| `Chunk Received [` | 0x2efa740 | 0x2efa6c0 | resolved |
| `CSendChunk Execute: chunk` | 0x2ef88ac | 0x2ef8850 | resolved |
| `Sending blob size` | 0x2ef8702 | 0x2ef85d0 | resolved |
| `Sending chunk` | 0x2efa991 | 0x2efa950 | resolved |
| `Couldn't find texture file: '` | 0x34fa476 | 0x34fa2f0 | resolved |
| `trying to delete the same 2d object twice` | 0x303f048 | 0x303f010 | resolved |
| `was not found in country scope` | 0x23b5404 | 0x23b5360 | resolved |
| `an on action is called during deletion` | 0x22b7557 | 0x22b72f0 | resolved |
| `_Priority_AboveNormal` | 0x367077c | 0x36706e0 | resolved |
| `Cannot create more than max number of task threads` | 0x36716f5 | 0x3671630 | resolved |
| `incorrect header check` | 0x35ab434 | 0x35a6b90 | resolved |
| `ai lacks capital and still tries to solve supply` | 0x71879b | 0x717e30 | resolved |
| `AirSupplyRequested >= 0_fixed && "Region Capacities setup incorrectly"` | 0x11e5462 | 0x11e4ee0 | resolved |
| `AirGroupList.IsEmpty() && "Trying to delete an air group from a theatre it does not belong to"` | 0x1b270e1 | 0x1b26e90 | resolved |
| `AirTheatreList.IsEmpty() && "Trying to remove air theatres from a country the theatre does not belong to"` | 0xd86682 | 0xd86440 | resolved |
| `AirTheatre != _AirTheatre && "The target air theatre was found in the source list. Will cause inf loop."` | 0x242d22d | 0x242cc90 | resolved |
| `AirGroup.IsValid() && "Can not select an invalid air group"` | 0x17e95bf | 0x17e9510 | resolved |
| `AirWingToTransfer && "AirWingToTransfer should not be null"` | 0x2426a62 | 0x2426970 | resolved |
| `AirWing.GetCountryTag() != pTransfer->GetOwnerTag() && "We are attacking our own convoys!"` | 0x1c1ce50 | 0x1c1ce00 | resolved |
| `AllowedMissions.GetSize() <= 1 && "You can only have one mission type for a taskforce template"` | 0x2620e67 | 0x2620d60 | resolved |
| `BattalionCount._pSubunit && "Sub unit definition is null, this will probably crash now"` | 0x134e3b5 | 0x134e160 | resolved |
| `Army refers to a non existing division template` | 0x1b6498f | 0x1b640e0 | resolved |
| `AvailableFactories >= 0 && "math fuckup, shouldn't be negative"` | 0xfacd69 | 0xfacc30 | resolved |
| `Assigned && "Failed to assign the operative to counter intelligence after its release"` | 0x145ff2f | 0x145fe20 | resolved |
| `Building template %s has a hard max level of %d, but terrain type %s has a max level of %d` | 0x25020b5 | 0x2501ed0 | resolved |
| `Building.GetCurrentLevel() > nOldLevel && "Unsupported building level destruction."` | 0x23f506f | 0x23f4dd0 | resolved |
| `AiDesire._pAction->Equals( *pAction ) && "Should be clones"` | 0xec3c88 | 0xec39f0 | resolved |
| `false && "A scripted trigger uses the same name as a coded trigger."` | 0x1335b91 | 0x1335160 | resolved |
| `pState != nullptr && "Trigger checking state controller needs a scope with state assigned."` | 0x1358fe5 | 0x1358a80 | resolved |
| `0 == pRef && "this might cause ctd"` | 0x2ef32b3 | 0x2ef3210 | resolved |

总计 271 条：resolved 266，unresolved 4（`NewController:` 字符串唯一但 2 处引用；3 条字符串 refs=0），multi-ref 1。2026-12-27 04:13 由 `/tmp/cand_out.txt` 的 226 条 `OK refs=1` 候选中并入 225 条（已去掉与旧表重复者）。
其中 `ai lacks capital and still tries to solve supply` 的启发式回溯落在 0x7186c0（函数中部），经 `.eh_frame` FDE 起点校正为 0x717e30（区间 [0x717e30,0x71886b)）；`HOI4PA_ANCHOR_EHFRAME=1`（默认开）在 `preload_main.cpp` 里执行该校正。

