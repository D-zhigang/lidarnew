# 速腾驱动 1.5.18 独立编译包

来自用户提供的 Desktop.rar / rslidar_sdk_emx_fairy_20260330/rs_driver/src/rs_driver。替代旧 1.5.5 驱动；保留镭神驱动及原 mlc_* C ABI。
新增可选型号 RSEMX、RSFAIRY、RSEM4、RSAIRY。新增型号真实数据尚未验证。

## GitHub Actions
1. 使用原来的私有 multi-lidar-driver 仓库。先备份旧版本，确认公司允许将驱动上传到私有云端仓库。
2. 删除仓库内原 drivers/native 目录（不要删除 .git），复制本包 drivers/native 和 .github/workflows/build-native-drivers.yml 至仓库相同位置。避免覆盖混合旧版本文件。
3. GitHub Desktop Commit + Push。Actions -> Build lightweight lidar driver libraries -> Run workflow -> main。
4. 下载三个 artifacts，按 dist 内 drivers/ 子目录将对应 DLL/SO 复制到标定工具的 drivers/ 对应平台目录。关闭工具后替换，保留旧库备份。
5. 如需要新增型号，下方另附的网页适配包需覆盖 v2.0.1 的 drivers/__init__.py 和 web/app.js。先备份。重启工具并刷新网页。

## 改动说明
- 新驱动头文件替代旧版本，保留原厂许可证。
- 移除 EMX 已被 #if 0 禁用的项目队列依赖声明及 EMX/FAIRY 中项目专用计时日志；不修改原点云坐标计算公式。
- 增加 array 头文件、IMU 空回调（仅点云模式）和基本包长检查，新增四种型号映射。
- 仍由 Python 接收 UDP，原生库解析；不启用 PCAP、PCL、ROS、Qt。
- 当前 Linux x86_64 环境构建成功，13 种速腾型号的创建/销毁接口烟测通过；未测试真实 UDP 报文、Windows/ARM64 编译和 Ubuntu 20.04 ABI。
- GitHub 工作流在 Ubuntu 20.04 容器构建两个 Linux 架构；Windows 使用 MSVC。以实际 Actions 日志为准。

## Windows 构建修订版
- MLC_RAW_PACKET_ONLY 仅编译原始报文输入，UDP 仍由 Python 接收，禁用未使用的 SDK 自带 Socket 输入。
- Windows 提前定义 NOMINMAX、WIN32_LEAN_AND_MEAN、_USE_MATH_DEFINES；EMX 使用 std::isnan。
- Windows Actions 配置、编译、安装和 ctypes 导出检查分开执行，失败立即停止。
- 原截图仅显示安装失败，无法确定实际第一条 MSVC 错误；此修订针对源码中发现的潜在兼容问题。Windows 仍须通过 Actions 验证。

## 全型号注册修订
新增 RS48、RSP48、RSP80、RSP128、RSM3、RSE1、RSM1_JUMBO、RSMX，共 21 种速腾型号映射。Jumbo 单独允许大 UDP 报文，普通型号仍限制 1500 字节。原 mlc_* ABI 不变。Windows 工作流新增 21 型号初始化烟测。真实点云及 Jumbo 报文未验证。
