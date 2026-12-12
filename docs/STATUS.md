# project6 项目状态（M9 开始前）

> 100ASK IMX6ULL 上的嵌入式 UI 项目，从显示模块一路做到页面管理。
> 这份文档是"上下文快照"：架构、接口、现状、已知问题、常用命令。

## 1. 里程碑

| 阶段 | 内容 | 状态 |
|---|---|---|
| M0 | 工程基线：CMake（host/arm preset）、unittest、git | ✅ |
| M1 | 显示初始化链路：注册→选设备→DeviceInit→GetCanvas→DrawInit | ✅ |
| M2 | `mem` 显示后端（内存画布 + PPM 导出） | ✅ |
| M3 | 绘制原语：PutPixel/DrawRegion/DrawLine/DrawRect + 裁剪 | ✅ |
| M4 | 上板验证（逐像素） | ✅ |
| M5 | 8×16 点阵字体 + DrawBitmap | ✅ |
| M5b | freetype 中文字体 + UTF-8 + 字体管理器 | ✅ |
| M6 | 触摸输入（evdev MT-B）+ 四角标定 | ✅ |
| M7 | UI：控件基类、文本、按钮、事件捕获 | ✅ |
| M8 | 页面管理：注册/切换/背景色/业务数据保留 | ✅ |
| M9 | 打磨：消闪、控制台光标、抗锯齿、测试补全 | 进行中 |

## 2. 分层架构

```
        app/main.c            组合根：初始化各子系统 + 主循环
            │
   ┌────────┴─────────┐
 page/               ui/          页面（背景/生命周期）  控件（文本/按钮/事件）
   │                  │
   └───────┬──────────┘
       font/ + draw/              字体（点阵/freetype）  绘制原语
            │
        canvas.h / region.h / bitmap.h   （公共数据契约，无依赖）
            │
        display/                   设备管理 + framebuffer/mem 后端
```

规则：**只向下依赖**；draw 不认识 font，font 不认识 draw，ui 认识两者；display 谁都不认识。

## 3. 目录与职责

| 路径 | 职责 |
|---|---|
| `display/` | 设备注册/选择、framebuffer 后端、mem 后端 |
| `draw/` | PutPixel、DrawRegion、DrawLine、DrawRect、DrawBitmap、裁剪 |
| `font/` | 字体管理器、8×16 点阵后端、freetype 后端、UTF-8 解码 |
| `input/` | 输入管理器、触摸屏（evdev MT-B） |
| `ui/` | 控件链表、命中测试、事件分发、文本/按钮控件 |
| `page/` | 页面管理器、主页、设置页、跨页业务状态 |
| `app/` | 唯一的组合根 |
| `unittest/` | 单元测试（双端运行） |
| `docs/` | 本文件 |

## 4. 关键接口

### display
```c
typedef struct DisplayManager {
    char *name;
    int (*DeviceInit)(void);
    int (*DeviceExit)(void);
    int (*GetCanvas)(Canvas *pCanvas);
    int (*FlushRegion)(const PRegion, const Canvas *);
    struct DisplayManager *next;
} DisplayManager;

void RegisterDisplayDevice(DisplayManager*);
int  SelectDefaultDisplayDevice(char *name);
DisplayManager *GetDefaultDisplayDevice(void);
void FrameBufferInit(void);   /* framebuffer 后端注册 */
void MemDisplayInit(void);    /* mem 后端注册 */
```

### draw
```c
void DrawInit(const Canvas *c);
int PutPixel(int x, int y, unsigned int color);
int DrawRegion(const Region *r, unsigned int color);
int DrawLine(int x1,int y1,int x2,int y2,unsigned int color);
int DrawRect(const Region *r, unsigned int color);
int DrawBitmap(const Bitmap *bm, int x, int y, unsigned int color);
```

### font
```c
void RegisterFont(FontOpr*);
int  SelectAndInitFont(const char *name, const char *file, int size);
int  GetFontBitMap(unsigned int code, FontBitMap *p);
int  GetStringWidth(const char *utf8);
void Ascii8x16Register(void);
void FreetypeRegister(void);
int  Utf8Decode(const char **ps, unsigned int *pCode);
```

### input
```c
void RegisterInputDevice(InputOpr*);
int  SelectDefaultInput(char *name);
int  GetInputEvent(InputEvent *ev, int timeoutMs);   /* 1=事件 0=超时 -1=错误 */
void TouchScreenInit(void);
int  TouchHandleRawEvent(const struct input_event*, InputEvent*);
void TouchResetState(void);
void TouchSetRange(int xres,int yres,int xmin,int xmax,int ymin,int ymax);
```

### ui
```c
void UiInit(void);
void UiAdd(UiControl *c);              /* 头插，后加的在上层 */
void UiDraw(void);
int  UiDispatchEvent(const InputEvent *ev);
UiControl *UiFindAt(int x,int y);
int  UiRegionContains(const Region *r,int x,int y);

int  UiTextInit(UiText*, const Region*, const char*, unsigned int color);
int  UiButtonInit(UiButton*, const Region*, const char*, void (*)(void*), void*);
int  UiDrawString(int x,int y,const char *utf8,unsigned int color);
int  UiStringWidth(const char *utf8);
```

### page
```c
typedef struct Page {
    char *name; unsigned int dwBgColor;
    void (*Enter)(void); void (*Exit)(void);
    struct Page *ptNext;
} Page;

void  PageSystemInit(int xres,int yres);
void  RegisterPage(Page*);
int   SelectPage(const char *name);
Page *GetCurrentPage(void);
void  PageDraw(void);

Page *GetMainPage(void);
Page *GetSettingsPage(void);

/* app_state.h */
extern int g_iAppRunning;
extern int g_iCount;
```

## 5. 当前行为（M8 结束时）

- 主页：标题、`计数: N`、`+1` 按钮、`设置` 按钮；
- 设置页：深蓝背景、说明文字、`返回` 按钮；
- 切页：`UiInit` → 旧页 Exit → 切当前 → 新页 Enter；
- `+1` 改 `g_iCount` 并刷新文本缓冲，切页后计数保留；
- 每次事件后：`PageDraw()`（清背景 + UiDraw）+ `FlushRegion`；
- 主循环没有退出按钮，只能 Ctrl+C / kill。

## 6. 硬件与环境

| 项 | 值 |
|---|---|
| 屏幕 | 1024×600，32bpp，XRGB8888（`rgba 8/16,8/8,8/0,0/0`），line_length 4096 |
| 触摸 | `goodix-ts`，`/dev/input/event1`，MT-B 协议 |
| 触摸标定 | 驱动声明 800×480，实际报 1024×600 像素坐标；实测四角 x 5..1018、y 16..591 |
| 板端字体 | `/usr/lib/fonts/msyh.ttc` |
| VM 字体 | `/usr/share/fonts/truetype/arphic/uming.ttc` |
| 交叉工具链 | buildroot 2020.02.12，sysroot 带 freetype |

## 7. 构建 / 测试 / 部署

```bash
# 本机（x86）
cmake --preset host && cmake --build --preset host
ctest --preset host

# 交叉 + 上板
cmake --build --preset arm
adb push build-arm/app /tmp/app
adb shell 'chmod +x /tmp/app; /tmp/app framebuffer'

# 板上跑单测
adb push build-arm/unittest /tmp/unittest
adb shell 'chmod +x /tmp/unittest; /tmp/unittest'

# 截屏（板子显存 -> PNG）
adb shell 'dd if=/dev/fb0 bs=4096 count=600 of=/tmp/fb.raw'
adb pull /tmp/fb.raw
# 用 python 按 BGRX 转 PPM，再 convert 成 PNG（ImageMagick 的 bgra: 会因 alpha=0 发白）
```

## 8. 已知问题（M9 待处理）

1. **闪烁**：每帧直接清可见显存再重画，能看见黑一下。方案：离屏画布 + FlushRegion 拷贝。
2. **控制台光标**：fbcon 每隔几百毫秒在左上区域画 8×2 光标，盖住 UI。方案：`KDSETMODE(KD_GRAPHICS)`。
3. **中文有锯齿**：freetype 灰度被阈值成 1bpp。方案：Bitmap 支持 8bpp + alpha 混合。
4. **UI/页面没有单元测试**：`test_ui.c`、`test_page.c` 未写。
5. **全屏重绘 27ms/帧**（板上实测，4 控件），可优化清屏为 memset。
6. 仓库里有 `out.ppm`、`b.txt` 等调试残留。

## 9. 设计决策记录

| 决策 | 原因 |
|---|---|
| 页面/控件用静态对象，不用 malloc | 固定 UI；避免堆碎片和泄漏；嵌入式常规做法 |
| `Enter` 每次重建控件并 `UiAdd` | 静态对象会被上次状态污染；重建最省心 |
| `UiInit` 在 `SelectPage` 里、`Exit` 之前 | 先断开链表，避免悬空指针 |
| `FontBitMap` 带 bearing | 中文字形大小不一，必须按位图定位 |
| 位图 1bpp + 阈值 | 先跑通中文；抗锯齿作为独立优化 |
| 每帧 `PageDraw` 清背景 | 解决残影；27ms 可接受，消闪留到 M9 |
| 触摸用实测标定值 | 驱动 `EVIOCGABS` 报的范围与实际上报不符 |
