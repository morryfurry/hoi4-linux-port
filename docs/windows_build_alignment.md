# Windows 版 hoi4.exe 对齐记录（1.20.2.1 / depot 394362）

用 Steam 客户端控制台 `download_depot 394360 394362 3370316893858469249` 拉取的 Windows 版内容，用于与 Linux 原生 ELF 做函数级对齐。

## 文件

| 项 | 值 |
|---|---|
| depot 目录 | `~/.local/share/Steam/steamrt64/steamapps/content/app_394360/depot_394362` |
| manifest | `3370316893858469249`（25 files, 168 MB） |
| `hoi4.exe` | 56,600,184 字节，PE32+ x64，base 0x140000000 |
| `hoi4.exe` sha256 | `d4584fdaf6593ca08696715c8fb773a87bde28727c92b6b7f796c9b01aab16fe` |
| `hoi4_rev.txt` | `0f3f565d9b77fba95875fef3912123864121fd50` |
| `clausewitz_rev.txt` | `0f3f565d9b77fba95875fef3912123864121fd50` |
| `PDXSDK.dll` | 2,521,600 字节，1165 个导出 |
| 符号文件 | **无 .pdb**（exe 里只有 PDB 路径串 `C:\mnt\gsg\hoi4\hoi4_merged\outputdir_windows\hoi4.pdb`） |

## 节区

| 节 | RVA | 大小 |
|---|---|---|
| `.text` | 0x1000 | 0x27e328 |
| `.rdata` | 0x2790000 | — |
| `.data` | 0x310d000 | — |
| `.pdata` | 0x36a7000 | 0x19d280 |

## 与 Linux ELF 的锚点交叉覆盖

- `AnchorNames()` 共 271 条，Windows exe 命中 **265** 条（`tools/win_anchor_map.py`：PE 解析 → 锚点串 VA → `.text` 里 `48/4c 8d` RIP-rel `lea` → `.pdata` RUNTIME_FUNCTION 反查函数起点）。
- Linux 锚点缓存（`~/.cache/hoi4pa/anchor_cache.tsv`，build-id 4b8afdfd…）266 条；两边都有 **261** 条。
- Windows 缺 5 条：`#~ does not own the theater`、`#~ proposed diplomatic action carries state from an earlier execution`、`AirGroupList.IsEmpty() && "Trying to delete an air group from a theatre it does not belong to"`、`Army refers to a non existing division template`、`unexpected pp spending amounts for AI strategy`。
- Windows 侧有 RTTI 类名 21,515 条（`\.?AV...`）、`Class::Method` 形字符串 4,518 条；Linux ELF 只有 20 条 `_ZTS`（无 RTTI）、`Class::Method` 字符串数同为 4,518（内容一致）→ 无可转移的新符号信息。
- 结论：Windows 版同样无符号、无 PDB，无法给出函数名/偏移；它只能用于确认两边锚点指向同一函数（261 条）。

## 交叉对照表（anchor | Linux func RVA | Windows func RVA）

| anchor | Linux | Windows |
|---|---|---|
| ` was not found in country scope ` | 0x23b5404 | 0x58d7a0 |
| `!"Unit leader type not recognied"` | 0x77ebb0 | 0x1159db0 |
| `!ForceConcentrationUnits.IsEmpty() && "Can this happen? In what situations? /BPM"` | 0x7f1db3 | 0x10f5cc0 |
| `![MD] Transfer units (air, army, navy) to another country.` | 0x51e4af | 0x1e890 |
| `!_NonLocalNodes.Contains( NodeProvince )` | 0x11eb734 | 0x12b3000 |
| `!_RelationsWithModifier.Contains( pNewRelation ) && "Already added"` | 0xaec27a | 0xd80430 |
| `!_RelationsWithModifierOnUs.Contains( pNewRelation ) && "Already added"` | 0xaec3ba | 0xd80500 |
| `!pTemplate->Get().IsFromGovernmentInExile() && "Untested code path."` | 0x747635 | 0x139fe10 |
| `!pTemplateOfExistingDivision->Get().IsFromGovernmentInExile() && "Untested code path."` | 0x747a1f | 0x13a0c60 |
| `"Adds permanent subunit and subunit category bonuses for country.` | 0x521913 | 0x18d10 |
| `"Gives rights to take resources from specified state.` | 0x520d43 | 0x1aed0 |
| `%s Not allowed to add battalion (%s) to template %s` | 0xbbd89e | 0x365e80 |
| `%s did not find template for %s in add_units_to_division_template` | 0xbbdb4e | 0x365e80 |
| `%s invalid state in transfer_state` | 0xbbe676 | 0x380cb0 |
| `%s scoped country does not have naval base` | 0xb9cdbd | 0x36af80 |
| `%s: Could not find the country owning the unit leader` | 0xb4b7f6 | 0x301ac0 |
| `%s: Duplicate AI strategy plan id '%s'` | 0x85757a | 0x68f360 |
| `%s: Failed to deduce the unit leader from scope` | 0xb46031 | 0x308160 |
| `%s: Unable to create unit leader with id %i` | 0xb8230f | 0x36c620 |
| `%s: attempted to transfer units between the two same countries` | 0xbda659 | 0x380f40 |
| `%s:%i %s is not country modifier!` | 0x8ae88e | 0x155d3e0 |
| `%s:%i %s is not state modifier!` | 0x8a986e | 0x155d220 |
| `%s:%i AI template database entry '%s' is missing a specified role.` | 0x861745 | 0x1537710 |
| `%s:%i Invalid building template group!` | 0x8ada3d | 0x155d4e0 |
| `%s:%i Province limit should be positive number!` | 0x8adaf7 | 0x155d4e0 |
| `%s:%i Province limit should be smaller or equal to state limit!` | 0x8adad1 | 0x155d4e0 |
| `%s:%i State limit should be positive number!` | 0x8ada81 | 0x155d4e0 |
| `' on a faction without a template` | 0x90f15a | 0x4cb1e0 |
| `' while creating a faction from template '` | 0x9fbd05 | 0x1a31a80 |
| `*Tried to trigger non-existant event:` | 0xb65958 | 0x1438170 |
| `0 == pRef && "this might cause ctd"` | 0x2ef32b3 | 0x228dc20 |
| `: region list contains invalid entries (max id =` | 0x908bd7 | 0x67bd80 |
| `: trigger is false for:` | 0xa7efe7 | 0x11c7aa0 |
| `A scripted template has invalid/non-enabled parent AI: %s` | 0x87840a | 0x13c7200 |
| `AI design equipment type has no category overlap with the role entry.` | 0x78f3b3 | 0x114a530 |
| `AI role '%s' is missing a specified role` | 0x7478fa | 0x139fe10 |
| `Activates specified decision for scope country` | 0x51fd05 | 0x179f0 |
| `Add mines to a strategic region for scoped country.` | 0x520c47 | 0x183b0 |
| `Add naval commander to character` | 0x51dfc3 | 0x184d0 |
| `Add opinion modifier(s) to target(s)` | 0x51d5f2 | 0x185f0 |
| `Add trait to unit leader.` | 0x51c30e | 0x14870 |
| `Add units to division template for a country. Example:` | 0x51d726 | 0x18d70 |
| `Adds a skill level to a unit leader` | 0x51bf5d | 0x14750 |
| `Adds a static modifier between current scope and target` | 0x51fb8b | 0x18770 |
| `Adds defense skill to a unit leader` | 0x51c6aa | 0x14510 |
| `Adds logistics skill to a unit leader` | 0x51c6e9 | 0x14570 |
| `Adds manpower to the country in scope or locally on a state if in state scope` | 0x51ebd2 | 0x18350 |
| `Adds planning skill to a unit leader` | 0x51bea0 | 0x14690 |
| `Adds strategy entry to country AI` | 0x51f858 | 0x17c90 |
| `Adds/removes resource production to state` | 0x51f4e6 | 0x18830 |
| `AiDesire._pAction->Equals( *pAction ) && "Should be clones"` | 0xec3c88 | 0x1a8d8a0 |
| `AiVolunteerGeneral army in front was null` | 0x7e79ac | 0x1b177d0 |
| `AiVolunteerGeneral unit was null` | 0x7e7944 | 0x1b177d0 |
| `AirGroup.IsValid() && "Can not select an invalid air group"` | 0x17e95bf | 0xbc3120 |
| `AirSupplyRequested >= 0_fixed && "Region Capacities setup incorrectly"` | 0x11e5462 | 0x12b8a20 |
| `AirTheatre != _AirTheatre && "The target air theatre was found in the source list. Will cause inf loop."` | 0x242d22d | 0x19d8c70 |
| `AirTheatreList.IsEmpty() && "Trying to remove air theatres from a country the theatre does not belong to"` | 0xd86682 | 0x731fe0 |
| `AirWing.GetCountryTag() != pTransfer->GetOwnerTag() && "We are attacking our own convoys!"` | 0x1c1ce50 | 0xc0faa0 |
| `AirWingToTransfer && "AirWingToTransfer should not be null"` | 0x2426a62 | 0x19da2a0 |
| `AllowedMissions.GetSize() <= 1 && "You can only have one mission type for a taskforce template"` | 0x2620e67 | 0xac3c10 |
| `AmountToPunction <= ReassignableUnitIdsOfArmy.GetSize()` | 0x7f6531 | 0x10e20a0 |
| `Assigned && "Failed to assign the operative to counter intelligence after its release"` | 0x145ff2f | 0xc814d6 |
| `AttackWidthNrProvinces > 0` | 0x866c36 | 0x1adb5f0 |
| `Attempting to put a port on a landlocked province!` | 0x885747 | 0x116a480 |
| `AvailableFactories >= 0 && "math fuckup, shouldn't be negative"` | 0xfacd69 | 0x1a993fb |
| `BattalionCount._pSubunit && "Sub unit definition is null, this will probably crash now"` | 0x134e3b5 | 0x484f50 |
| `Boost planning of units that are belongs to the army group/navy of this unit leader` | 0x51c4c7 | 0x148d0 |
| `Building template %s has a hard max level of %d, but terrain type %s has a max level of %d` | 0x25020b5 | 0x14e3160 |
| `Building.GetCurrentLevel() > nOldLevel && "Unsupported building level destruction."` | 0x23f506f | 0xcbc340 |
| `Builds/adds railway level between two provinces or along a path. Example:` | 0x5215a1 | 0x190d0 |
| `CSendChunk Execute: chunk ` | 0x2ef88ac | 0x2368020 |
| `Cannot create more than max number of task threads` | 0x36716f5 | 0x2563370 |
| `ChosenRole >= 0 && "AI managed to choose to update a role with index below 0"` | 0x783354 | 0x1155a60 |
| `Chunk Received [` | 0x2efa740 | 0x2368c50 |
| `Clears division cap for a division template` | 0x520992 | 0x19370 |
| `Could not determine the theatre where to create the army group` | 0x7fc4fc | 0x10f9370 |
| `Could not find any follow province` | 0x88373f | 0x1654940 |
| `Could not get track template` | 0xb23ee3 | 0x10513a0 |
| `Couldn't find an adequate prison province` | 0x883a9f | 0x16545d7 |
| `Couldn't find texture file: '` | 0x34fa476 | 0x2494a70 |
| `Create unit effect, just like in OOB, example:` | 0x51f915 | 0x19c10 |
| `Creates trade between two countries` | 0x51f525 | 0x199d0 |
| `Decision.UpdateTargetedDecisions` | 0xee7364 | 0x782320 |
| `Delete a template and its units` | 0x520a10 | 0x19eb0 |
| `Encountered a division without a valid template reference.` | 0x78ae74 | 0x1145480 |
| `Executes children effects on a random operatives that fulfills the "limit" trigger.` | 0x51db16 | 0x1bbf0 |
| `Executes children effects on a random state that fulfills the "limit" trigger.` | 0x51e56c | 0x1bdd0 |
| `Executes children effects on random controlled state that fulfills the "limit" trigger.` | 0x51e668 | 0x1b890 |
| `Executes children effects on random core state that fulfills the "limit" trigger.` | 0x51e764 | 0x1b8f0 |
| `Executes children effects on random enemy country that fulfills the "limit" trigger.` | 0x51e821 | 0x1ba10 |
| `Executes children effects on random neighbor country that fulfills the "limit" trigger.` | 0x51e7a3 | 0x1bad0 |
| `Executes children effects on random neighbor state that fulfills the "limit" trigger.` | 0x51e5ab | 0x1bb30 |
| `Executes children effects on random occupied country that fulfills the "limit" trigger.` | 0x51e91d | 0x1bb90 |
| `Executes children effects on random owned state that fulfills the "limit" trigger.` | 0x51e629 | 0x1bd10 |
| `Expected non-empty air design weight array.` | 0x78c598 | 0x1149b60 |
| `Failed to access Army Leader in captured_by effect` | 0xb586ae | 0x31119c |
| `Failed to access Army Leader in release_from_captivity effect` | 0xb592b8 | 0x3116b1 |
| `Failed to find enabled target template` | 0x783567 | 0x114c960 |
| `Failed to find faction template: %s` | 0x90a0a0 | 0x4d25b1 |
| `FieldMarshalArmyCap > 0 && "Assuming FieldMarshalArmyCap > 0 if NumWantedArmyGroups > 1"` | 0x7f2e16 | 0x10fa240 |
| `Fires a unit leader event for owner country.` | 0x51c767 | 0x15290 |
| `FocusNavalAirEntry num national focuses %i` | 0x82c919 | 0x6ad9e0 |
| `FocusNavalAirEntry size %i` | 0x82c8dd | 0x6ad9e0 |
| `FocusNavalEntry num national focuses %i` | 0x82c6b0 | 0x6ad9e0 |
| `Force allows division recruiting for a division template` | 0x5209d1 | 0x1d570 |
| `Front %s: reassigned %i units to army %i:` | 0x7fb5cb | 0x10f8c80 |
| `Give [hours] of supply to units being controlled by this leader.` | 0x51c728 | 0x151d0 |
| `Goes to stated province.` | 0x51f75c | 0x1af90 |
| `Grant experience to the scoped in unit leader. Cannot be used to remove experience.` | 0x51c488 | 0x14a50 |
| `Harm an operative. The specified value is subject to modifiers.` | 0x520f7a | 0x1b050 |
| `Hourly tick on ` | 0x20f8430 | 0x1f3890 |
| `IndexToUse >= 0 && IndexToUse < SkillModifiers.GetSize()` | 0x8f3240 | 0x1503c10 |
| `Invalid AI decision when processing incoming diplomatic action!` | 0xacc4ce | 0x15b7470 |
| `Invalid Decision Category %s` | 0xb8be6d | 0x3c1790 |
| `Invalid Decision ID for activate decision effect` | 0xb8c198 | 0x3c0020 |
| `Invalid Decision ID for activate_mission_tooltip` | 0xb8b8f4 | 0x3bf8c0 |
| `Invalid Decision ID for add_days_mission_timeout` | 0xb8f3f8 | 0x3bfcc0 |
| `Invalid Decision ID for add_days_remove` | 0xb8edc8 | 0x3bfd70 |
| `Invalid Decision ID for targeted decision effect` | 0xb8d8e8 | 0x3c15c0 |
| `Invalid Decision ID for unlock_decision_tooltip` | 0xb8b218 | 0x3c1820 |
| `Invalid ai weights token!` | 0x842094 | 0x6a2c60 |
| `Invalid division reference in country list of sent expedtionary forces.` | 0x83035b | 0x6b0090 |
| `Invalid doctrine token in has_doctrine trigger: %s` | 0xb3098f | 0x5746dc |
| `Invalid folder token in has_any_grand_doctrine trigger: %s` | 0xb32b89 | 0x574820 |
| `Invalid or missing subdoctrine in mastery trigger` | 0xb322b1 | 0x575a50 |
| `Invalid or missing track in mastery trigger` | 0xb31a61 | 0x575aa0 |
| `Invalid province for add_building_construction:` | 0xb3d9ad | 0x336320 |
| `Invalid random state for effect` | 0xb6bb17 | 0x143d310 |
| `Invalid result for handling no units for one of the sides in a border war.` | 0xb92d16 | 0x37e130 |
| `Invalid states for start_border_war` | 0xb90358 | 0x34e5e0 |
| `Invalid subunit scripted in AI template. (at %s)` | 0x86383b | 0x15374f0 |
| `Invalid track token in has_doctrine trigger: %s` | 0xb30fd9 | 0x5745e0 |
| `Invalid track token in has_subdoctrine_in_track trigger: %s` | 0xb313f9 | 0x574980 |
| `Invalid value '%s' for 'division_names_group' in AI template. (at %s)` | 0x862fe3 | 0x15387c0 |
| `Invasion front with no units` | 0x779cac | 0x115a780 |
| `IsProvince() && "Trying to get a province building level on state building status"` | 0x89b444 | 0x120b020 |
| `Missing localization key for state category: %s` | 0x89bcf0 | 0x120b020 |
| `Mission set to BuildIntelNetwork but no state has been specified` | 0x7c68f0 | 0x1162df0 |
| `Naval base province without sea province` | 0x11ecdc4 | 0x12bb990 |
| `PEACE_TREATY_THREAT` | 0xe98135 | 0xeb6d80 |
| `Packet of ` | 0x34ccb9d | 0x2476c30 |
| `PreviousArmyId != NewArmyId` | 0x7f740c | 0x10f8740 |
| `RESOURCES_ADDITIONAL_TOOLTIP` | 0xdcabb0 | 0xa204d0 |
| `Remove opinion modifier from target` | 0x51d669 | 0x1c850 |
| `Remove resource right to state for scope country. remove_resource_rights = ID` | 0x520d82 | 0x1c970 |
| `Remove trait from unit leader` | 0x51c3cb | 0x14d50 |
| `Remove unit leader role to character` | 0x51e002 | 0x1cb50 |
| `Removes a static modifier between current scope and target` | 0x51fbca | 0x1c8b0 |
| `Removes decision on cooldown to reactivate or remove.` | 0x51ff7b | 0x1c550 |
| `Removes targeted decisions or mission.` | 0x51fe40 | 0x1caf0 |
| `Runs the effect as long as a trigger is true` | 0x52075b | 0x1eb30 |
| `Scope does not have a UnitLeader` | 0xb4848d | 0x2ff730 |
| `Sending blob size ` | 0x2ef8702 | 0x2367160 |
| `Sending chunk ` | 0x2efa991 | 0x23697d0 |
| `Set division cap for a division template` | 0x520953 | 0x1d5d0 |
| `Set lock status for a division template` | 0x5208d5 | 0x1d630 |
| `Specified path was invalid, fallback not enabled` | 0x12171a9 | 0xf0b4d0 |
| `States are controlled by an enemy for start_border_war` | 0xb90476 | 0x34e5e0 |
| `States are controlled by an friend for start_border_war` | 0xb9051d | 0x34e5e0 |
| `States are controlled by same county` | 0xb902f3 | 0x34e5e0 |
| `States are not neighbor for start_border_war` | 0xb905b5 | 0x34e5e0 |
| `The effect scope is not a unit leader!` | 0xb46258 | 0x30a980 |
| `The unit leader deduced is not an operative.` | 0xb9a7b1 | 0x3680b0 |
| `There is no localization for the autonomous state name: %s` | 0xa3807a | 0x6c0b40 |
| `Unable to find a suitable province to deploy template. Country=` | 0x75057c | 0x139ecc0 |
| `Unexpected operative state` | 0x7c21fa | 0x1163670 |
| `Unit has no controller and not being transferred, this should be handled :` | 0x7287fb | 0x1108380 |
| `Unit leader controls no armies` | 0xb4d220 | 0x300d35 |
| `Unit with null province in front AI!` | 0x7efde4 | 0x10f4820 |
| `Unknown node type` | 0x27c33b8 | 0x1aa7c80 |
| `Unknown tactic in has_tactic trigger: %s` | 0xb32976 | 0x573fc0 |
| `Unsupported target in state_event: trigger_for = %s` | 0xb65629 | 0x143e580 |
| `Using deprecated property 'column_swap_factor' in AI template. (at %s)` | 0x86312f | 0x15387c0 |
| `Using deprecated property 'match_to_count' in AI template. (at %s)` | 0x861148 | 0x1537b20 |
| `Using deprecated property 'match_value' in AI template. (at %s)` | 0x862838 | 0x1537950 |
| `Using deprecated property 'stat_weights' in AI template. (at %s)` | 0x862e8b | 0x15387c0 |
| `Using deprecated property 'target_width' in AI template. (at %s)` | 0x863093 | 0x15387c0 |
| `Using deprecated property 'weight' in AI template. (at %s)` | 0x86287b | 0x1537950 |
| `Using deprecated property 'width_weight' in AI template. (at %s)` | 0x8630ef | 0x15387c0 |
| `Volunteers transfer - Armies should belong to some theatre at this point!` | 0xaf8356 | 0x15c5930 |
| `Volunteers transfer - There is an army in the wrong theatre!` | 0xaf8256 | 0x15c5930 |
| `We have a front section but the number of provinces is zero!` | 0x7f2c7e | 0x10fa240 |
| `Why are we being asked to give state control to country I am not fighting with in a war?` | 0xab624d | 0x11981d0 |
| `Why are we trying to give state control to country I am not fighting with in a war?` | 0xab8346 | 0x11a7420 |
| `Wrong target in state_event: trigger_for = %s` | 0xb6633c | 0x1437150 |
| `XpType was neither ARMY, NAVY, or AIR` | 0x7810b9 | 0x115ae90 |
| `_Priority_AboveNormal` | 0x367077c | 0x2562750 |
| `_ProvinceId == ProvinceId && "Province ID outside expected range"` | 0x752711 | 0x139d080 |
| `_set_autonomy_: could not find the autonomy state` | 0xbeb006 | 0x379ac0 |
| `add a division template to country` | 0x51d6a8 | 0x1a150 |
| `add a timed trait to unit leader` | 0x51c34d | 0x147b0 |
| `add air experience for country` | 0x51ef83 | 0x18ef0 |
| `add army experience for country` | 0x51ef05 | 0x18fb0 |
| `add efficiency factor to strategic region for from country` | 0x51fefd | 0x18710 |
| `add naval experience for country` | 0x51ef44 | 0x1b590 |
| `add trait to unit leader` | 0x51c38c | 0x14db0 |
| `add_building_construction: indicated province` | 0xb3d8ec | 0x336320 |
| `adds victory point to province` | 0x52161f | 0x18dd0 |
| `adds/removes days to 'days_remove' value of a decision` | 0x51fe7f | 0x18050 |
| `adjacency.tick` | 0x12bd9ac | 0xd0cec0 |
| `ai lacks capital and still tries to solve supply` | 0x71879b | 0x1118840 |
| `an on action is called during deletion` | 0x22b7557 | 0xacecf0 |
| `cancel border war between two states` | 0x520896 | 0x19130 |
| `changes the description of unit leader. no tooltip is generated` | 0x51c155 | 0x14ff0 |
| `changes the name of unit leader. no tooltip is generated` | 0x51c0d7 | 0x15050 |
| `changes the portrait of unit leader. no tooltip is generated` | 0x51c116 | 0x150b0 |
| `country.calc_modifier` | 0xd52297 | 0x723f00 |
| `country.daily_parallel` | 0x20fe596 | 0x1eb200 |
| `countryHourlyUpdateOnlyChangeSafePrivateAndCache` | 0x2102f1c | 0x1eebb0 |
| `create a ship from another country and assign it to the reserve fleet.` | 0x52126e | 0x19bb0 |
| `damages units for given conditions. no tooltip generated` | 0x52165e | 0x19cd0 |
| `delete units of a country. no tooltip is generated. example:` | 0x51f954 | 0x19e50 |
| `deletes units that uses a specific template :` | 0x5210b5 | 0x19f10 |
| `false && "A scripted trigger uses the same name as a coded trigger."` | 0x1335b91 | 0xb0d110 |
| `false && "Orphaned AI general without military minister!"` | 0x7e75b3 | 0x1b163a0 |
| `finalizes border war between two states, wins or cancels it` | 0x520857 | 0x1a930 |
| `incorrect header check` | 0x35ab434 | 0x24d4d50 |
| `launch nuke at a state. usage :` | 0x51d4b7 | 0x1b230 |
| `modify unit leader flag. Only modifies if flag already exists.` | 0x51c57d | 0x14b10 |
| `nNextUsableIndex == nNumUsableNavalBases` | 0x82f9dd | 0x6b1440 |
| `no arms factory building template defined` | 0x88d9fb | 0x6cd4a0 |
| `no industrial complex building template defined` | 0x88daa9 | 0x6cd4a0 |
| `no infrastructure building template defined` | 0x88d89f | 0x6cd4a0 |
| `no naval base building template defined` | 0x88d94d | 0x6cd4a0 |
| `no rail way building template defined` | 0x88d7f1 | 0x6cd4a0 |
| `no supply node building template defined` | 0x88d743 | 0x6cd4a0 |
| `pArmy && "Expeditionary army ref no longer valid"` | 0xa50070 | 0xdae880 |
| `pCheckProv && "Province was null, investigate"` | 0x74f874 | 0x1395630 |
| `pMovingTo && "How can we be moving but not have a province to move to?"` | 0x72caa4 | 0x11163a0 |
| `pNextTargetTemplate->GetToken() == ReplaceWithToken` | 0x877aa9 | 0x19c20a1 |
| `pPlan->IsArmyGroup() == false` | 0x7fdaa7 | 0x10e1d10 |
| `pPreviousProvince && "pPreviousProvince is null, something wrong"` | 0x80833c | 0x10e65f4 |
| `pRole->GetAITemplateEntries().Contains( pBestTargetIncludingSuccessors )` | 0x747b3e | 0x13a0c60 |
| `pState != nullptr && "Effect checking state owner needs a scope with state assigned."` | 0xb5d224 | 0x588a20 |
| `pState != nullptr && "Trigger checking state controller needs a scope with state assigned."` | 0x1358fe5 | 0x597480 |
| `pState && "What kind of building has no state?"` | 0x752b5e | 0x1399d20 |
| `pTargetProv == Target._pProvince && "These should be same, right?"` | 0x8656d5 | 0x1ad9cf0 |
| `pTargetProvince && "couldn't select target for operation"` | 0x7c637e | 0x11677e0 |
| `pUnit && pUnit->GetLocation()` | 0x7e8e1d | 0x1b12a60 |
| `pUnit->GetLocation() shouldn't be null` | 0x717ff7 | 0x1118840 |
| `releases specified country as a puppet using your owned or controlled states` | 0x51ed4c | 0x1c250 |
| `releases specified country as a puppet using your owned states` | 0x51ed0d | 0x1c190 |
| `releases specified country as puppet using states you own or control` | 0x51edca | 0x1c310 |
| `remove a unit leader ( remove_unit_leader=ID )` | 0x51c290 | 0x14cf0 |
| `remove exile tag from scope unit leader. remove_exile_tag = yes` | 0x51c098 | 0x14c30 |
| `reset name of a province back to localization one.` | 0x51fb4c | 0x1cc70 |
| `scripted_gui.window` | 0x25d90e4 | 0xbdf770 |
| `set controller for province` | 0x51d822 | 0x1ded0 |
| `set controller for state` | 0x51d7e3 | 0x1e0b0 |
| `set owner and controller for state` | 0x51d765 | 0x1e830 |
| `set_province_name = { id = <province id> name = <string> } - Set name for a province` | 0x51fb0d | 0x1df30 |
| `sets victory points for a province` | 0x5215e0 | 0x1e290 |
| `start a border war between two states. Example:` | 0x5207d9 | 0x1e470 |
| `start_border_war: no units available for attacker state %d` | 0xb928c6 | 0x37e130 |
| `start_border_war: no units available for defender state %d` | 0xb92901 | 0x37e130 |
| `theatremanager.endbundle` | 0x2526e95 | 0xf771b0 |
| `trying to add a non border province for start_border_war` | 0xb9128e | 0x34e5e0 |
| `trying to delete the same 2d object twice` | 0x303f048 | 0x22aa0b0 |
| `unlock_subunit: Invalid subunit %s` | 0xb3024a | 0x572110 |
| `vScore > 0_fixed && "Choosing a focus that is not interesting for AI! Tell Henrik H."` | 0x7d2c56 | 0x13b9f40 |
| `weird ai defense state assignment` | 0x725c5f | 0x111e7d0 |
