# Brick Snake V2 · Arcade Edition

面向 TrimUI Brick / NextUI 的贪吃蛇街机版。使用 C99 和 SDL2，附带原创像素图、音效及背景音乐。

## V2 内容

- 像素蛇头、蛇身，以及苹果、草莓、樱桃、橙子、香蕉、葡萄、西瓜、柠檬、水晶、金币共 10 种道具循环出现
- 吃食物粒子、升级粒子、碰撞闪光
- 开始、暂停、重开和结束菜单
- 按键、进食、升级、开始、碰撞音效
- 原创循环 chiptune 背景音乐
- 音效和音乐可分别关闭，设置及最高分保存在本地
- 棋盘使用 20×14 个正方形格子，玩法坐标与背景格一一对应。顶部窄栏实时显示分数、最高分、等级和长度
- 蛇身使用等宽连续圆角轮廓，沿长度排列小斑点，尾端为圆角
- 蛇头、蛇身和斑点在格子之间平滑移动，转弯时保留直角路径。碰撞与计分仍按格计算
- 连按方向键可缓存最多三次转向，在后续逻辑步依次执行，快速连转不丢输入
- 棋盘与顶栏提供 6 套低饱和深色配色，启动随机选一套，每吃 10 枚食物切换下一套，避免与蛇和道具撞色
- 蛇身与蛇头提供 6 套参考现实蛇类的配色（绿树蟒、玉米蛇、球蟒、蓝化树蟒、鼠蛇、玫瑰沙蟒），每次开始游戏随机一种，局内保持不变
- 渲染优先使用 SDL 垂直同步，软件渲染时以约 60 FPS 为目标限速。实际帧率取决于设备和驱动
- 撞墙或撞到身体后先播放闪光与粒子，特效结束后再显示 Game Over 菜单

## GitHub Actions 编译

1. 解压项目，将**项目内的文件和文件夹**上传到现有 BrickSnake 仓库根目录，覆盖同名文件。
2. 确认根目录包含 `Makefile`、`src`、`assets`、`pak`、`scripts` 和 `tests`。
3. 工作流位于 `.github/workflows/build-nextui.yml`。已有的同名工作流也可编译 V2。上传本项目的新工作流可增加桌面冒烟测试。
4. 提交后打开 **Actions → Build NextUI pak**，等待绿色勾。
5. 打开运行详情，在 **Artifacts** 下载 **BrickSnake-NextUI**。解压下载文件，再解压其中的 `BrickSnake-NextUI.zip`。
6. 将整个 `Brick Snake.pak` 文件夹复制到 SD 卡的 `Tools/tg5040/`。在 NextUI 的 Tools 中启动。

安装后的目录应包含：

```text
Tools/tg5040/Brick Snake.pak/
  launch.sh
  brick-snake
  assets/sounds/
    select.wav
    eat.wav
    level.wav
    crash.wav
    start.wav
    music.wav
```

声音文件必须随程序一起复制。像素图已嵌入程序。若无声，检查 `assets/sounds/` 是否存在，以及 NextUI 的音量设置。启动错误日志通常位于 NextUI 日志目录的 `Brick Snake.txt`。

## 操作

| 操作 | TrimUI Brick | 电脑 |
|---|---|---|
| 移动 / 菜单上下选择 | 方向键 | 方向键 / WASD |
| 确认 | A / START | 回车 / 空格 |
| 暂停 / 返回 | B / SELECT / MENU | P / Esc |
| 退出游戏 | 任意菜单选 EXIT，或标题菜单按 B | Q |

## 统一菜单（本合集 5 款游戏一致）

标题、暂停、结算与帮助界面使用同一套面板几何和固定槽位：第一项是主操作（START / RESUME / RETRY），随后是 SOUND ON/OFF、MUSIC ON/OFF，之后是游戏相关的次操作，**最后一项固定为 EXIT**，可直接退出游戏回到 NextUI。方向键上下移动光标，A / START 确认，B / SELECT / MENU 返回；在标题菜单按 B 也会退出。菜单面板、行位置、标签、底部提示与按键映射由 `src/brick_menu.h` 统一定义；菜单不再画顶部横线，底部 `A SELECT  B BACK` 在页脚区居中，距上方横线的间距与距面板底部的间距相同。

每个食物计 10 分，每吃三枚提升速度，最高 15 级。撞墙或身体后结束。暂停菜单可以重开或返回标题。

初始逻辑移动间隔为 130 毫秒，随等级缩短至最低 60 毫秒。画面在逻辑位置之间插值，暂停时保留当前显示进度。碰撞与计分仍按格计算。

## 素材与修改

`assets/sprites/` 包含 12 张 16×16 PNG 参考图（蛇头、蛇身及 10 种道具）。图像来自 `scripts/generate-assets.cjs` 中的原创绘制代码，生成的像素数据写入 `src/sprites.h` 并编入程序。修改生成脚本后运行 `node scripts/generate-assets.cjs` 可重新生成。

`assets/sounds/` 包含 22050 Hz、单声道、16 位 PCM WAV。可直接替换 WAV 文件后重新打包。生成脚本也包含音符、音色和节奏定义。

项目中的像素图和音乐由本项目生成脚本创作，无需下载第三方素材。

## 电脑开发

安装 C 编译器、Make、SDL2 开发库、pkg-config 和 Node.js 后，在项目根目录运行。

```sh
make test
make test-assets
make desktop
./build/brick-snake
```

双击 `preview.html` 可以试玩独立的浏览器预览。请保持 `assets` 文件夹在旁边。浏览器可能需要先点击确认按钮才允许播放声音。

本地交叉编译可运行 `powershell -ExecutionPolicy Bypass -File .\scripts\build-nextui.ps1`，需要 Docker Desktop。脚本使用 [NextUI tg5040 工具链](https://github.com/LoveRetro/tg5040-toolchain)。

## 验证

GitHub 工作流会运行规则测试、素材检查和 SDL2 桌面冒烟测试，再编译 tg5040 包。掌机上的画面、按键及音频仍需实机验证。
