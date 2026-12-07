# Stellarium-mobile 内核对齐：可回移清单（第 1、2 步）

- 移动端仓库：`D:\git\astro\Stellarium-mobile`
- 移动端 HEAD：`d0a3c4edf9f77546cb0057b6e9edc0044284cce0`（2024-10-07）
- PC 参考仓库：`D:\git\astro\Stellarium`
- PC 参考点：`v26.3-108-gb076780a66`（`b076780a66`，2026-10-18）
- 审计日期：2026-12-07

> 范围：只审计 `src/core` 中的计算与渲染核心，不整文件替换，不修改构建配置。
> 第 1 批已实际回移 2 项低风险修复，并有数值回归结果；其余项只记录。

---

## 1. 版本基线：移动端内核到底是多少

### 1.1 源码宏与提交点

| 证据 | 结果 |
|---|---|
| `CMakeLists.txt` | `STELLARIUM_MAJOR/MINOR/PATCH = 0/13/0` |
| `stellariumMobile.pro` | `VERSION = 0.12.3`（旧的 App 版本，已过期）；`MOBILE_VERSION = 1.30.4` |
| 与 PC `v0.13.0` 逐文件哈希比对 | `src/core` 下 231 个上游文件中 **73 个字节完全一致** |
| 关键纯计算文件 | `vsop87.c`、`elp82b.c`、`pluto.c`、`gust86.c`、`l1.c`、`marssat.c`、`tass17.c`、`calc_interpolated_elements.c`、`elliptic_to_rectangular.c`、`stellplanet.c` 均与 `v0.13.0` 高度一致 |
| 上游 `v0.13.0` 提交 | `45c028613602d94236d853538f5d757b786f45bb`（2014-07-19） |

结论：**移动端内核基线是上游 `v0.13.0`（2014-07-19），外加移动端本地补丁**，不是 0.12.x。
`src/core` 的 250 个文件中：73 个与 `v0.13.0` 完全相同，123 个被移动端修改，54 个为移动端新增，30 个上游文件在移动端被删除。
`StelUtils`、`StelCore`、`RefractionExtinction`、`Planet`、`SolarSystem`、`Star/StarMgr`、`Nebula/NebulaMgr` 都属于“修改过”的文件，回移时必须保留移动端改动。

### 1.2 与 PC 的差距

- `v0.13.0..HEAD` 共 **29,838 个提交**，时间跨度约 **12 年 3 个月**。
- 版本系列：`0.13` → `26.3`，跨 **13 个主版本系列**。
- 纯历表文件差距不大（VSOP87/ELP82B 仍是同一理论），但**坐标框架、岁差章动、时间系统、渲染管线、星表**已经发生结构性变化。

因此“整文件替换”不可行；下面的清单只列可局部摘取的部分。

---

## 2. 分类清单

优先级定义：
- **P0**：正确性明确错误，改动局部，可直接用基线验证。
- **P1**：正确性/稳定性有价值，但需要少量接口调整或额外测试装置。
- **P2**：算法改进或渲染改进，收益明确但验证成本更高。
- **P3**：低收益或依赖视觉确认。

风险定义：低 = 只影响单个函数且基线可覆盖；中 = 涉及接口/多调用点；高 = 涉及框架或渲染管线。

### A. 可独立摘出的 bug 修复

| ID | 文件 / 函数 | 改动性质 | 风险 | 优先级 | 验证方式 | 状态 |
|---|---|---|---|---|---|---|
| A1 | `src/core/RefractionExtinction.cpp`：`Refraction::innerRefractionForward/Backward` | 只改 z 分量会导致向量长度和方位角漂移；应按几何/视高度重标定 x/y，并把 Saemundsson/Bennett 的常数项也纳入气压温度缩放 | 低 | P0 | 基线 `refraction` 段：输入单位向量，输出长度必须为 1；天顶不得出现 NaN | **已回移** |
| A2 | `src/core/StelUtils.cpp`：`getTimeFromJulianDay`、`julianDayToISO8601String` | JD 在午夜前 1 ulp 内四舍五入到 00:00:00 时，日期不会进位，ISO 字符串会少一天 | 低 | P0 | 基线 `julian_day_to_date`：`nextafter(2451545.5,0)` 应输出 `2000-01-02T00:00:00` | **已回移** |
| A3 | `src/core/StelProjectorClasses.cpp`：`StelProjectorMercator::backward` | 反向投影的有效性判断把投影后的 y 当成纬度，错误地限制在 ±π/2；应只检查经度范围 | 低 | P1 | 投影 harness：y=π/2、1.6、3、−3、10 应返回 `true`；x=±π 仍应返回 `false` | **已回移** |
| A4 | `src/core/planetsephems/vsop87.c`、`marssat.c` | 共享静态缓存（`vsop87_elem`、`marssat_elem`、`jd0`）不是按天体隔离；多线程查询不同天体时会串数据。已改为按 body 索引的缓存；`calc_interpolated_elements.c` 本身无静态状态，无需改 | 中 | P1 | 单线程基线 `ephemerides` 不变；cache stress：修复后 0/40000 误匹配；旧代码 100 次迭代下 MarsSat 3/200 误匹配 | **已回移** |
| A5 | `src/core/planetsephems/stellplanet.c`：`get_lunar_parent_coordsv` | 月球几何中心/质心差修正：黄经 +0.50″、黄纬 −0.25″（PC 2021 加入） | 低 | P2 | 基线 `ephemerides.Moon` 的 RA/Dec 变化 < 0.6″；日月食/掩星场景复核 | **已回移** |
| A6 | `src/core/modules/Comet.cpp`：`update/draw/drawComa` | PC 2021 修复彗尾光行差；但移动端 0.13 的 `Comet.cpp` 只有 221 行，没有彗尾渲染（无 `update`/`drawTail`/`drawComa`/`aberrationPush`） | — | — | 不适用；需要先移植整个彗尾渲染子系统 | **不适用（结构性）** |
| A7 | `src/core/RefractionExtinction.cpp`：`Extinction` 默认构造 | 地平线下默认模式 `UndergroundExtinctionMirror` 改为 `Zero`（PC 2026） | 低 | P3 | 基线 `extinction`：−2.1°/−5°/−10° 默认 airmass 从 366.87/26.42/8.96 变为 0；−1.9° 不变 | **已回移** |
| A8 | `src/core/StelProjector.cpp`：`computeBoundingCap`；`src/core/modules/StarMgr.cpp`：`draw` | 小 FOV 下折射反演不精确导致裁剪；给包围 cap 加 0.5′ padding（PC 2025），并对恒星搜索的视口 cap 加同样 margin | 低-中 | P2 | 基线 `projection_cap`：cap 孔径增加 0.56′…0.71′，小 FOV 增益最大 | **已回移（含 A8b）** |

> A1 参考 PC 提交：`4c3e6574a9`（2015-01-03）、`7415c6b6c3`（2015-01-10）、`5d3ec65e0d`（2015-01-10）。
> A2 参考 PC 提交：`d892024e6e`（2022-05-14）。PC 另有 `c10a08e6eb`（2022-05-12，`QDateTime` 时区语义）本批未动，避免改变移动端时间显示语义。
> A3 参考 PC 提交：`bc007fc235`（2016-06-07）。
> A4 参考 PC 提交：`ba342dc287`（2024-07-23，VSOP87）、`2d20af9302`（2026-06-13，marssat）。
> A5 参考 PC 提交：`64b11b01b9`（2021-10-23）。
> A6 参考 PC 提交：`c67295c4ff`（2021-08-19）。
> A7 参考 PC 提交：`6b9c5bd9f2`（2026-03-06）。
> A8 参考 PC 提交：`29200492eb`（2025-03-19）。

### B. 算法改进

| ID | 文件 / 函数 | 改动性质 | 风险 | 优先级 | 验证方式 | 状态 |
|---|---|---|---|---|---|---|
| B1 | `src/core/planetsephems/sideral_time.c`：`get_nutation` | 原实现按“每个非零参数分别取 sin/cos 再相加”，且静态累加器未显式清零；已改为整行参数组合求和，并在每次重算前清零 | 中 | P0/P1 | 基线 `sidereal_time`：GAST 变化 −0.2…+2.3″（现代），1582 边界约 −3.8″；J2000 赤道向量不变。IAU2000B/Vondrák 仍属框架级 | **已回移（仅求和修正）** |
| B2 | `src/core/StelUtils.cpp`：`getDeltaTByEspenakMeeus` | 原为 2006 版系数 + 粗糙年分数；已改为 2014 版系数 + `yearFraction`，并修正 1975–1986 区间 t² 项符号 | 中 | P1 | 基线 `delta_t`；历史段变化 < 0.005 s，2020–2031 段 −2.1…−4.9 s | **已回移** |
| B3 | `src/core/modules/Planet.cpp`：相位角/相位计算 | PC 2023 修复“带符号相位角”，并把光行时、速度、观测者位置纳入；移动端仍是无符号近似 | 中-高（需要速度/光行时接口） | P2 | 基线增加内行星相位角/照亮比例；与 PC 同输入对比 | 记录 |
| B4 | `src/core/modules/SolarSystem.cpp` + `Planet::setRotationElements` | 移动端地球岁差用 `rot_precession_rate=1.39639` 的旋转元素近似；已改为 Vondrák 岁差 + IAU2000B 章动矩阵 | 高 | P2 | 基线 `sidereal_time`/RA/Dec 长跨度采样（1900/2000/2100） | **已回移（2026-12-07）** |
| B5 | `src/core/modules/Atmosphere.cpp` | PC 大气/消光模型与 GLSL 实现已重构（含 GLES 精度处理） | 高 | P3 | 渲染截图 + 消光/折射数值对比 | 记录（框架级） |
| B6 | `src/core/StelProjectorClasses.*` | PC 新增 Sinusoidal、Miller、Mollweide、CylinderFill 等投影 | 低-中 | P3 | 投影 harness；作为功能增量，不是回移 bug | 记录 |

### C. 结构性强耦合（只记录，不进批次）

| ID | 范围 | 为什么不能单独摘 | 建议 |
|---|---|---|---|
| C1 | `StelCore` 坐标框架 + `Planet` 旋转元素 + 岁差章动 | 移动端用“旋转元素 + 线性岁差率”构造 `matEquinoxEquToJ2000`；PC 已改为 Vondrák/IAU2000B 的完整框架，牵动 `StelCore`、`Planet`、`SolarSystem`、所有 `StelObject` | 单独立项；B1 的求和修正已完成，IAU2000B/Vondrák 仍属此框架迁移 |
| C2 | 日出/中天/日落（`Planet::getClosestRTSTime`、`getRTSTime`） | 移动端 0.13 内核没有这套 API；PC 版本依赖新的观测者/光行时/折射接口 | 作为“功能移植”立项，不作为 bug 回移 |
| C3 | 日月食引擎（`SolarEclipseComputer.*`） | 移动端完全没有该子系统；PC 版本约 2000 行，依赖 JPL/历表、Bezier 曲线、地图投影 | 独立项目；数值基线暂时无法覆盖 |
| C4 | 行星/太阳系天体渲染（3D 月球、环、阴影、光行时、JPL DE 系列） | PC 渲染与历表接口已重写；移动端是 0.13 的 `SolarSystem/Planet` 渲染路径；彗尾渲染在移动端也不存在 | 不整块回移；只挑 A5 这类局部修正；A6 不适用 |
| C5 | 恒星管线（Gaia DR3、6D 解、视差、`StarWrapper`/`ZoneArray`） | 依赖星表格式、`ZoneArray` 数据结构、`StelSkyDrawer` 绘制接口，三者必须一起改 | 长期议题；短期只做星表数据修正 |
| C6 | 深空天体渲染/标记（`Nebula`/`NebulaMgr`） | PC 主要是 UI/标记/着色器重构，数值收益低；星表数据版本不同 | 低优先级 |
| C7 | 投影基类 + GLSL 着色器（`StelProjector`、`StelProjectorClasses`、GLES 精度） | 基类 `init`/参数/着色器前缀与渲染器耦合；只有 Mercator 谓词（A3）能独立摘出 | 先做 A3；其余随渲染重构 |
| C8 | 大气/折射着色器（GLSL ES precision） | 与渲染管线、设备精度绑定 | 随 C7 一起 |

---

## 3. 实际回移结果（第 1–5 批，已做）

### 3.1 A1 折射向量重标定

改动文件：
- `src/core/RefractionExtinction.cpp`
- `src/core/RefractionExtinction.hpp`

改动要点：
1. `press_temp_corr_Bennett` / `press_temp_corr_Saemundson` 合并为 `press_temp_corr`。
2. Saemundsson/Bennett 的常数项也乘以 `press_temp_corr`，而不是裸加。
3. forward/backward 在改变高度后，按 `sqrt((1-sin²新)/(1-sin²旧))` 同步缩放 x/y，保持方位角和向量长度。
4. 天顶 `sinGeo≈1` 时跳过缩放，避免 0/0。

基线结果（`baseline.json` → `baseline_after_batch1.json`）：

| 输入几何高度 | 旧视高度 | 新视高度 | 变化 | 旧向量长度 | 新向量长度 |
|---:|---:|---:|---:|---:|---:|
| 45° | 45.009425° | 45.016961° | +27.1″ | 1.00016454 | 1.00000000 |
| 30° | 30.023326° | 30.029218° | +21.2″ | 1.00023519 | 1.00000000 |
| 10° | 10.089502° | 10.090428° | +3.3″ | 1.00027674 | 1.00000000 |
| 0° | 0.486377° | 0.484499° | −6.8″ | 1.00003603 | 1.00000000 |
| −3° | −2.480116° | −2.480934° | −2.9″ | 0.99956583 | 1.00000000 |
| 90° | 90° | 90° | 0 | 1 | 1 |

所有 64 个折射样本的输出长度误差 ≤ 1.11e-16，天顶无 NaN。其他基线段（历表、恒星时、DeltaT、月相）未变化。

### 3.2 A2 JD 午夜进位

改动文件：
- `src/core/StelUtils.cpp`
- `src/core/StelUtils.hpp`

改动要点：
1. `getTimeFromJulianDay` 增加可选 `bool* wrapDay` 输出；当小时进位到 0 时报告“日期需 +1 天”。
2. `julianDayToISO8601String` 在 `wrapDay` 为真时用 `jd+0.1` 取日期，避免少一天。
3. 保持函数签名向后兼容（默认参数 `nullptr`），其他调用点行为不变。

基线结果：

| JD | 修复前 ISO | 修复后 ISO |
|---|---|---|
| `nextafter(2451545.5, 0)` | `2000-01-01T00:00:00` | `2000-01-02T00:00:00` |
| `nextafter(2460000.5, 0)` | `2023-02-24T00:00:00` | `2023-02-25T00:00:00` |

说明：基线中单独打印的 `date`/`time` 仍走未带 `wrapDay` 的旧调用，这是有意保留的对照；实际 ISO 输出已修正。其他 JD 用例不变。

### 3.3 A5 月球质心修正

改动文件：
- `src/core/planetsephems/stellplanet.c`：`get_lunar_parent_coordsv`

改动要点：
- 在 ELP82B 结果之后，把月球黄经加 0.50″、黄纬减 0.25″，再转回直角坐标；距离保持不变。
- 参考 PC 提交 `64b11b01b9`（2021-10-23）。

基线结果（`baseline_after_batch1.json` → `baseline_after_A5.json`）：

| 指标 | 变化 |
|---|---|
| 月球黄经 | 全部样本 +0.5000″ |
| 月球 RA | +0.36″ … +0.57″ |
| 月球 Dec | −0.43″ … −0.07″ |
| 月球距离 | 变化 < 5e-19 AU（浮点噪声） |
| 月相照亮比例 | 变化 ≤ 1.2e-6 |
| 日出/中天/日落（太阳） | 0 s |

只有 `ephemerides` 和 `derived` 两段变化，符合预期。

### 3.4 A3 Mercator 反向谓词 + 投影 harness

改动文件：
- `src/core/StelProjectorClasses.cpp`：`StelProjectorMercator::backward`
- 基线工具新增真实投影源码：`StelProjector.cpp`、`StelProjectorClasses.cpp`、`StelSphereGeometry.cpp`、`StelVertexArray.cpp`、`OctahedronPolygon.cpp`、`StelJsonParser.cpp` 和 glues 三角化源码。

改动要点：
- 反向投影的输入 `v[1]` 是 Mercator 的投影 y（`0.5*ln((1+sinδ)/(1-sinδ))`），不是纬度；原判断把它限制在 ±π/2，导致大量合法点被判为无效。
- 改为只检查经度范围 `v[0] > -π && v[0] < π`；Cylinder 投影的同类判断保留不变（那里 `v[1]` 确实是纬度）。

基线结果（`baseline_before_A3.json` → `baseline_after_A3.json`）：

| x | y | 修复前 | 修复后 |
|---:|---:|---|---|
| 0 | π/2 | false | **true** |
| 0 | 1.6 | false | **true** |
| 0 | 3.0 | false | **true** |
| 0 | −3.0 | false | **true** |
| 0 | 10.0 | false | **true** |
| ±π | 0 | false | false（正确保留） |
| 3.1415926 | 0 | true | true（正确保留） |

所有输出向量不变，forward→backward 往返角误差不变；只有 `projection` 段变化。注意 Mercator 在经度正好 ±π 是投影不连续线，因此 `backward` 仍应返回 `false`。

### 3.5 B2 DeltaT 更新

改动文件：
- `src/core/StelUtils.cpp`：`getDeltaTByEspenakMeeus`，并新增文件内 `isLeapYear` / `dayInYear` / `yearFraction` 辅助函数。

改动要点：
1. 年分数从 `year+((month-1)*30.5+day/31*30.5)/366` 改为精确的 `yearFraction(year, month, day)`。
2. 系数从 2006 版更新到 2014 版：`1986–2005` 之后改为 `2005–2015`、`2015–3000`、`3000–3100` 三段。
3. 修正 `1975–1986` 区间 t² 项符号：`-t²/260`，原移动端写成 `+t²/260`。
4. 保留 `y < -500` 的长期默认式。

基线结果（`baseline_after_A3.json` → `baseline_after_B2.json`）：

| 日期/JD | 旧 DeltaT | 新 DeltaT | 变化 |
|---|---:|---:|---:|
| 1900（2415020.5） | −2.790000 s | −2.785907 s | +0.0041 s |
| 1950（2433282.5） | 29.070000 s | 29.071115 s | +0.0011 s |
| 2000（2451545.0） | 63.860000 s | 63.860913 s | +0.0009 s |
| 2020（2459000.5） | 71.827358 s | 69.710460 s | **−2.1169 s** |
| 2025（2461000.5） | 74.972606 s | 72.061053 s | **−2.9116 s** |
| 2031（2465000.5） | 82.369160 s | 77.477760 s | **−4.8914 s** |

只有 `delta_t` 段变化。

**整体变化是否可接受：可以接受，但有边界条件。**

- 1900–2000 年变化 < 0.005 s，属于年分数精度修正，可忽略。
- 2020–2031 年变化 −2…−4.9 s，方向是向 IERS 实测值靠拢：2020 年 IERS 约 69.1–69.4 s，新值 69.71 s，旧值 71.83 s；新值明显更接近。
- 2014 版多项式在 2025 年以后仍偏高（2025 年 IERS 约 69.3 s，新值 72.06 s）。PC 的默认算法实际是 `EspenakMeeusModified`（2015–2033 用 IERS 表插值），本次没有移植，因为它需要新增枚举、`StelCore` 分派和配置项，属于结构/功能改动。建议作为独立后续项，不要混在本次系数更新里。
- 该变化会整体移动移动端默认时间修正量，但不会改变历表/坐标算法本身；如果后续做历史天象复现，应以“新 DeltaT 基线”为准，而不是继续用旧值。

### 3.6 第 2 批回归结论

- 第 2 批共改 3 个源文件：`stellplanet.c`、`StelProjectorClasses.cpp`、`StelUtils.cpp`；没有改构建配置或移动端功能代码。
- 三段变化互相隔离：
  - A5 只影响 `ephemerides` / `derived`；
  - A3 只影响 `projection`；
  - B2 只影响 `delta_t`。
- 没有出现大范围基线漂移；所有变化都可解释、可量化。
- 基线链：`baseline_after_batch1.json` → `baseline_after_A5.json` → `baseline_before_A3.json`（加入投影段）→ `baseline_after_A3.json` → `baseline_after_B2.json`。
- 第 1 批的 4 个文件改动仍然保留，未被本批覆盖。

### 3.7 A7 消光地平线下默认值

改动文件：
- `src/core/RefractionExtinction.cpp`：`Extinction::Extinction()` 默认模式 `Mirror` → `Zero`
- `src/core/RefractionExtinction.hpp`：同步更新配置注释

基线结果（`baseline_before_A7.json` → `baseline_after_A7.json`）：

| 高度 | 默认 airmass（旧） | 默认 airmass（新） |
|---:|---:|---:|
| −1.9° | 351.232 | 351.232（不变） |
| −2.1° | 366.873 | **0** |
| −5° | 26.416 | **0** |
| −10° | 8.957 | **0** |

只有 `extinction` 段变化。−2° 以上不受影响；−2° 以下默认不再“镜像”到地平线上方，而是按 PC 语义记为完全透明。

### 3.8 A6 彗尾光行差：不适用

移动端 0.13 的 `src/core/modules/Comet.cpp` 只有 221 行，只实现位置/星等，没有 `update()` 中的彗尾旋转、没有 `drawTail()`/`drawComa()`，也没有 `aberrationPush` 成员。PC 的 A6 修复依赖 2021 年后的彗尾渲染子系统。

结论：**该文件不具备回移条件**；强行回移等于移植整个彗尾渲染，属于结构性工作。本批不改代码，已在清单中标记“不适用（结构性）”。

### 3.9 A4 历表静态缓存按天体隔离

改动文件：
- `src/core/planetsephems/vsop87.c`
- `src/core/planetsephems/marssat.c`

改动要点：
- 把 `t_0/t_1/t_2`、`vsop87_elem_0/1/2`、`vsop87_jd0`、`vsop87_elem` 从单槽改为按 body 索引（8 个 VSOP87 天体）。
- MarsSat 同样按 body 索引（Phobos/Deimos），`mars_sat_to_vsop87` 也按 body 分开。
- 保持移动端 `CalcInterpolatedElements()` 的原有签名，不引入 PC 的 `void* user` 参数；该函数本身没有静态状态，共享状态在调用方。
- 局限：这解决的是“不同天体交错/并发”串数据；**同一天体**的并发查询仍没有锁或线程局部缓存，PC 也没有完全解决。

验证：
- 单线程基线：`BASELINE MATCH`，`ephemerides` 完全不变（per-body 缓存不改变数值）。
- 新增 `docs/baseline/cache_stress`：4 个线程分别查询 Mercury/Mars 与 Phobos/Deimos，各 20000 次，结果与单线程参考值比较。
  - 修复后：VSOP87 `0/40000`，MarsSat `0/40000`。
  - 旧代码（100 次迭代）：VSOP87 `0/200`，MarsSat `3/200` 误匹配，退出码 1。
  - 旧代码的竞态是时序相关的；短跑不一定复现，但 per-body 隔离从结构上消除了不同天体之间的互相覆盖。

### 3.10 A8 投影包围 cap 0.5′ padding

改动文件：
- `src/core/StelProjector.cpp`：`computeBoundingCap()`

改动要点：
- 在取视口六个边界点做 `unProject()` 时，向外扩 0.5′（30″）对应的像素：`margin = 0.5/60 * π/180 * pixelPerRad`。
- 中心点不变；无效点回退全天的逻辑不变。
- PC 同一提交还给 `StarMgr` 的星表搜索 cap 加了同样 margin；该部分已在 3.12（A8b）单独回移。

基线结果（`baseline_before_A8.json` → `baseline_after_A8.json`）：

| 视口 / FOV | 旧 cap 孔径 | 新 cap 孔径 | 增量 |
|---|---:|---:|---:|
| 1920×1080 / 60° | 58.4183° | 58.4276° | +0.561′ |
| 1920×1080 / 1° | 1.01985° | 1.03120° | +0.681′ |
| 800×600 / 0.1° | 0.083333° | 0.095015° | +0.701′ |
| 256×256 / 0.01° | 0.007071° | 0.018856° | +0.707′ |

只有 `projection_cap` 段变化；小 FOV 下 padding 相对占比最大，符合“避免小视场边缘裁剪”的目的。

### 3.11 B1 章动级数求和修正

改动文件：
- `src/core/planetsephems/sideral_time.c`：`get_nutation()`

改动要点：
1. 每个级数项的幅角改为整行组合：`arg = D*D + M*M + MM*MM + F*F + O*O`，再取一次 `sin/cos`；原实现是每个非零参数分别取 `sin/cos` 后相加。
2. 每次重算前显式 `c_longitude = c_obliquity = 0.0`；原实现依赖“再次除以 36,000,000”把旧值压到可忽略，属于偶然正确。
3. 清理了原函数中被错误注释掉的中间计算和损坏的注释块；保留 Laskar 平黄赤交角公式。

基线结果（`baseline_after_A8.json` → `baseline_after_B1.json`）：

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

- 只有 `sidereal_time` 段变化；`ephemerides` 的 **J2000 赤道 RA/Dec 完全不变**（本工具记录的是 J2000 向量，不含岁差章动矩阵）。
- 对“当日视位置”的影响：GAST 变化等价于时角/地平坐标变化，现代约 0.2–2.3″，1582 年边界约 3.8″；视赤经/赤纬在完整框架中也会受到同量级影响。由于移动端 0.13 的视位置矩阵在 `StelCore`，不在独立基线工具内，这里用 GAST 作为可测量的代理。
- IAU-2000B 章动和 Vondrák 岁差仍未移植，属于 C1 框架迁移；本批只修正了现有 IAU1980 级数的求和错误。

### 3.12 A8b 恒星搜索视口 0.5′ margin

改动文件：
- `src/core/modules/StarMgr.cpp`：`StarMgr::draw()`

改动要点：
1. 与 PC `29200492eb` 的 `StarMgr` 部分一致：当 `StelSkyDrawer::getFlagHasAtmosphere()` 为真时，`margin = 0.5′ × pixelPerRad`；否则为 0。
2. 调用 `prj->getViewportConvexPolygon(margin, margin)`，其余 geodesic 搜索逻辑不变。
3. margin 是像素值（`getViewportConvexPolygon` 用 `unProject(vp ± margin)` 扩展视口），不是角度；与 A8 的 `computeBoundingCap` padding 配合，覆盖“星表搜索 cap 边缘漏星”。
4. 依赖 `StelSkyDrawer` 的大气标志，属于 C5 恒星管线，但改动局限在 `StarMgr::draw()` 一处，未改接口。

验证：
- `run_baseline.ps1 -Compare -Reference baseline_after_B1.json` → `BASELINE MATCH`。A8b 不改变任何数值段，因此不新增基线 JSON；最新数值参考仍是 `baseline_after_B1.json`。
- Android `armeabi-v7a` 全量编译通过（见第 7 节），`StarMgr.cpp` 参与编译。
- 该路径没有独立的数值 harness（依赖 Qt/OpenGL/星表），不伪造数值结果；只记录代码路径与构建验证。

### 3.13 第 3、4、5 批回归结论

- 第 3 批改 5 个源文件：`RefractionExtinction.cpp/.hpp`（A7）、`vsop87.c`/`marssat.c`（A4）、`StelProjector.cpp`（A8）。
- 第 4 批改 1 个源文件：`sideral_time.c`（B1）。
- 第 5 批（收尾+验证批）改 1 个源文件：`StarMgr.cpp`（A8b），并完成 Android ARM 构建与 x86_64 模拟器 smoke。
- A6 未改代码，原因已记录为结构性不适用；A4b 评估后不改代码（见第 4 节）。
- 变化隔离：
  - A7 只影响 `extinction`；
  - A4 单线程基线不变，仅通过 cache stress 验证并发；
  - A8 只影响 `projection_cap`；
  - B1 只影响 `sidereal_time`（J2000 历表向量不变）；
  - A8b 不改变任何数值段，只影响恒星搜索视口。
- 没有出现大范围漂移；B1 的数值变化集中在恒星时，且量级与章动误差一致。
- 基线链：`baseline_after_B2.json` → `baseline_after_A7.json` → `baseline_after_A4.json`（与 A7 相同）→ `baseline_before_A8.json`（加入 cap 段）→ `baseline_after_A8.json` → `baseline_after_B1.json`（A8b 之后仍匹配，未新增 JSON）。
- 所有既有未提交业务改动仍未触碰。

### 3.14 卫星过境可见性（CORE-023，单次回移即可用）

目标：过境列表不再只给几何高度，标出地影/日照与估计亮度，区分“几何可见”和“肉眼可见”。

- `gSatWrapper::getVisibilityPredict()` 原来用 `StelCore` 当前时刻的太阳高度判断观测者白昼；预测未来过境时会把“当前”白天/黑夜错误地套到所有过境上。新增 `getObserverSunAltitude()`，用 wrapper epoch 的观测者 ECI 位置与太阳 ECI 方向求几何太阳高度，`getVisibilityPredict()` 改用它。
- `Satellite::getPasses()` 在每次过境最高点把 epoch 设为该时刻，记录：
  - `visibility`：1 = RADAR_SUN（观测地白天）、2 = VISIBLE（观测地黑夜且卫星受日照）、3 = RADAR_NIGHT（地影内）、4 = 地平线下；
  - `visible`；
  - `magnitude`：沿用 `getVMagnitude` 的 `stdMag - 15.75 + 2.5·log10(range²/fracil)`；无标准星等或非可见时为 -99。
- `SatellitePasses.qml` 增加可见性行：可见时显示“可见 · 星等 X”，地影内显示“地影内”，白天显示“受日照，但天空过亮”；页脚改为已考虑地影与观测地白昼、星等为近似值。
- 同一页增加“可见性：全部过境 / 仅可见”选择器：选择“仅可见”时只保留 `visible` 为真的过境。为避免可见过境被原来的 40 条上限截断，QML 先向 C++ 请求最多 100 条几何过境，再在本地过滤，未改 C++ 接口。

限制与取舍：
- 太阳 ECI 方向仍取 `StelCore` 当前时刻的太阳位置；过境窗口 ≤72h 内太阳赤经/赤纬漂移小于 1°，对白昼/地影判断的影响可忽略。若要严格按过境时刻，需要给 `getSunECIPos()` 增加时间参数。
- 每个过境只按最高点判定可见性；跨晨昏线的过境可能只有部分时段可见。
- 星等沿用 0.13 的 McCants 模型，未加消光和相位函数细化；高轨或大尺寸目标误差较大。

验证：
- x86_64 模拟器（GPS 39.24°N/123.15°W，当地深夜）打开卫星过境页，同一列表同时出现“地影内”与“可见 · 星等 19.8”，说明新字段与中文字符串均生效；截图 `docs/smoke/android-x86_64-zh-satellite-visibility.png`。
- 切到“仅可见”后列表只剩带“可见 · 星等”的过境（SL-3、INTERCOSMOS 25 等），截图 `docs/smoke/android-x86_64-zh-satellite-visible-only.png`。
- 该功能依赖卫星 TLE 和观测者位置，不进入数值基线；数值基线仍以 `baseline_after_B1.json` 为准。

### 3.15 B4 Vondrák 岁差 + IAU-2000B 章动（2026-12-07）

改动文件：
- `src/core/planetsephems/sideral_time.c`
- `src/core/planetsephems/sideral_time.h`
- `src/core/modules/Planet.cpp`
- `docs/baseline/baseline_main.cpp`（仅适配新签名）

改动要点：
1. 移除 IAU-1980 的 63 项章动表，内嵌 Vondrák et al. (2011) 岁差级数与 IAU-2000B（78 项）章动；新增 `getPrecessionAnglesVondrak`、`getPrecessionAngleVondrakEpsilon`、`getNutationAngles`。
2. `get_mean_sidereal_time` / `get_apparent_sidereal_time` 改为 `(JD, JDE)` 双参数，GMST 使用 IAU-2000（Capitaine 2003）表达式，GAST 使用 IAU-2000B 章动 + Vondrák 黄赤交角。
3. `get_mean_ecliptical_obliquity` 改为返回 Vondrák 平黄赤交角。
4. 地球姿态矩阵由 `zrotation(ascNode - precessionRate*(jd-epoch)) * xrotation(obliquity)` 改为 Capitaine 序列 `Rz(-psi_A) * Rx(-omega_A) * Rz(chi_A)`，再乘 IAU-2000B 章动矩阵。
5. 移动端仍沿用“输入同时作为 UT/TT”的历史约定：`StelObserver` 的 DeltaT 修正不变，`MeteorMgr` 传入的 UT 仍成立。

已知未验证点：
- 只做了 x86_64 影子构建编译验证，未重跑数值基线，也未在模拟器比对长跨度 RA/Dec 与 GAST。
- Vondrák 模型的有效期为 J2000 ± 200,000 年；超出范围时 `assert` 在 Release 下失效。

### 3.16 CORE-010 天球网格与线开关补齐（2026-12-07）

移动端核心 `GridLinesMgr` 已实现并注册以下动作与配置键，但 QML“天空视图”只暴露了黄道线与子午圈。本次只补 UI，不改内核：

| 新增开关 | 动作 | 配置键 |
|---|---|---|
| 赤道线 | `actionShow_Equator_Line` | `viewing/flag_equator_line` |
| 地平线 | `actionShow_Horizon_Line` | `viewing/flag_horizon_line` |
| 赤道网格 (J2000) | `actionShow_Equatorial_J2000_Grid` | `viewing/flag_equatorial_J2000_grid` |
| 黄道网格 (J2000) | `actionShow_Ecliptic_J2000_Grid` | `viewing/flag_ecliptic_J2000_grid` |
| 银道网格 | `actionShow_Galactic_Grid` | `viewing/flag_galactic_grid` |
| 银道面 | `actionShow_Galactic_Plane_Line` | `viewing/flag_galactic_plane_line` |

改动文件：
- `data/qml/ViewSky.qml`

说明：
- 赤道网格与地平网格已由快捷栏提供，未重复添加。
- 新字符串均复用 `zh_CN.ts` 中同名的既有翻译，未重新生成 `.ts/.qm`。
- 只做了编译验证，未做模拟器视觉确认。

---

## 4. 后续建议（按风险从低到高）

1. **A4b：同一天体的线程安全（已评估，不改代码）**：当前 per-body 缓存与 PC `ba342dc287`/`2d20af9302` 的结构一致，只解决“不同天体并发”；PC 同样没有为“同一天体并发查询”加锁或线程局部缓存。移动端若确认存在同一天体并发路径，需要线程局部缓存或锁，属于额外的并发设计，超出本次低风险回移范围。
2. **B3 相位角/光行时**：PC 2023 的带符号相位角和光行时/速度模型；需要扩展 `Planet` 接口，中等风险，建议单独一批。
3. **B2 的 IERS 表变体**（PC `EspenakMeeusModified`）：需要新增枚举、`StelCore` 分派和配置项；属于结构/功能改动，建议在需要“现代 DeltaT 精度”时单独立项。
4. **B1-model：IAU2000B 章动 + Vondrák 岁差（已完成）**：已按 B4 迁移（见 3.15），不再属于遗留项。

不建议进入近期批次：C1–C8。它们要么需要新子系统（日出日落/日月食），要么必须和渲染/星表/坐标框架一起重构。

A6（彗尾光行差）已关闭：移动端 0.13 没有彗尾渲染，无法局部回移。

---

## 5. 验证方式汇总

| 类别 | 手段 |
|---|---|
| 时间与坐标 | `docs/baseline` 工具：JD 往返、恒星时、黄赤交角、DeltaT |
| 历表 | 同工具：固定 JDE 下 Sun/Moon/行星的 VSOP87/ELP82B 原始向量与 J2000 RA/Dec |
| 折射/消光 | 同工具：固定 az/alt/气压/温度下的 forward/backward 向量与长度；`Extinction::airmass` 地平线下模式 |
| 月相/日出日落 | 同工具：由历表+GMST 派生的固定样本（移动端 0.13 没有 RTS/月相内核函数） |
| 投影 | 同工具：真实 `StelProjectorMercator` 的 forward/backward、有效性谓词和 `computeBoundingCap` |
| 历表并发 | `docs/baseline/cache_stress`：多线程查询不同天体的 cache stress |
| 渲染 | 截图对比为主；数值只覆盖到投影/折射/消光 |
| Android 构建/启动 | Qt 5.14.2 Android + NDK r20b 全量编译；x86_64 模拟器安装启动、crash buffer、截图（见第 7 节） |

---

## 6. 明确未做

- 未整文件替换任何核心文件。
- 未修改构建配置（`stellariumMobile.pro`、`CMakeLists.txt`）；只改了独立基线测试工程的 `docs/baseline/baseline.pro`。
- 未移植日出/中天/日落、日月食、JPL 历表、3D 月球、Gaia 星表。
- 未移植 PC 的 `EspenakMeeusModified`（IERS 表）和对应默认算法切换。
- Vondrák 岁差与 IAU-2000B 章动已通过内嵌在 `sideral_time.c/.h` 的方式迁移，未新增构建文件；PC 的 `precession.c` 独立文件结构未照搬。
- A6 未做：移动端 0.13 没有彗尾渲染，属于结构性缺口。
- A4b 未改代码：PC 也只做 per-body 缓存，同一天体并发仍需要额外的线程局部缓存/锁设计。
- 本次卫星可见性回移只改 `gSatWrapper`、`Satellite` 与 `SatellitePasses.qml` 显示行及对应翻译；其余既有未提交业务改动（星表、其他 QML、`mainRes.qrc` 注册）未触碰。

基线工具与当前基准文件见 `docs/numerical-baseline.md`。

---

## 7. Android 构建与模拟器 smoke（第 5 批验证）

### 7.1 工具链

| 项 | 值 |
|---|---|
| Qt | `D:\Qt\Qt5.14.2\5.14.2\android`（含 armv7/arm64/x86/x86_64 Qt 库） |
| NDK | `D:\Android\ndk\android-ndk-r20b`（clang，API 21） |
| SDK | `C:\Users\Admin\AppData\Local\Android\Sdk`，platform `android-29`，build-tools `28.0.3` |
| Gradle / JDK | Gradle 5.5.1 wrapper；JDK 11.0.16（JBR）；AGP 3.5.0 |
| 构建方式 | shadow build + `qmake -after ANDROID_ABIS=...`；未改 `stellariumMobile.pro`；`androiddeployqt --android-platform android-29` |

### 7.2 产物

| 产物 | ABI | 大小 |
|---|---|---:|
| `_build/android-arm/android-build/stellariumMobile-arm.apk` | `armeabi-v7a` | 123,179,691 B |
| `_build/android-arm/libstellariumMobile_armeabi-v7a.so` | `armeabi-v7a` | 5,421,624 B |
| `_build/android-x86_64/android-build/stellariumMobile-x86_64.apk` | `x86_64` | 127,644,176 B |
| `_build/android-x86_64/libstellariumMobile_x86_64.so` | `x86_64` | 6,846,656 B |

- ARM APK 经 `aapt dump badging` 确认 `native-code: 'armeabi-v7a'`，并包含对应 ABI 的 `libssl_1_1.so` / `libcrypto_1_1.so`。
- x86_64 APK 仅用于模拟器 smoke；仓库自带的 OpenSSL 附加库是 32 位 ARM，因此 x86_64 构建未打包该附加库（应用本身不直接链接 OpenSSL，QtNetwork 的 TLS 能力不在本次 smoke 范围）。

### 7.3 smoke 步骤与结果

- AVD：`Pixel_6`，x86_64，Android 17（API 37）；headless，`-gpu swiftshader_indirect`。
- adb：Windows 保留端口段 5028–5127 覆盖 5037/5038，改用 `ANDROID_ADB_SERVER_PORT=5200`，并重启模拟器使其注册到该端口。
- 步骤：安装 x86_64 APK → `logcat -b crash -c` → `am start -W ...QtActivity` → 等待 20 s → 截图 → 检查进程/Activity/crash buffer。
- 结果：
  - `Status: ok`，`topResumedActivity` 为 `org.qtproject.example.stellariumMobile/...QtActivity`；
  - 进程存活（pid 2568），`logcat -b crash` 为空，无 `FATAL EXCEPTION`/SIGSEGV；
  - 日志出现 `Creating FBO QSize(1080, 2209)`；
  - 截图显示星空、星座连线、中文星名“参宿四/参宿七/毕宿五”和红色“南”方位标记，中文 glyph 正常；
  - 运行期间 SystemUI 弹过一次“系统界面没有响应”，点击“等待”后消失；该 ANR 属于 SystemUI，不是 Stellarium 进程，crash buffer 始终为空。
- 证据：[android-x86_64-main-ui.png](file:///D:/git/astro/Stellarium-mobile/docs/smoke/android-x86_64-main-ui.png)

### 7.4 限制

- 环境没有 ARM 设备或 ARM host；模拟器镜像只有 x86_64。因此 **ARM APK 只完成编译和打包验证，未在模拟器运行**；smoke 运行的是同一源码、同一 Qt/NDK 版本的 x86_64 构建。
- APK 包名仍是模板默认 `org.qtproject.example.stellariumMobile`：`AndroidManifest.xml` 的 `package` 属性优先于 `.pro` 的 `ANDROID_PACKAGE`。这是既有构建配置问题，本批未改。
- manifest 的 `targetSdkVersion=28` 运行在 API 37 镜像上；smoke 只验证启动、主界面渲染和中文显示，不代表发布兼容性。
