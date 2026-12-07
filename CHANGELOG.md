# 更新日志

## 1.30.5 (2026-12-07)

内核对齐（移动端 0.13 → PC v26.3-108-gb076780a66）与中文化检查点。

### 内核回移

基线参考：`docs/baseline/baseline_after_B1.json`；回移清单与逐批结论见
`docs/backport-audit.md`，数值基线链见 `docs/numerical-baseline.md`。

- 批次 1：A1 折射后同步重标定 x/y，保持方位角与单位长度；A2 JD 午夜进位时
  正确输出 ISO 日期。基线段 `refraction`、`julian_day_to_date`。
- 批次 2：A5 月球质心修正（黄经 +0.50″、黄纬 −0.25″）；A3 Mercator 反向投影
  按投影 y 判断有效性；B2 DeltaT 改用 2014 系数并修正 1975–1986 的 t² 符号。
  基线段 `ephemerides`/`derived`、`projection`、`delta_t`。
- 批次 3：A7 地平线下消光默认改为 `Zero`；A4 VSOP87/MarsSat 插值缓存按天体
  隔离（cache stress 0/40000 误匹配）；A8 投影包围 cap 增加 0.5′ padding。
  基线段 `extinction`、`projection_cap`。
- 批次 4：B1 章动级数按整行幅角求和，并在重算前清零累加器。基线段
  `sidereal_time`（现代 −0.2…+2.3″，1582 边界约 −3.8″）。
- 批次 5：A8b 恒星搜索视口增加同样的 0.5′ margin（非数值段）。

### 翻译

- 新增翻译管线 `scripts/translations/`（lupdate → lconvert → lrelease），
  `scripts/translations/po/*.po` 作为移动端翻译源。
- 新功能界面文案进入管线：流星雨、卫星过境、高度-时间图、天文计算，以及
  角度测量、目镜/CCD、Telrad、观测列表、彗星下载等新设置页。
- 重建 `mobileData/translations/stellarium/zh_CN|zh_TW|zh_HK.qm`；zh_CN 覆盖
  当前源码模板全部字符串。清理运行时不会加载的旧文件名（`zh.qm`、
  `zh-CN.*`、`zh_CN-.*`、仓库根目录 `stellarium.qm`）。
- x86_64 模拟器验证四个新界面均为中文（截图见 `docs/smoke/`）。

### Android

- 应用包名改为 `org.ultrapre.stellariummobile`。
- 版本号：`MOBILE_VERSION` 1.30.5；manifest `versionName` 23.3 /
  `versionCode` 24。
- 重新编译 `armeabi-v7a` APK。

### 已知限制

- IAU-2000B 章动与 Vondrák 岁差仍未移植（属框架级 C1，暂不处理）。
- 彗尾光行差（A6）在移动端 0.13 无对应渲染子系统，确认不可局部回移。
