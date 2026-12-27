# 捣乱 Windows · ShyIcons 2.0

**六个人共用一台电脑。五个人都在认真工作。**

[![反人类科技有限公司出品 · 胆小图标与赛博强盗](media/cover-v2.jpg)](https://github.com/newbeefsama/ShyIcons/releases/download/v2.0.0/ShyIcons-2.0.mp4)

[下载 Windows x64 便携版](https://github.com/newbeefsama/ShyIcons/releases/download/v2.0.0/ShyIcons-2.0-Windows-x64.zip)　·　[下载 60 秒宣传片](https://github.com/newbeefsama/ShyIcons/releases/download/v2.0.0/ShyIcons-2.0.mp4)　·　[版本说明](https://github.com/newbeefsama/ShyIcons/releases/tag/v2.0.0)

**胆小图标** 会让快捷方式在鼠标靠近时弹开。切到「全员大逃亡」，它们就会像一群受惊的羊四散而逃。

**赛博强盗** 是五个住在图标附近的火柴人。它们会巡逻、串门、练习套索和轮流午休。发现目标后，五人同时上前套住鼠标。用力一甩，它们就会摔个跟头，各回各家。

## 开始使用

1. 解压后运行 `ShyIcons.exe`，按 **Win + D** 查看主屏桌面。旧版用户请先退出原程序。
2. 右键任务栏通知区域的红头巾图标，**单独勾选「胆小图标」或「赛博强盗」，也可以全开或全关**。找不到托盘图标时，再次运行程序也能打开菜单。
3. 初次使用默认只开启赛博强盗。默认档会让鼠标在套索收紧时短暂减速。想保持正常指针速度，可在「鼠标阻力」中选择「只看动画」。
4. 需要打开图标时，先按住 **Shift** 再双击。要停用全部效果，可双击托盘图标。

| 操作 | 效果 |
| --- | --- |
| 图标动作 | 局部回弹、全员大逃亡 |
| 鼠标阻力 | 只看动画、轻轻拽住、明显阻力（默认）、拔河 |
| 每轮休息 | 从全员撤回算起，至少休息 6、12（默认）或 24 秒 |
| Shift | 暂时让路，恢复原桌面 |
| Ctrl + Alt + F8 | 全部暂停或继续 |
| Ctrl + Alt + F9 | 退出并恢复桌面 |
| Esc | 在桌面退出本次运行 |
| 登录 Windows 时自动运行 | 可选。勾选后在个人启动文件夹创建快捷方式，取消勾选即可移除 |

快捷键如被其他程序占用，请使用托盘菜单。选项保存在 `%LOCALAPPDATA%\CyberBandits\settings.ini`。退出程序会保留登录自启选择，移动程序或彻底停用前请先取消该选项。

## 鼠标与桌面

- 套索全部收紧后，程序才会在主屏前台桌面上减少部分鼠标位移。静止不回拉，保留单像素微调。快速甩动、持续移动、按下鼠标键或切到其他窗口都能解除阻力，每次最多 2.4 秒。程序不改系统鼠标速度，不安装输入钩子。
- 休息结束后，移动鼠标会引来下一轮。指针一直不动时，它们会额外等待约 24 秒，体力不足时也会多休息一会儿。
- 图标功能只对工作区内的 `.lnk` 和 `.url` 快捷方式生效。透明图层保留壁纸，图标层只在动画期间临时裁剪。真实文件、快捷方式坐标都保持原样。
- 开启胆小图标时，同一个程序会启动动画工作进程和恢复守护进程。鼠标停留约 3.4 秒，图标会回到原位。图标移动期间点击原位置可能落空，请按住 Shift 或暂停后操作。
- 此版本面向 Windows x64 主屏桌面。第三方桌面管理器、多屏和不同版本的资源管理器可能影响显示。便携版未经代码签名。

## 构建和验证

Windows x64 使用 MinGW-w64，确保 `g++` 和 `windres` 在 PATH 中。退出运行中的实例后执行 `build.cmd`，生成单文件 `ShyIcons.exe`。

```powershell
.\build.cmd
g++ -std=c++17 -O2 tests/encounter_test.cpp -o encounter_test.exe
.\encounter_test.exe
g++ -std=c++17 -O2 tests/colony_test.cpp -o colony_test.exe
.\colony_test.exe
(Start-Process .\ShyIcons.exe -ArgumentList /shy-test -WindowStyle Hidden -Wait -PassThru).ExitCode
```

这三项分别验证阻力与间隔、长期模拟，以及图标运动和贴图归位。前两项使用合成时间和坐标，第三项使用离屏测试网格，均不接管真实鼠标。

程序也支持 `/icons-on`、`/icons-off`、`/bandits-on`、`/bandits-off` 和 `/quit`。

## 拍摄说明

本片录制于 Windows 原生演示窗口，使用本项目的运动、绘制和抓捕代码。35 个演示快捷方式与脚本化指针用于复现动作，菜单来自真实 Windows 弹出菜单。镜头做了裁切、放大和剪辑，未录入个人桌面文件。旁白和配乐由 AI 生成。

[实机演示与剪辑源码](trailer/live/)　·　[初代胆小图标](https://github.com/newbeefsama/ShyIcons/releases/tag/v1.0.0)
