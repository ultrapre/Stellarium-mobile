# Stellarium-mobile 数值回归基线说明

- 目的：在不动功能代码的前提下，给 0.13.x 内核建立一组**固定输入 → 固定输出**的数值快照。
  后续每次回移都用同一工具重跑并逐字段比较，先证明“改了什么”，再决定是否接受。
- 位置：`docs/baseline/`
- 工具类型：独立 Qt Console 工程，**不参与移动端 App 构建**，不改 `stellariumMobile.pro` / `CMakeLists.txt`。

---

## 1. 基线对象与版本

| 项 | 值 |
|---|---|
| 移动端内核 | 上游 `v0.13.0`（2014-07-19，`45c0286`）+ 移动端本地补丁 |
| 移动端 HEAD | `d0a3c4edf9f77546cb0057b6e9edc0044284cce0`（2024-10-07） |
| 移动端 App 版本 | `MOBILE_VERSION = 1.30.4` |
| PC 参考点 | `v26.3-108-gb076780a66`（`b076780a66`，2026-10-18） |
| 编译器 | Qt 5.14.2 + MinGW 7.3.0 32-bit |
| Qt 路径 | `D:\Qt\Qt5.14.2\5.14.2\mingw73_32` |
| 工具链路径 | `D:\Qt\Qt5.14.2\Tools\mingw730_32` |

版本判定依据和与 PC 的差距见 `docs/backport-audit.md` 第 1 节。

---

## 2. 文件清单

| 文件 | 作用 |
|---|---|
| `docs/baseline/baseline.pro` | 独立 qmake 工程；直接编译移动端真实源码（含投影/几何） |
| `docs/baseline/baseline_main.cpp` | 固定输入与 JSON 输出逻辑（含投影 harness） |
| `docs/baseline/projection_stubs.cpp` | 仅供测试工程的 `StelTranslator` 最小桩 |
| `docs/baseline/run_baseline.ps1` | 一键构建、运行、比较 |
| `docs/baseline/baseline.json` | **回移前**的冻结基准（12 个 JD 用例，无投影段） |
| `docs/baseline/baseline_after_batch1.json` | 第 1 批（A1/A2）之后的基准（14 个 JD 用例，无投影段） |
| `docs/baseline/baseline_after_A5.json` | 第 2 批 A5（月球质心修正）之后的基准 |
| `docs/baseline/baseline_before_A3.json` | 加入投影 harness、但 **A3 尚未修复** 的基准 |
| `docs/baseline/baseline_after_A3.json` | A3（Mercator 谓词）修复后的基准 |
| `docs/baseline/baseline_after_B2.json` | 第 2 批最终基准（A5+A3+B2） |
| `docs/baseline/baseline_before_A7.json` | 第 3 批 A7 之前的基准（已含 extinction 段） |
| `docs/baseline/baseline_after_A7.json` | A7（消光默认值）之后的基准 |
| `docs/baseline/baseline_after_A4.json` | A4（历表 per-body 缓存）之后的基准（单线程与 A7 相同） |
| `docs/baseline/baseline_before_A8.json` | 第 3 批 A8 之前的基准（已含 projection_cap 段） |
| `docs/baseline/baseline_after_A8.json` | A8（投影 cap padding）之后的基准 |
| `docs/baseline/baseline_after_B1.json` | 第 4 批 B1（章动求和修正）之后的基准，**当前最新参考** |
| `docs/baseline/baseline_current.json` | 最近一次运行输出（每次覆盖） |
| `docs/baseline/cache_stress/` | 历表缓存并发压力测试（独立 qmake 工程） |

### 2.1 工具直接编译的真实源码

- `src/core/StelUtils.cpp`（JD、DeltaT、坐标/球面转换）
- `src/core/VecMath.cpp`
- `src/core/RefractionExtinction.cpp`
- 投影/球面几何：
  `StelProjector.cpp`、`StelProjectorClasses.cpp`、`StelSphereGeometry.cpp`、
  `StelVertexArray.cpp`、`OctahedronPolygon.cpp`、`StelJsonParser.cpp`
- `src/core/external/glues_stel/source` 下的三角化源码（`glues_error.c` + `libtess/*.c`）
- `src/core/planetsephems/*.c`：
  `vsop87.c`、`elp82b.c`、`pluto.c`、`calc_interpolated_elements.c`、
  `elliptic_to_rectangular.c`、`gust86.c`、`l1.c`、`marssat.c`、`tass17.c`、
  `stellplanet.c`、`sideral_time.c`

> 注意：这里编译的是移动端工作树里的文件，不是拷贝。回移后重跑即可覆盖到被改动的函数。
> 第 3–5 批改动后，`baseline_after_B1.json` 与旧基准的 `refraction`、`julian_day_to_date`、`ephemerides`、`extinction`、`projection`、`projection_cap`、`delta_t`、`sidereal_time`、`derived` 段存在预期差异，详见第 5 节。
> 第 5 批的 A8b（`StarMgr` 视口 margin）不进入该工具；最新数值参考仍是 `baseline_after_B1.json`。

---

## 3. 构建与运行

在仓库根目录执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File docs\baseline\run_baseline.ps1
```

该命令会：
1. 调用 `qmake` 生成 `docs/baseline/build/`；
2. 用 `mingw32-make` 构建 `core_baseline.exe`；
3. 运行并写出 `docs/baseline/baseline_current.json`（UTF-8 无 BOM）。

比较当前结果与某个基准：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File docs\baseline\run_baseline.ps1 -Compare -Reference baseline_after_B1.json
```

- 完全一致：输出 `BASELINE MATCH`。
- 有差异：逐行打印差异并返回退出码 2。
- 建议在回移前后各跑一次，并保留 `baseline_current.json` 作为证据。

已验证：连续两次运行输出逐字节一致（确定性）。

### 3.1 历表缓存并发压力测试（A4）

`docs/baseline/cache_stress` 是独立 qmake 工程，用 4 个线程分别查询 Mercury/Mars 与 Phobos/Deimos，并把每次结果与单线程参考值比较。构建与运行：

```powershell
$env:Path='D:\Qt\Qt5.14.2\Tools\mingw730_32\bin;D:\Qt\Qt5.14.2\5.14.2\mingw73_32\bin;'+$env:Path
cd docs\baseline\cache_stress
mkdir build; cd build
qmake ..; mingw32-make -j2
.\release\cache_stress.exe
```

- 默认每线程 20000 次；可用 `$env:STRESS_ITERATIONS` 调整。
- 修复后应输出 `VSOP87 mismatches: 0 / N`、`MarsSat mismatches: 0 / N`，退出码 0。
- 该测试不是常规数值基线的一部分；它用于验证 A4 的缓存隔离。

---

## 4. 固定输入与输出段

输出是一个 JSON 对象，顶层键如下：

| 段 | 输入 | 内容 |
|---|---|---|
| `julian_dates` | 7 组 UTC 日期时间 | `getJDFromDate` 的 JD |
| `julian_day_to_date` | 14 个 JD（含午夜边界、儒略历边界、`nextafter` 边界） | 日期、时间、`julianDayToISO8601String` |
| `delta_t` | 1900/1950/2000/2020/2025/2030 附近的 JD | `getDeltaTByEspenakMeeus` 秒数 |
| `sidereal_time` | 同 14 个 JD | GMST、GAST、平黄赤交角（度） |
| `ephemerides` | 5 个 JDE；Sun/Moon/9 大行星/Pluto | 日心 VSOP87 向量、地心 J2000 赤道向量、RA/Dec、距离 |
| `refraction` | 8 组 az/alt × 2 气压 × 2 温度 | forward 向量/长度/视高度、backward 向量/长度/视高度 |
| `extinction` | 8 个高度；默认/Zero/Max/Mirror 四种模式 | `Extinction::airmass` 的表观光程/几何光程 |
| `projection.mercator_forward` | 8 个单位方向向量 | forward 输出、有效性、forward→backward 往返角误差 |
| `projection.mercator_backward_validity` | 10 组 (x,y) | `StelProjectorMercator::backward` 的有效性标志与输出向量 |
| `projection_cap` | 4 组视口/FOV | `computeBoundingCap()` 的 cap `d`、孔径角、法向量 |
| `derived.rise_transit_set` | 北京 2026-06-21、2026-12-21 | 由历表+GMST 扫描派生的日出/中天/日落/最大高度 |
| `derived.moon_phase` | 4 个 JDE | 月球/太阳黄经、距角、照亮比例 |

### 4.1 关键输入

- 历表输入是 **JDE（TT）**，不是 UTC；工具不负责 UTC→TT 转换。
- 天体历表使用 VSOP87 日心黄道坐标；地心向量 = 天体日心 − 地球日心（月球直接用 ELP82B 地心向量）。
- VSOP87 → J2000 赤道使用与 `StelCore::matJ2000ToVsop87` 相同的常数（`xrotation(-23.4392803055555555556°) * zrotation(0.0000275°)` 的转置）。
- 折射输入是单位方向向量，az 从 0° 开始、alt 从 −5° 到 90°；气压 1013/850 mbar，温度 +10/−10 °C。
- 日出/日落是**派生指标**：按 10 分钟步长扫描 24 小时，找高度过零点；不是移动端内核函数。

### 4.2 代表性结果（回移前）

`JD 2451545.0`（2000-01-01 12:00 TT）：

| 对象 | RA | Dec | 距离 |
|---|---:|---:|---:|
| Sun | −78.711839° | −23.033309° | 0.983328 AU |
| Moon | −137.552693° | −10.900193° | 0.002690 AU |
| Mars | −29.471756° | −13.179137° | 1.849604 AU |
| Jupiter | 23.872256° | 8.596872° | 4.621126 AU |
| Pluto | −108.570816° | −11.396833° | 31.064415 AU |

- GMST = 280.46061837°，GAST = 280.45712671°，平黄赤交角 = 23.43929111°。
- 月球距角 0.995865 rad，照亮比例 0.228112。
- 北京 2026-06-21：中天 JD 2461212.673611，日落 JD 2461212.986111，次日日出 JD 2461213.368056，最大高度 73.506654°。
- DeltaT 样本：1900 −2.79 s，1950 29.07 s，2000 63.86 s，2025 74.97 s。

这些值用于判断“工具是否还在正常工作”，不是天文历表精度承诺。

---

## 5. 第 1–5 批修复带来的基线变化

### 5.1 折射（第 1 批 A1，预期变化）

- 所有正常样本的 forward/backward 向量长度从 `1 ± 2.8e-4` 恢复到 `1 ± 1.1e-16`。
- 视高度变化：45° 约 +27.1″，30° 约 +21.2″，10° 约 +3.3″，0° 约 −6.8″，−3° 约 −2.9″。
- 天顶输入不再产生 NaN。

### 5.2 JD 午夜进位（第 1 批 A2，预期变化）

- `nextafter(2451545.5, 0)`：`2000-01-01T00:00:00` → `2000-01-02T00:00:00`
- `nextafter(2460000.5, 0)`：`2023-02-24T00:00:00` → `2023-02-25T00:00:00`

### 5.3 月球质心修正（第 2 批 A5，预期变化）

- 月球黄经全部样本 +0.5000″；RA +0.36″…+0.57″，Dec −0.43″…−0.07″。
- 距离变化 < 5e-19 AU（浮点噪声）；照亮比例变化 ≤ 1.2e-6；太阳 RTS 不变。
- 只影响 `ephemerides` 和 `derived.moon_phase`。

### 5.4 Mercator 反向谓词（第 2 批 A3，预期变化）

- `y = π/2, 1.6, 3.0, −3.0, 10.0` 的有效性从 `false` 变为 `true`。
- `x = ±π` 仍为 `false`，`x = 3.1415926` 仍为 `true`。
- 所有输出向量和 forward→backward 往返角误差不变；只影响 `projection` 段。
- 注意：`mercator_forward` 中 `(0,0,1)` 的 `backward_ok` 仍为 `false`，因为 forward 输出的经度正好是 ±π（投影不连续线），这是正确行为。

### 5.5 DeltaT 2014 更新（第 2 批 B2，预期变化）

| 日期/JD | 旧值 | 新值 | 变化 |
|---|---:|---:|---:|
| 1900 | −2.790000 s | −2.785907 s | +0.0041 s |
| 1950 | 29.070000 s | 29.071115 s | +0.0011 s |
| 2000 | 63.860000 s | 63.860913 s | +0.0009 s |
| 2020 | 71.827358 s | 69.710460 s | −2.1169 s |
| 2025 | 74.972606 s | 72.061053 s | −2.9116 s |
| 2031 | 82.369160 s | 77.477760 s | −4.8914 s |

只影响 `delta_t` 段。历史段变化可忽略；现代段向 IERS 实测靠拢，但 2014 多项式在 2025 年后仍偏高。
PC 默认的 `EspenakMeeusModified`（IERS 表）没有移植，原因见 `docs/backport-audit.md` 第 3.5 节。

### 5.6 消光地平线下默认值（第 3 批 A7，预期变化）

- −1.9°：默认 airmass 351.232，不变。
- −2.1°：366.873 → **0**。
- −5°：26.416 → **0**。
- −10°：8.957 → **0**。
- 只影响 `extinction` 段。

### 5.7 历表 per-body 缓存（第 3 批 A4）

- 单线程基线完全不变：`baseline_after_A7.json` 与 `baseline_after_A4.json` 逐字段一致。
- 并发压力测试：修复后 0/40000；旧代码 100 次迭代下 MarsSat 3/200 误匹配，退出码 1。
- 该改动不改变任何数值，只改变不同天体并发查询时的隔离性。

### 5.8 投影包围 cap padding（第 3 批 A8，预期变化）

| 视口 / FOV | 旧孔径 | 新孔径 | 增量 |
|---|---:|---:|---:|
| 1920×1080 / 60° | 58.4183° | 58.4276° | +0.561′ |
| 1920×1080 / 1° | 1.01985° | 1.03120° | +0.681′ |
| 800×600 / 0.1° | 0.083333° | 0.095015° | +0.701′ |
| 256×256 / 0.01° | 0.007071° | 0.018856° | +0.707′ |

只影响 `projection_cap` 段；小 FOV 下增量相对占比最大。

### 5.9 章动求和修正（第 4 批 B1，预期变化）

| JD / 日期 | GAST 变化 |
|---|---:|
| 2451545.0 / 2000-01-01 | −0.204″ |
| 2451545.5 / 2000-01-02 | −0.404″ |
| 2440587.5 / 1970-01-01 | +1.207″ |
| 2460000.5 / 2023-02-25 | +0.795″ |
| 2460002.0 / 2023-02-26 | +2.280″ |
| 2415020.0 / 1900-01-01 | +1.861″ |
| 2299160.5 / 1582-10-04 | −3.835″ |
| 2299161.5 / 1582-10-15 | −3.410″ |

- 只影响 `sidereal_time` 段；`ephemerides` 的 J2000 赤道 RA/Dec 完全不变。
- 对当日视位置的影响等价于 GAST 变化：现代约 0.2–2.3″，1582 边界约 3.8″。
- IAU-2000B/Vondrák 模型升级未做，仍属 C1 框架迁移。

### 5.10 隔离性结论

- 第 1 批只改 `refraction` / `julian_day_to_date`。
- A5 只改 `ephemerides` / `derived`。
- A3 只改 `projection`。
- B2 只改 `delta_t`。
- A7 只改 `extinction`。
- A8 只改 `projection_cap`。
- B1 只改 `sidereal_time`。
- A4 单线程不变，仅在并发测试中体现。
- A8b（`StarMgr` 视口 margin）不在本工具的编译范围内，重跑仍为 `BASELINE MATCH`，不新增基准文件。
- 没有出现跨段污染；`derived.rise_transit_set` 始终不变（它只依赖太阳历表和 GMST）。

### 5.11 恒星搜索视口 margin（第 5 批 A8b，非数值）

- 改动：`src/core/modules/StarMgr.cpp` 的 `StarMgr::draw()` 在开启大气时，给 `getViewportConvexPolygon()` 传 0.5′ 对应的像素 margin。
- 该路径依赖 Qt/OpenGL/星表，未编译进 `docs/baseline`，因此没有数值输出；重跑 `run_baseline.ps1 -Compare -Reference baseline_after_B1.json` 为 `BASELINE MATCH`。
- 验证方式：Android `armeabi-v7a` 全量编译通过 + x86_64 模拟器启动/渲染 smoke，详见 `docs/backport-audit.md` 第 7 节。

---

## 6. 当前覆盖不到的部分（重要）

1. **投影**：已覆盖真实 `StelProjectorMercator::forward/backward`、有效性谓词和 `computeBoundingCap()`（通过测试子类设置视口）；尚未覆盖其它投影类型、完整 `StelProjector::init` 参数和 GLSL 着色器路径。
2. **日出/中天/日落**：移动端 0.13 内核没有 `Planet::getClosestRTSTime()` / `getRTSTime()`。
   工具里的 RTS 是“历表 + GMST + 高度过零”的派生结果，不是内核 API。
3. **日月食**：移动端没有 `SolarEclipseComputer` 子系统，无法建立内核级基线。
4. **月相**：工具用“月球/太阳黄经 + 距角”派生，不是调用 `Planet::getPhase()`；
   移动端的相位/照亮比例实现仍需后续单独加用例。
5. **渲染**：恒星颜色/星等/消光、深空天体绘制、大气着色器没有数值覆盖，只能截图对比。
6. **星表/帧**：星表数据、Gaia/视差、Vondrák 岁差框架不在当前基线段内。
7. **DeltaT IERS 表变体**：未覆盖 `EspenakMeeusModified`；当前只覆盖 `EspenakMeeus` 的 2014 多项式。
8. **章动模型**：B1 只覆盖现有 IAU1980 级数的正确求和；IAU-2000B 章动和 Vondrák 岁差没有基线覆盖。
9. **StarMgr 视口 margin**：A8b 已移植到 `StarMgr::draw()`，但该路径依赖 Qt/OpenGL/星表，没有数值基线；只能通过 Android 构建和模拟器 smoke 验证。

---

## 7. 维护规则

1. 每次回移先跑 `run_baseline.ps1`，保存 `baseline_current.json`。
2. 与最新接受基准（当前是 `baseline_after_B1.json`）逐段比较。
3. 只在确认差异是“预期修正”后，才把当前结果另存为新的 `baseline_after_batchN.json`；不要直接覆盖旧的基准，保留审计链。
4. 新增固定输入时，先补测试用例并生成“改动前”输出，再改功能代码，否则无法解释差异来源。
5. 不要把构建产物（`docs/baseline/build/`、`docs/baseline/cache_stress/build*`）当作交付物；需要时由脚本重新生成。
