# 宣传片制作

在 Windows 上从仓库根目录运行以下命令。需要 MinGW-w64、Python 3、Pillow、NumPy 和支持 libx264 的 FFmpeg，以及 Windows 的等线、Segoe UI 字体。

    g++ -std=c++17 -O2 -static trailer/trace.cpp -o trace.exe -lole32 -luuid -lshlwapi -lshell32 -lgdi32
    python trailer/make.py proof
    python trailer/make.py

trace.exe 给 src/physics.h 中的运动函数输入模拟鼠标坐标，输出 32 个虚拟快捷方式的轨迹。脚本负责绘制星空、玻璃外壳、表情和字幕，并合成立体声音乐。运行后会覆盖 media 下的封面和 MP4。生成动图预览可使用以下命令。

    ffmpeg -y -ss 5.2 -t 9 -i media/ShyIcons.mp4 -vf "fps=18,scale=800:-1:flags=lanczos" -loop 0 -quality 78 media/demo.webp
