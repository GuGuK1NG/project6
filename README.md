# project6

100ASK IMX6ULL 上的量产工具。先把显示模块做扎实，再往上叠 font / ui / page / business。

## 目录

| 目录 | 职责 | 允许依赖 |
|---|---|---|
| `display/` | 显示设备管理：注册、选择、初始化、退出、flush | `canvas.h` |
| `draw/` | 绘制原语：像素、区域、线条、位图，以及裁剪 | `canvas.h` |
| `app/` | 组合根：唯一同时认识所有实现的地方 | 所有层 |
| `unittest/` | 单元测试，x86 上跑，不需要真实硬件 | 所有层 |
| `include/` | 跨层数据契约（M5 起 font/input 的公共类型放这里） | 无 |

> `canvas.h` / `region.h` 现在还在 `display/include/`。等 M5 引入 `FontBitMap` 时连同它们一起移到顶层 `include/`，到时只改 Makefile 的一行 `-I`。

## 分层规则（每次提交前自查）

1. **只向下依赖**：`business → page → ui → {font, draw} `，`{font, draw, display} → canvas`。
2. **display 不认识 draw，draw 不认识 display**，两者由 `app/` 串起来。
3. **谁都不 include 上层**。`grep -r '#include' <层目录>` 能一眼看出有没有反向依赖。

## 构建

```bash
make            # x86 版 → build/app
make arm        # ARM 版 → build/arm/app（100ASK IMX6ULL）
make lib        # 只编库（display + draw），不含 app/main.c
make test       # 跑 unittest → build/unittest
make clean
```

交叉编译器不在 PATH 时：

```bash
make arm CROSS_CC=/home/ggk/Downloads/buildroot-2020.02.12/output/host/bin/arm-buildroot-linux-gnueabihf-gcc
```

本机 `gcc` 和交叉编译器都带 `-Wall -Wextra -Werror`，**警告即失败**，别用 `-w` 绕过。

## 进度

- [x] **M0** 工程基线：git、目录、Makefile（x86/ARM）、unittest 骨架
- [ ] **M1** 显示层收尾 + app 初始化序列
- [ ] **M2** mem 设备 + PPM 输出（VM 里出图）
- [ ] **M3** draw 原语（PutPixel/DrawRegion/DrawLine/Rect + 裁剪）
- [ ] **M4** 上板验证 1024×600 @16bpp
- [ ] **M5** font
- [ ] **M6** input
- [ ] **M7** ui
- [ ] **M8** page / business
- [ ] **M9** 打磨（valgrind、日志、文档）
