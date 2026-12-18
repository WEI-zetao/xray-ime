# 方块拼音 · xray-ime

基于 [Weasel](https://github.com/rime/weasel) 的 Windows 输入法源码修改版。上游说明见 [README.weasel.md](README.weasel.md)，许可见 [LICENSE.txt](LICENSE.txt)。

包含像素风候选窗、悬浮栏、音节分隔、焦点切换、独立设置中心和可选的本地代理。当前为开发快照，尚未编译或验证。

## 构建说明

参考 [INSTALL.md](INSTALL.md) 准备上游依赖。仓库未包含上游预编译的 EXE、DLL 和本地生成的构建环境，打包前需按上游版本补齐。使用 Visual Studio MSBuild 构建 weasel.sln，设置中心使用 .NET Framework WPF。

可选的 Xray 构建需要 Go 1.27 与本地模块缓存，传入 MSBuild 参数 `/p:BuildXray=true`。源码包来自 [Xray-core](https://github.com/XTLS/Xray-core)，其许可证随包保留。代理默认关闭，由设置中心单独启动，监听本机 HTTP 端口 10809，不自动配置系统代理。

个人词库、用户方案、节点、备份及日志不随源码发布。设置中心部分功能依赖本机 block_py 方案，未提供个人输入环境的完整复刻。
