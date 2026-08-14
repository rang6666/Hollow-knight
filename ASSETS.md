# 素材来源与替换说明

本项目中的角色 PNG 只读导出自用户本机的合法安装目录：

```text
D:\SteamLibrary\steamapps\common\Hollow Knight\hollow_knight_Data
```

原游戏目录没有被修改。Unity `.assets/.resS` 文件仅被读取，生成结果写入本项目的
`assets`。`assets/export_manifest.json` 与两个 `metadata.json` 记录来源、帧数、FPS、
画布尺寸和原始精灵名称。

## 动画解包方式

本项目没有手工临摹角色，也没有把静态部件伪装成原动画。解包流程读取了游戏使用的
Team Cherry `tk2dSpriteAnimation` 与 `tk2dSpriteCollectionData`：

- 辐光：`sharedassets407.assets` 中的 `Radiance Anim` / `Radiance Cln`，共解析
  56 个动画片段、285 个精灵定义，再按 UV、旋转图集信息与原始 FPS 烘焙。
- 小骑士：`resources.assets` 中的 `Knight` 动画库与精灵集合，共解析
  214 个动画片段、891 个精灵定义。
- 辐光太阳轮与补充组件来自 `sharedassets459.assets`。

## 当前接入片段

### 小骑士

| 目录 | 原片段 | 帧数 / FPS |
|---|---|---|
| `assets/player/animations/idle` | `Idle` | 9 / 12 |
| `assets/player/animations/run` | `Run` | 13 / 12 |
| `assets/player/animations/airborne` | `Airborne` | 12 / 16 |
| `assets/player/animations/fall` | `Fall` | 6 / 12 |
| `assets/player/animations/dash` | `Dash` | 12 / 25 |
| `assets/player/animations/slash` | `Slash` | 15 / 20 |
| `assets/player/animations/slashalt` | `SlashAlt` | 15 / 20 |
| `assets/player/animations/upslash` / `downslash` | `UpSlash` / `DownSlash` | 15 / 20 |
| `assets/player/animations/slasheffect*` | `SlashEffect` / `SlashEffectAlt` | 6 / 40 |
| `assets/player/animations/upslasheffect` / `downslasheffect` | `UpSlashEffect` / `DownSlashEffect` | 6 / 40 |
| `assets/player/animations/dash_effect` | `Dash Effect` | 8 / 25 |
| `assets/player/animations/land` | `Land` | 3 / 12 |
| `assets/player/animations/wall_slide` / `walljump` / `walljump_puff` | 墙面动作与烟尘 | 4/12、9/24、6/20 |
| `assets/player/animations/recoil` | `Recoil` | 8 / 24.2424 |
| `assets/player/animations/death` | `Death` | 18 / 10 |

### 辐光

`assets/boss/animations` 当前包含 27 个核心片段：`Sun Antic`、`Idle`、`Antic`、
`Cast`、`Recover`、`Tele Out`、`Tele In`、`Nail Antic/Fly/End`、
`Beam Antic/Beam/Beam End`、`Orb Appear/End`、地刺预警/升降、四组背景阴影、`Stun`、`Stun Rise`、`Death`。

运行时角色状态使用其中的待机、预备、施法、恢复、传送、阶段硬直和死亡片段；
光剑、光束、光球和地刺片段已直接用于攻击对象的预警、生效与消散状态。

## 其他已用资源

| 目标 | 本机源 | 用途 |
|---|---|---|
| `assets/stage/radiant_halo.png` | `level407` / `back_disc_50_percent` | 普通辐光背后的太阳轮 |
| `assets/effects/sword.png` | `sword` | 光剑雨 |
| `assets/stage/radiant_orb.png` | `Radiance Cln` / `radiance_orb_loop0000` | 追踪光球循环帧 |
| `assets/effects/particles/*` | `resources.assets` / `dream_particle`、`white_hit_particle`、`stun_impact_effect` | 梦境背景和骨钉命中反馈 |

### 音频

`assets/audio` 中的挑战音乐、传送、光剑发射、激光预警、环形光剑生成、尖叫和升天光束循环音效只读导出自本机 `sharedassets407.assets`；骨钉挥砍与玩家受伤来自 `resources.assets`，辐光受击来自 `sharedassets459.assets`。运行时由 `AudioManager` 通过 Windows MCI/PlaySound 播放。

### `level407` 场景和战斗资源

以下素材由普通辐光场景 `level407` 的对象引用与 tk2d 集合编号反查得到：

| 项目资源 | 原始对象 / 精灵 |
|---|---|
| `assets/stage/platform_wide.png` | `Radiant World Cln` / `dreamer_plat_wide0008` |
| `assets/stage/platform_small.png` | `Radiant World Cln` / `dreamer_plat_02_animated009` |
| `assets/stage/platform_thick.png` | `Radiant World Cln` / `Dreamer_plat_01_animated010` |
| `assets/stage/radiant_spike.png` | `Radiance Cln` / `attack_ground_spear006` |
| `assets/stage/radiant_beam.png` | `Radiance Cln` / `attack_light_beam004` |
| `assets/stage/radiant_halo.png` | `level407` / `back_disc_50_percent` |
| `assets/stage/cloud.png` | `wp_clouds_0002_1` |
| `assets/stage/arena_top.png`、`arena_left.png`、`arena_right.png` | `Dreamer_confrontation` 场景层 |

Boss 的五个 PlayMaker FSM（`Control`、`Teleport`、`Attack Choices`、
`Attack Commands`、`Phase Control`）已从 `level407` 转成结构化数据，用于校准血量阈值、
招式池、三轮眼光束间隔、光钉墙重复时刻、追踪球数量和传送动画时序。

Boss 渲染不允许逐动作手调宽高。`RadianceBoss.cpp` 对所有动画使用统一的
`RadianceSpriteScale`，宽高直接取本文件上方 `metadata.json` 的原始画布；这样待机、
施法、传送、硬直与死亡之间的身体大小、翅膀展开和特效边界保持原始比例。
动画导出器还会写出 `origin_pixels` 与 `bounds_world`；运行时根据原点校正每个
不同尺寸画布的位置。Boss 受击边界取自场景 `PolygonCollider2D #1471`，光轮的
位置、缩放与透明度取自 `Radiance/Halo` 子物体，而不是手工目测。

### 主角法术、剑技与机动特效

`assets/player/abilities` 来自本机 `resources.assets` 中的原版 tk2d 动画库
`23262`、`23263`、`22801` 和 `21298`，包括 `Ball Lv2`、`Scream2`、
`Quake 2 Blast/Mega/Pillar/Trail`、`Shade Quake` 等片段。

`assets/player/animations` 额外导出了 `NA Big Slash`、`NA Cyclone`、
`NA Dash Slash`、`Shadow Dash`、`Double Jump Wings 2`、`SD Charge Ground`、
`SD Dash` 和 `SD Trail`。重新导出可运行工作区中的
`parse_hero_spell_tk2d.py`、`bake_hero_spell_animations.py` 与
`bake_knight_animations.py`；不得用手绘图片替换这些战斗特效。
第一竞技场的随机坐标/最小传送距离以及第二竞技场的 10 个固定坐标均来自
`level407/Control`，不是按屏幕随机生成。

## 替换自己的素材

保持目录、文件名和帧数不变即可直接替换。运行时尺寸由 `Player.cpp`、
`RadianceBoss.cpp` 中的 `LoadSequence` 参数控制；透明 PNG 会由 EasyX/GDI
按 Alpha 通道绘制，并自动生成水平镜像供角色转向使用。

## 版权提醒

《Hollow Knight》角色、美术与音频归原权利方所有。这些导出内容只适合个人学习、
课程演示和非商业原型。请勿把带有原游戏素材的构建产物用于商业发布或独立分发。
准备公开项目时，请将 `assets` 替换为自制或已获授权的资源。
