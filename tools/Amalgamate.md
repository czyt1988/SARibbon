# amalgamate（把工程整合为单文件）

amalgamate 工具可以把一个工程的所有 `.cpp` 合并为一个超大的 `.cpp`，把所有 `.h` 合并为一个头文件，这样整个工程只有 1 个 `.h` 和 1 个 `.cpp`，直接引入工程即可使用，对于无需编译为库的场景非常方便。

SARibbon 借助 [https://github.com/vinniefalco/Amalgamate.git](https://github.com/vinniefalco/Amalgamate.git) 实现工程文件的合并。

3.0 的源码分为 `src/core/` 与 `src/widgets/` 两个模块，合并产物也对应两对（共 4 个文件）：

| 产物 | 内容 | 适用场景 |
|------|------|----------|
| `src/SARibbonCore.h/.cpp` | 仅 core 模块 | 不使用 widgets 的工程 |
| `src/SARibbonWidgets.h/.cpp` | core + widgets | 绝大多数应用（推荐只使用这一对） |

这 4 个文件**不进仓库**（`.gitignore` 已忽略），发布时由 CI 重新生成并作为 GitHub Release 附件提供。

# 生成合并文件

在仓库根目录执行：

```powershell
# Windows PowerShell（推荐）
pwsh -File tools/Amalgamate.ps1
```

```bash
# Git Bash / MSYS2 / WSL
bash tools/Amalgamate.sh
```

两个脚本功能一致，都会：

1. 在 `tools/_amalg_include/` 建立 `<SARibbonCore/...>` 头文件镜像（构建树中的 `SARibbonCoreConfig.h` 若存在也会一并纳入）；
2. 调用 `tools/Amalgamate.exe` 按 `tools/amalgamate/` 下的模板生成 4 个产物到临时目录；
3. 清理模板无法解析的残留 include、统一为 CRLF，并做产物完整性检查；
4. 全部通过后才替换 `src/` 下的旧产物。

`Amalgamate.exe` 是 Windows 程序：Linux/WSL 通过 Windows 互操作运行，原生 Linux 主机请改用 Windows 机器。

# 合并模板

合并需要模板。3.0 使用 `tools/amalgamate/` 下的 8 个文件：

| 模块 | 头文件模板 | cpp 模板 | 公共头清单 | Header Glue |
|------|------------|----------|------------|-------------|
| core | `SARibbonCoreAmalgamTemplate.h` | `SARibbonCoreAmalgamTemplate.cpp` | `SARibbonCoreAmalgamTemplatePublicHeaders.h` | `SARibbonCoreAmalgamTemplateHeaderGlue.h` |
| widgets | `SARibbonWidgetsAmalgamTemplate.h` | `SARibbonWidgetsAmalgamTemplate.cpp` | `SARibbonWidgetsAmalgamTemplatePublicHeaders.h` | `SARibbonWidgetsAmalgamTemplateHeaderGlue.h` |

头文件模板通过 `SARibbonXxxAmalgamTemplatePublicHeaders.h` 列出该模块的全部公共头，Amalgamate 会逐个查找并把内容并入产品头文件。

cpp 的合并更复杂：cpp 也会 include 头文件，如果不做处理，会把头文件重复并入 cpp 产物。Amalgamate 提供 `@remap` 标记，被标记的头文件会进入忽略表，不会在合并 cpp 时重复查找：

```cpp
/*@remap "SARibbonWidgetsAmalgamTemplatePublicHeaders.h" "SARibbonWidgets.h" */
#include "SARibbonWidgetsAmalgamTemplateHeaderGlue.h"
```

它表示 `SARibbonWidgetsAmalgamTemplatePublicHeaders.h` 的内容已经进入 `SARibbonWidgets.h`，合并 cpp 时遇到相关 include 直接跳过。`SARibbonXxxAmalgamTemplateHeaderGlue.h` 只做一层间接包含，专门给 `@remap` 使用：

```cpp
// This file provides an extra level of indirection for the @remap in the template
#include "SARibbonWidgetsAmalgamTemplatePublicHeaders.h"
```

`SARibbonCore.cpp` 末尾还会 `#include "SARibbonCore.moc"`：core 的 `Q_OBJECT` 类（如 `SARibbonThemeData`）在单文件模式下需要在同一个 cpp 内展开 moc，使用方开启 CMake `AUTOMOC` 即可。

# amalgamate 命令行参考

```
NAME

   amalgamate - produce an amalgamation of C/C++ source files.

  SYNOPSIS

   amalgamate [-s]
     [-w {wildcards}]
     [-f {file|macro}]...
     [-p {file|macro}]...
     [-d {name}={file}]...
     [-i {dir}]...
     {inputFile} {outputFile}

  DESCRIPTION

   Produces an amalgamation of {inputFile} by replacing #include statements with
   the contents of the file they refer to. This replacement will only occur if
   the file was located in the same directory, or one of the additional include
   paths added with the -i option.

   Files included in angle brackets (system includes) are only inlined if the
   -s option is specified.

   If an #include line contains a macro instead of a string literal, the list
   of definitions provided through the -d option is consulted to convert the
   macro into a string.

   A file will only be inlined once, with subsequent #include lines for the same
   file silently ignored, unless the -f option is specified for the file.

  OPTIONS

    -s                Process #include lines containing angle brackets (i.e.
                      system includes). Normally these are not inlined.

    -w {wildcards}    Specify a comma separated list of file name patterns to
                      match when deciding to inline (assuming the file can be
                      located). The default setting is "*.cpp;*.c;*.h;*.mm;*.m".

    -f {file|macro}   Force reinclusion of the specified file or macro on
                      all appearances in #include lines.

    -p {file|macro}   Prevent reinclusion of the specified file or macro on
                      subsequent appearances in #include lines.

    -d {name}={file}  Use {file} for macro {name} if it appears in an #include
                      line.

    -i {dir}          Additionally look in the specified directory for files when
                      processing #include lines.

    -v                Verbose output mode
```

# 编译 amalgamate

从 [https://github.com/vinniefalco/Amalgamate.git](https://github.com/vinniefalco/Amalgamate.git) 克隆工程，直接用 Visual Studio 编译即可，编译完会生成 `Amalgamate.exe`，把它放到 `tools/` 下覆盖现有二进制即可。
