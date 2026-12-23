# Brick Snake

面向 TrimUI Brick / NextUI 的原创贪吃蛇项目。C99 + SDL2，游戏逻辑独立于图形层。附带可直接用浏览器打开的预览版。

## 立即试玩

双击 `preview.html`。方向键或 WASD 移动，空格暂停或继续，R 重开。浏览器版单独用 JavaScript 实现，最高分保存在浏览器本地。

## 编译电脑版本

在安装了 C 编译器、Make、pkg-config 和 SDL2 开发库的 Linux / macOS 环境中运行：

```sh
make test
make desktop
./build/brick-snake
```

Windows 可使用配置好 SDL2、pkg-config 和编译器的 MSYS2 环境。也可以直接使用浏览器预览。

## 编译 NextUI 版本

### 使用 GitHub Actions

将项目目录中的全部文件上传到 GitHub 仓库根目录，保留隐藏的 `.github/workflows/build-nextui.yml`。进入仓库的 Actions，选择 **Build NextUI pak**，点击 **Run workflow**。每次 push 或提交 PR 也会自动构建。

构建成功后，打开该次运行页面，在 Artifacts 下载 **BrickSnake-NextUI**。解压下载文件，再解压其中的 `BrickSnake-NextUI.zip`，得到 `Brick Snake.pak`。复制到 SD 卡的 `Tools/tg5040/`。

工作流使用 NextUI 的 `ghcr.io/loveretro/tg5040-toolchain:latest` 镜像。若 Actions 未启用，先在仓库 Settings → Actions → General 中启用允许的工作流。

### 在本地构建

需要 Git、Docker Desktop（Linux 容器模式）、网络连接和足够的磁盘空间。Windows PowerShell 在项目目录运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build-nextui.ps1
```

脚本会下载 [NextUI tg5040 工具链镜像](https://github.com/LoveRetro/tg5040-toolchain)并交叉编译。输出目录为 `build/Brick Snake.pak`。

也可在工具链容器内运行 `make handheld`。脚本依赖工具链 SDK 内的 SDL2 头文件及库。若提示缺少 SDL2，请检查 SDK 的 include 和 lib 路径，并按实际位置调整 Makefile。

## 安装到掌机

1. 关闭掌机后取出 SD 卡，连接电脑。
2. 将整个 `build/Brick Snake.pak` 文件夹复制到 SD 卡的 `Tools/tg5040/`。
3. 安全弹出 SD 卡，开机，在 NextUI 的 Tools 中启动 Brick Snake。

文件夹内应包含 `launch.sh` 和 `brick-snake`。若启动失败，检查 NextUI 的日志目录中是否有 `Brick Snake.txt`。保持启动脚本为 LF 换行。

## 操作

| 操作 | 掌机 | 电脑 |
|---|---|---|
| 移动 | 方向键 | 方向键 / WASD |
| 暂停、继续 | MENU / START | P / 空格 / 回车 |
| 游戏结束后重开 | START / MENU | R / 空格 |
| 退出 | SELECT | Esc / Q |

每吃一枚食物获得 10 分。每吃三枚食物速度提升，达到上限后保持速度。撞墙或撞到身体结束游戏。最高分写入 `SNAKE_SAVE_DIR` 指定目录，掌机启动脚本优先使用 NextUI 的 `USERDATA_PATH`。

## 文件

- `src/game.c`、`src/game.h` 游戏规则
- `src/main.c` SDL2 显示、输入和记录
- `tests/game_test.c` 规则测试
- `pak/launch.sh` NextUI 启动脚本
- `scripts/build-nextui.ps1` Windows 交叉编译入口
- `preview.html` 独立浏览器预览

NextUI 工具包格式参考 [官方文档](https://github.com/LoveRetro/NextUI/blob/main/PAKS.md)。掌机按键和显示效果需要在实机上验证。独立 SDL2 工具不会自动获得 NextUI 模拟器的即时存档功能。
