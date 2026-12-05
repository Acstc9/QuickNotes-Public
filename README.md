# QuickNotes

在 Mac 上写一页笔记，让一台或多台 Windows 电脑通过 Tailscale 只读查看。所有获准设备看到同一页。支持中文、常用 LaTeX 公式和滚动阅读。

## 首次使用

1. 让 Mac 和 Windows 接入同一个 Tailscale 网络。记下各自的 Tailscale IPv4 地址。网络访问规则需允许指定 Windows 访问 Mac 的 TCP 47831 端口。不要将端口开放到公网。
2. 在 Mac 上解压完整项目，需要 Python 3.9 或更高版本。双击 `Mac/Start.command`，也可在项目目录运行 `python3 Mac/notes.py serve`。程序自动识别 Mac 地址，识别失败时手动填写。按提示输入允许读取的 Windows 地址，用空格或逗号分隔。保持终端运行。
3. 在每台 Windows 10/11 x64 电脑运行 [QuickNotes.exe](Windows/QuickNotes.exe)。首次填入同一个 Mac 地址，按 Enter 保存。程序未签名，无需安装。以后直接打开即可。需要改地址时先在托盘退出，按住 Shift 启动，或删除 `%LOCALAPPDATA%\QuickNotes-Public-Mac.txt` 后重启。

Windows 每两秒检查一次更新。左上角实心点表示连接正常，空心点表示断开，闪烁表示首次检查。Ctrl + Alt + N 显示或隐藏窗口，Ctrl + 滚轮缩放，Ctrl + 0 重置字号，Ctrl + C 复制整页。关闭窗口只收起到托盘，右键托盘选择 Exit 退出。

## 写入

直接编辑 `Mac/note.txt`，或让本地 AI 在项目目录运行以下命令。默认示例只在首次启动且没有笔记时创建。整页最多 1 MiB，使用 UTF-8。

```sh
python3 Mac/notes.py append <<'NOTE'
行内公式 $a^2+b^2=c^2$。
$$x=\frac{-b\pm\sqrt{b^2-4ac}}{2a}$$
NOTE
```

将 append 换成 set 会覆盖整页。客户端内置常用公式排版，复杂环境和自定义宏可能按源码显示。

## 添加或移除电脑

在 Mac 终端按 Ctrl+C 停止服务，在项目目录运行以下命令。重新填写仍然允许访问的全部 Windows 地址，再启动服务。留空会取消全部授权。设置保存在本地 `Mac/config.json`。

```sh
python3 Mac/notes.py configure
python3 Mac/notes.py serve
```

只允许名单上的来源地址读取，HTTP 传输依赖 Tailscale 隧道。获准电脑上的其他程序也可以读取笔记。移除地址只会阻止之后的同步。临时电脑用完后请退出客户端，删除该电脑上的 `%LOCALAPPDATA%\QuickNotes-Public-<Mac地址>-last.txt` 笔记缓存，必要时清理剪贴板。设备不再使用整个网络时，也请从 Tailscale 移除。不要分发自己的配置、笔记或缓存。

## 构建与检查

在 Mac 上使用 Clang 和 Python 3。构建目标为 Windows x64。

```sh
sh build/make.sh
python3 -m unittest discover -s Mac
clang build/test_math.c -o /tmp/quicknotes-math && /tmp/quicknotes-math
clang build/test_address.c -o /tmp/quicknotes-address && /tmp/quicknotes-address
```
