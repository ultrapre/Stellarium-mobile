# Stellarium Mobile 翻译管线

## 运行时怎么加载

- `StelTranslator` 用 `QTranslator::load(<installDir>/translations/<domain>/<locale>.qm)`。
- Android 上 `<installDir>` 是 `assets:`，即最终读取
  `assets:/translations/stellarium/<locale>.qm`。
- `<locale>` 来自系统 UI 语言：`zh-Hans-*` → `zh_CN`，`zh-Hant-HK` → `zh_HK`，
  `zh-Hant-*` → `zh_TW`，其余把 `-` 换成 `_`（如 `en_US`）。
- 加载回退顺序：精确 locale → 基础语言（`zh_CN` → `zh`）→ `en`。
  因此必须使用规范文件名：`zh_CN.qm`、`zh_TW.qm`、`zh_HK.qm`、`en.qm`。
- QML 的 `qsTr()` 由 `CustomQTranslator` 转给同一个 `stellarium` 域，并且
  **忽略 QML context**。
- Qt 的 `QTranslator` 查不到空 context 的条目。本管线把合并结果统一写到
  `.ts` 的 `Stellarium` context；`StelTranslator::qtranslate()` 先试空 context，
  再回退到 `Stellarium`。不要改掉这个 context 名。

## 文件角色

| 路径 | 作用 | 是否打包 |
| --- | --- | --- |
| `mobileData/translations/stellarium/<locale>.qm` | 运行时实际加载 | 是 |
| `mobileData/translations/stellarium-skycultures/<locale>.qm` | 星座/恒星名 | 是 |
| `scripts/translations/po/<locale>.po` | 移动端翻译源（overlay，可手改，应提交） | 否 |
| `scripts/translations/po-skycultures/<locale>.po` | skycultures 增量 overlay | 否 |
| `scripts/translations/build/stellarium.ts` | lupdate 生成的模板 | 否 |
| `scripts/translations/build/<locale>.po/.ts` | 中间产物 | 否 |

桌面仓库的 `po/stellarium/<locale>.po` 是主翻译来源；overlay 里的条目优先，
用于保留移动端特有文案或手工修正。

## 运行

需要 Qt 5.14 的 `lupdate` / `lconvert` / `lrelease`（默认自动查找
`D:/Qt/Qt5.14.2/5.14.2/mingw73_32/bin`，也可用 `--qt-bin` 指定）。

首次导入现有历史翻译并生成全部 .qm：

```powershell
python scripts/translations/build_translations.py --bootstrap --prune
```

之后日常更新（源码增删字符串后）：

```powershell
python scripts/translations/build_translations.py
```

只重建某个语言：

```powershell
python scripts/translations/build_translations.py --languages zh_CN
```

只改 `po/` 里的翻译、不重跑 lupdate：

```powershell
python scripts/translations/build_translations.py --skip-lupdate
```

同时重建星座/恒星名（`stellarium-skycultures` 域）：

```powershell
python scripts/translations/build_translations.py --skip-lupdate --skycultures --prune
```

产物会直接写入 `mobileData/translations/stellarium/`，重新构建 APK 即生效。

## 新增语言

1. 在桌面仓库 `po/stellarium/<locale>.po` 提供翻译（如 `ja.po`）。
2. 运行：
   ```powershell
   python scripts/translations/build_translations.py --languages ja
   ```
3. 脚本会生成 `scripts/translations/po/ja.po` 和
   `mobileData/translations/stellarium/ja.qm`。把这两个文件提交即可。
4. 若该语言有旧的移动端 `ts/qm` 需要继承，加 `--bootstrap` 再跑一次。

系统语言匹配不到时会回退到 `en`（源码即英文），不会显示空白。

## 已清理的死文件

这些文件以前不会被加载（加载器只认 `<locale>.qm`）：

- `zh_CN-.qm` / `zh_CN-.ts`（文件名多了一个 `-`）
- `zh-CN.qm` / `zh-CN.ts`（用了 `-`，且大多是 unfinished）
- `zh.qm`（基础语言名，运行时不会解析到；内容已并入 `zh_CN.po`）
- `stellarium.ts`（模板，不应打包）
- 仓库根目录的 `stellarium.qm`

`--prune` 会把它们移到 `scripts/translations/build/_attic/`，不会直接删除。

## skycultures（星座/恒星名）

该域没有 C++/QML 源码，来源是桌面仓库
`po/stellarium-skycultures/<locale>.po`，加上旧的移动端 qm。产物同样固定
`Stellarium` context，因此运行时能命中。

```powershell
python scripts/translations/build_translations.py --skip-lupdate --skycultures --prune
```

桌面 po 没有、只存在于旧 qm 的条目（例如 `Fomalhaut` 的星名）会写入
`scripts/translations/po-skycultures/<locale>.po` 增量 overlay；后续运行只读
overlay + 桌面 po，不再依赖旧 qm。`zh.qm` 是无效的基础语言名，`--prune`
会把它移到 `_attic/`。
