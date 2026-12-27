# 《准时下班》拍摄台

这是一套独立的拍摄工具。用户下载的常驻程序不包含录屏逻辑。

`live.cpp` 创建名为 `ShyIcons-Live-Stage` 的 Windows 原生窗口。它读取系统壁纸、系统指针和 `desk` 目录里的真实快捷方式，调用 `src/layer.cpp` 的缓存、贴图和运动代码，以及 `bandits` 下的日常活动、抓捕、阻力和渲染代码。图标排列和指针输入由脚本给出，以保护日常桌面的隐私。指针在演示窗口内绘制，拍摄工具不移动真实鼠标。

`record.py` 用 FFmpeg 的 gdigrab 从指定窗口录制，不捕获整个显示器。`test_menu.cpp` 只捕获当前测试进程创建的两种原生托盘菜单。`cut.py` 负责镜头裁切、字幕和公司通知，`titleframe.py` 制作发行封面。

## 复现画面

在本目录运行。需要 Windows 11、MinGW-w64、Python 3、Pillow、NumPy 和支持 gdigrab、h264_nvenc 的 FFmpeg。没有 NVIDIA 编码器时可将两个 Python 文件中的编码选项改为 libx264。不同系统的内置图标、字体、壁纸和录屏帧时序会有差异。

```powershell
g++ -DUNICODE -std=c++17 -O3 -static live.cpp -o live.exe -lole32 -luuid -lshlwapi -lshell32 -lgdi32 -lgdiplus -ldwmapi -lwinmm -lmsimg32 -lcomctl32
g++ -std=c++17 -O2 -municode -mwindows -static test_menu.cpp -o test_menu.exe -lgdi32 -lgdiplus -lole32 -luuid -lshell32
Start-Process .\test_menu.exe -WindowStyle Hidden -Wait
python record.py ffmpeg 60.8 take1
python cut.py ffmpeg check
python cut.py ffmpeg render
python titleframe.py ffmpeg
```

输出的 `cut.mp4` 是无声画面。发行版另有后期旁白和配乐。请保留生成的 `desk` 文件夹在本地，勿上传其中带有本机跟踪数据的快捷方式。
