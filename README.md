[![ShyIcons · 胆小图标](media/cover.jpg)](https://github.com/newbeefsama/ShyIcons/releases/download/v1.0.0/ShyIcons.mp4)

# ShyIcons · 胆小图标

**让打开软件，变得更难。**

一个住在 Windows 系统托盘里的小程序。鼠标划过桌面，快捷方式像波浪一样让开。再追得紧一点，它们就四散逃跑。

[下载 Windows x64 便携版](https://github.com/newbeefsama/ShyIcons/releases/download/v1.0.0/ShyIcons-Windows-x64.zip)　·　[下载 24 秒宣传片](https://github.com/newbeefsama/ShyIcons/releases/download/v1.0.0/ShyIcons.mp4)　·　[版本说明](https://github.com/newbeefsama/ShyIcons/releases/latest)

![鼠标穿过图标阵列，图标弯曲回弹，随后切换到逃跑模式](media/demo.webp)

*宣传片使用程序的运动算法和原创演示图标。实际运行时，你会看到自己的快捷方式和壁纸。*

## 三秒上手

1. 在桌面右键菜单的「查看」里，确认「显示桌面图标」已勾选，「自动排列图标」已关闭。
2. 解压下载包，运行 ShyIcons.exe。按 Win + D 回到桌面，划过一排快捷方式。
3. 想认真工作时，按住 **Shift** 再双击原来的快捷方式。

| 操作 | 效果 |
| --- | --- |
| 按住 Shift | 暂时显示真实桌面 |
| 右键托盘图标 → 全员大逃亡 | 在局部回弹和集体逃跑之间切换 |
| Ctrl + Alt + F8 | 暂停或继续 |
| Ctrl + Alt + F9 | 退出并恢复桌面 |
| 再次运行程序 | 退出已运行的实例 |

## 工作方式

程序从 Windows Shell 读取快捷方式的图像和位置，在独立透明窗口中绘制动画。运动时临时裁剪桌面图标层的对应区域，让动态壁纸透出来。真实文件和图标坐标保持原样。另一个轻量进程负责在主程序意外退出时撤销裁剪。

- 仅对主屏工作区内的 .lnk 和 .url 快捷方式生效。多显示器、第三方桌面管理器及不同 Windows 版本的表现可能有差异。
- 便携版未签名，无需安装，不添加开机启动项。若桌面显示异常，先退出程序，必要时在任务管理器中重新启动 Windows 资源管理器。

## 从源码构建

使用 Windows x64 和支持 C++17 的 MinGW-w64（测试环境为 w64devkit），把 g++ 加入 PATH 后运行 **build.cmd**。生成的 ShyIcons.exe 可单独运行。

[动画与配乐的生成方法](trailer/README.md)
