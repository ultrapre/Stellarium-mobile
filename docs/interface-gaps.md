# 阶段一「量 + 改」剩余接口缺口

> 仅列出尚未补齐、会影响 PC 代码直接回移的接口。已对齐项（坐标历表、位置速度、时间岁差、Delta-T、恒星时、消光/视差基础 API、Vec3 运算、InfoStringGroup 数值）不在此表。

| # | 缺口 | 具体缺失（移动端现状） | 影响面 | 为什么留到后面 |
|---|------|------------------------|--------|----------------|
| 2 | StelPropertyMgr 属性系统 | 移动端没有 `StelPropertyMgr.hpp/.cpp`，`StelApp` 未持有并初始化 PropertyMgr，QML 无 `StelProperty`/属性浏览类型 | PC 模块大量用 `StelPropertyMgr::registerProperty()` 暴露设置、动作和只读数据；属性浏览器、远程控制、脚本、QML 双向绑定都依赖它；不补则这些模块回移时要逐处改成手写 getter/setter | 从零建基础设施：需要 StelApp 生命周期接入、QObject 属性反射、QML 类型注册、模块迁移四步，且会牵动已本地化的 123 个核心文件；作为独立项后续做（CORE-001B） |
| 3 | StelModuleMgr 模块注册 | 已有 `StelModuleMgr`，但缺 `GETSTELMODULE_SILENT`、`isPluginLoaded()`、`getStandardSupportLinksInfo()`、`extensionsAdded(QObjectList)` 信号、`getModule(...) const`；`GETSTELMODULE` 仍用 C 风格转换而非 `qobject_cast` | 直接照搬 PC 模块/插件代码时会因宏和信号缺失编译失败；`extensionsAdded` 是 PC 模块初始化顺序的约定，插件与扩展加载依赖它 | 移动端当前关闭脚本与插件子系统，`extensionsAdded` 需要连同 StelApp/StelModule 初始化顺序一起改；改动小但属于模块生命周期基础设施，单独做避免打断当前功能回移 |
