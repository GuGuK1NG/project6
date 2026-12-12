# imx6ull-ui-framework

面向 **100ASK IMX6ULL（Cortex-A7）+ 7 寸 1024×600 触摸屏** 的嵌入式 Linux UI 框架。

不使用 Qt / LVGL，从显示设备抽象一路做到页面管理，全部用自己的 C11 代码实现：
framebuffer 双缓冲、绘制原语、FreeType 中文渲染、MT-B 触摸输入、控件树与页面切换。
x86 与 ARM 双端可编译，绘制/字体/输入三层可在 PC 上跑单元测试。

![主页](docs/main-page.png)

## 特性

| 模块 | 内容 |
|---|---|
| **显示** | 插件式设备注册（`DisplayManager` 链表）；`framebuffer` / `mem` 两套后端；离屏画布 + 整帧提交，绘制过程不上屏 |
| **绘制** | `PutPixel` / `DrawRegion` / Bresenham `DrawLine` / `DrawRect` / 1bpp `DrawBitmap`，统一 Region 裁剪 |
| **字体** | 8×16 点阵 + FreeType 双后端，运行时切换；UTF-8 解码；中文按 `bearingX/bearingY` 定位，兼容矢量与内嵌点阵字形 |
| **输入** | evdev 多点触摸（MT-B 协议），按下 / 移动 / 抬起三段式；按实测值标定坐标 |
| **UI** | 链表控件树、可见性与命中测试、事件捕获（按下就锁定控件，移动中滑出则取消） |
| **页面** | 注册 / 按名切换 / 背景色 / `Enter`-`Exit` 生命周期，跨页业务状态保留 |

## 分层

```
            app/main.c              组合根：唯一同时认识所有实现的地方
                │
      ┌─────────┴──────────┐
   page/                  ui/       页面（背景、生命周期）  控件（文本、按钮、事件）
      │                    │
      └─────────┬──────────┘
          font/  +  draw/           字体（点阵/freetype）   绘制原语
                │
    canvas.h / region.h / bitmap.h  公共数据契约，无任何依赖
                │
            display/                设备管理 + framebuffer / mem 后端
```

规则只有一条：**只向下依赖**。

- `draw` 不认识 `font`，`font` 不认识 `draw`，`ui` 同时认识两者；
- `display` 谁都不认识（连 `draw` 也不认识）；
- 两者由 `app/` 串起来，`DrawInit(&canvas)` 是唯一的交汇点。

这样做的直接好处：把 `framebuffer` 从"直接写显存"改成"离屏双缓冲"，上层**一行代码都没改**——调用方只依赖 `GetCanvas` / `FlushRegion` 两个接口。

## 目录

| 路径 | 职责 |
|---|---|
| `display/` | 设备注册/选择、framebuffer 后端、mem 后端（内存画布 + PPM 导出） |
| `draw/` | 绘制原语与裁剪 |
| `font/` | 字体管理器、8×16 点阵、FreeType 后端、UTF-8 解码 |
| `input/` | 输入管理器、触摸屏驱动解析 |
| `ui/` | 控件链表、事件分发、文本与按钮控件 |
| `page/` | 页面管理器、主页、设置页、跨页状态 |
| `app/` | 组合根与主循环 |
| `unittest/` | 单元测试，x86 上跑，不需要硬件 |
| `include/` | 跨层公共类型（`Canvas` / `Region` / `Bitmap` / `FontBitMap` / `InputEvent`） |
| `docs/` | 项目状态快照 [STATUS.md](docs/STATUS.md) |

## 构建

两套配置固定绑在两个目录上，**用 preset，不要手敲 `-B`**：

| preset | 目录 | 编译器 | 产物 | 能跑吗 |
|---|---|---|---|---|
| `host` | `build/` | 系统 `cc` | x86-64 | ✅ 直接跑，含单元测试 |
| `arm` | `build-arm/` | buildroot 交叉 gcc | ARM EABI5 | ❌ 只能推到板子 |

```bash
# 本机：开发 + 测试
cmake --preset host
cmake --build --preset host
ctest --preset host

# 交叉编译
cmake --preset arm
cmake --build --preset arm
```

`cmake --preset` 只在**目录还不存在**或**换了工具链**时需要跑一次；平时改代码只跑 `--build`。

> **preset 不会清缓存。** CMake 把编译器记在 `build*/CMakeCache.txt` 里，换工具链必须先
> `rm -rf build` 再 `cmake --preset host`，否则会拿 ARM 的编译器去编 x86 目标，
> 表现为 `Exec format error`。想确认当前目录是什么架构：
>
> ```bash
> file build/app build-arm/app
> ```

> **`arm` preset 里的工具链路径是本机绝对的**：
> `$env{HOME}/Downloads/buildroot-2020.02.12/output/host/share/buildroot/toolchainfile.cmake`。
> 换机器要改 `CMakePresets.json`。

所有编译单元都带 `-Wall -Wextra -Werror`，**警告即失败**。

## 运行

```bash
# 本机：内存后端，不碰硬件，产物是 PPM
./build/app mem

# 板子
adb push build-arm/app /tmp/app
adb shell 'chmod +x /tmp/app; /tmp/app framebuffer'
```

`main` 的参数就是显示后端名：`framebuffer`（默认）或 `mem`。

## 测试

```bash
ctest --preset host        # 或者在板上直接跑 ./build-arm/unittest
```

当前 **595 个断言**，覆盖绘制原语、字体管理器、UTF-8 解码、触摸事件状态机。

字体分两个后端，`test_main` 会显式注册 `ascii8x16` 作为参照，所以 PC 上不装中文 TTF 也能跑。

## 进度

| 阶段 | 内容 | 状态 |
|---|---|---|
| M0 | 工程基线：CMake preset、unittest、git | ✅ |
| M1 | 显示初始化链路 | ✅ |
| M2 | `mem` 后端 + PPM 导出（PC 上出图） | ✅ |
| M3 | 绘制原语 + 裁剪 | ✅ |
| M4 | 上板逐像素验证 | ✅ |
| M5 | 8×16 点阵字体 + `DrawBitmap` | ✅ |
| M5b | FreeType 中文 + UTF-8 | ✅ |
| M6 | 触摸输入（MT-B）+ 四角标定 | ✅ |
| M7 | 控件、事件分发 | ✅ |
| M8 | 页面管理、主页、设置页 | ✅ |
| M9 | 打磨：双缓冲消闪 ✅ / 抗锯齿、测试补全、性能优化 ⬜ | 进行中 |

## 性能

板上实测（1024×600，32bpp，主页面 4 个控件）：

| 项目 | 耗时 |
|---|---|
| 整页绘制 `PageDraw` | ≈ 27 ms |
| 　其中全屏清屏 | ≈ 25 ms |
| 　其中控件绘制（文字 + 按钮） | ≈ 2 ms |
| 整帧提交 `FlushRegion`（2.4 MB memcpy） | ≈ 7 ms |
| **合计** | **≈ 34 ms/帧** |

瓶颈在清屏：`DrawRegion` 对每个像素调用一次 `PutPixel`，614,400 次，每次都重算地址并做一次 bpp 分支。
优化方向见 [docs/STATUS.md](docs/STATUS.md)。

## 硬件备忘

| 项 | 值 |
|---|---|
| 屏幕 | 1024×600，32bpp，XRGB8888，`line_length` 4096，`yres_virtual` 8192（mmap 32 MB） |
| 触摸 | `goodix-ts`，`/dev/input/event1`，MT-B |
| 触摸标定 | 驱动 `EVIOCGABS` 声明 800×480，实际上报却是 1024×600 像素坐标；实测四角 x ∈ [5, 1018]、y ∈ [16, 591] |
| 板端字体 | `/usr/lib/fonts/msyh.ttc` |
| 工具链 | buildroot 2020.02.12，sysroot 自带 freetype |

触摸这一条是踩过的坑：**不要相信 ioctl 报的范围**，要让驱动把值打出来，按实测的四角去换算。

## 已知问题

1. **中文有锯齿**：FreeType 输出的灰度被阈值化成 1bpp。需要 `Bitmap` 支持 8bpp + alpha 混合。
2. **`test_ui.c` / `test_page.c` 未写**：M7、M8 两层目前只有手工验证。
3. **清屏慢**：见上面性能表，全屏清屏占一帧的 70% 以上。
4. **控制台光标**：程序跑在活动 VT 上时，fbcon 会周期性重画光标盖住 UI。曾用 `KDSETMODE(KD_GRAPHICS)` 规避，后为保持控制台可用而回退。
5. **主循环没有退出入口**：只能 Ctrl+C 或 `kill`。

## 设计取舍

| 决策 | 原因 |
|---|---|
| 控件与页面用静态对象，不用 `malloc` | UI 结构固定；避免堆碎片和泄漏，嵌入式常规做法 |
| `Enter()` 每次重建控件并重新挂链 | 静态对象会被上次的状态污染（按下标记、文本缓冲），重建最省心 |
| `UiInit()` 放在 `SelectPage()` 里、旧页 `Exit()` 之前 | 先断开控件链表，避免 `Exit` 碰到悬空指针 |
| `FontBitMap` 带 bearing | 中文字形大小差异大，必须按位图左上角定位，不能按行高对齐 |
| 触摸用实测标定值而非 ioctl 范围 | 见"硬件备忘" |
| 双缓冲先做全屏提交，局部刷新后置 | 先保证正确（像素级与单缓冲一致），再谈性能 |

---

更详细的状态快照、接口清单和调试命令见 [docs/STATUS.md](docs/STATUS.md)。
