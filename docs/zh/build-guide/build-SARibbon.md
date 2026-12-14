# SARibbon库构建

- ✅ **CMake构建**：支持Visual Studio和Qt Creator，含6个可配置选项
- ✅ **本地安装隔离**：按编译器/Qt版本自动创建独立安装目录，避免版本冲突
- ✅ **可选QWindowKit**：启用后支持原生窗口特性（Snap Layout等）

`SARibbon`库使用`CMake`进行构建

!!! warning "注意"
    SARibbon 在 v2.6.3 版本后移除了 `QMake`（qmake）构建方式；3.0 又删除了残留的 qmake 引入文件（`cmake/*.pri`、`importSARibbonBarLib.pri`），**不再提供 qmake 支持**。qmake 工程可以把合并文件 `SARibbonWidgets.h` / `SARibbonWidgets.cpp` 加入自己的工程使用，详见[库的导入](../use-guide/import-SARibbon.md)。

## 使用CMake构建SARibbon库

### CMake构建选项

| 编译选项名称               | 默认值                                  | 描述                                                                 | 备注                                                                                     |
|----------------------------|-----------------------------------------|----------------------------------------------------------------------|------------------------------------------------------------------------------------------|
| `SARIBBON_BUILD_STATIC_LIBS` | `OFF`                                   | 控制SARibbon库的构建模式，`ON`为静态库，`OFF`为动态库               | 静态库模式下强制`BUILD_SHARED_LIBS=OFF`，动态库模式下强制`BUILD_SHARED_LIBS=ON`          |
| `SARIBBON_BUILD_EXAMPLES`   | `ON`                                    | 控制是否构建`example`目录下的示例程序（如`MainWindowExample`等）     | 关闭可加快编译速度，仅编译库本身                                                         |
| `SARIBBON_USE_FRAMELESS_LIB` | `OFF`                                   | 是否使用`QWindowKit`库作为无边框窗口解决方案                         | 需Qt 5.14+、Qt 6.2+版本；启用后强制使用C++17标准。仓库内 QWindowKit 源码默认随顶层构建一起编译（需 CMake 3.19+）；已安装的包可用 `QWindowKit_DIR` 优先指定 |
| `SARIBBON_QWK_AUTO_INIT_SUBMODULE` | `ON` | QWindowKit 源码缺失时是否自动执行 `git submodule update --init --recursive` | 下载源码 ZIP 的用户没有 git 元数据，需手动提供源码或改用 `QWindowKit_DIR` |
| `SARIBBON_QWK_SOURCE_DIR` | `3rdparty/qwindowkit` | 未找到已安装包时使用的 QWindowKit 源码目录 | 可指向任意 QWindowKit 源码树；留空则只查找已安装的包 |
| `SARIBBON_BUILD_QML`        | `OFF`                                   | 是否构建SARibbonQml模块（QML前端）                                   | `ON`时自动强制`SARIBBON_USE_FRAMELESS_LIB=ON`：QML模式没有本地化无边框回退，必须使用`QWindowKit`（其Quick组件需已构建，见[build-3rdparty.md](build-3rdparty.md)）；Qt版本或QWindowKit不满足时配置直接失败 |
| `SARIBBON_ENABLE_SNAPLAYOUT` | `OFF`                                   | 是否启用Windows 11的Snap Layout（窗口磁吸布局）效果                  | 仅当`SARIBBON_USE_FRAMELESS_LIB=ON`时有效，不同Qt版本可能存在兼容性问题                   |
| `SARIBBON_INSTALL_IN_CURRENT_DIR` | Windows为`ON`，其他系统为`OFF` | 控制库的安装路径，`ON`安装到项目根目录下的版本区分文件夹，`OFF`使用系统默认路径 | 本地安装文件夹命名格式：`bin_qt<Qt版本>_<编译器>_x<架构>`（如`bin_qt5.14.2_msvc_x64`） |
| `BUILD_TESTS` | `OFF` | 控制是否构建单元测试（tests目录下的Qt Test框架测试） | 需设置`BUILD_TESTS=ON`并确保测试依赖可用 |

!!! tip "注意"
    QML 模式与 QWindowKit 的绑定：
    - `SARIBBON_BUILD_QML=ON` 时，`SARIBBON_USE_FRAMELESS_LIB` 会被自动强制开启（即使显式设为 `OFF`）
    - QWindowKit 缺失时的**最简路径**：初始化 submodule（`git submodule update --init --recursive 3rdparty/qwindowkit`）后直接配置——顶层 CMake 会自动把 QWindowKit（含 Quick 组件）和 SARibbon 一起编译链接，无需先单独安装；首次 `install` 后 QWK 落到同一版本隔离目录，后续构建直接复用
    - QWindowKit 安装（单独编译路径）必须包含 Quick 组件：`3rdparty/CMakeLists.txt` 的 `QWK_BUILD_QUICK` 选项默认为 `ON`，无需额外操作；如曾手动关闭请重新开启并重装
    - Qt 版本过低时，CMake 配置阶段直接报错（不会静默降级到本地化无边框方案）

!!! tip "注意"
    Qt 版本兼容性：
    SARIBBON_USE_FRAMELESS_LIB 对 Qt 版本有严格要求（Qt 5.14+、Qt 6.2+），低版本 Qt 会自动禁用该选项并切换到 C++14 标准
    其他功能最低支持 Qt 5.12 版本。

!!! tip "注意"
    C++ 标准要求：
    - Qt6 构建时始终使用 C++17 标准
    - 启用 SARIBBON_USE_FRAMELESS_LIB 时，强制使用 C++17 标准（Qt5 同理）
    - 其他情况（Qt5 且不启用 frameless）使用 C++14 标准（MSVC 下会自动添加对应编译 flags）

!!! tip "注意"
    第三方依赖：
    若启用 SARIBBON_USE_FRAMELESS_LIB，需确保 QWindowKit 库已正确编译并可被 CMake 找到（可通过 -DQWindowKit_DIR 指定路径）。

### 使用vs下构建

1. 如果要启用`QWindowKit`，在`CMakeLists.txt`中将`SARIBBON_USE_FRAMELESS_LIB`的选项改为ON。

2. 打开CMake项目，选中`CMakeLists.txt`。

   ![build-cmake-vs](../../assets/pic/build-cmake-vs-01.png)

3. 将会形成如下的构建树。

   ![build-cmake-vs](../../assets/pic/build-cmake-vs-02.png)

4. 直接在CMake菜单中选择“全部生成”（有些版本没有CMake菜单，可在`CMakeLists.txt`上点击右键）。

   ![build-cmake-vs](../../assets/pic/build-cmake-vs-03.png)

5. 全部生成完成后，在CMake菜单中选择“安装”->“SARibbon”（有些版本没有CMake菜单，可在`CMakeLists.txt`上点击右键）。

   ![build-cmake-vs](../../assets/pic/build-cmake-vs-04.png)

此时，你会在源码根目录下看到一个新文件夹，文件夹命名格式为`bin_qt{version}_[MSVC/GNU]_x[64/86]`（你可以使用默认安装位置，将`SARIBBON_INSTALL_IN_CURRENT_DIR`变量设置为OFF即可：`SARIBBON_INSTALL_IN_CURRENT_DIR=OFF`）。

   ![build-cmake-vs](../../assets/pic/build-cmake-install-dir.png)

### 使用Qt Creator构建

点击文件->打开文件或项目选中CMakeLists.txt，加载完成后形成如下的构建树

![build-cmake-qtc](../../assets/pic/build-cmake-qtc-01.png)

Qt Creator可以在界面修改`SARIBBON_USE_FRAMELESS_LIB`值，也可以手动修改，在Qt Creator中，点击左侧边，切换到项目模式（Ctrl+5），在Current Configuration中设置`SARIBBON_USE_FRAMELESS_LIB`为ON即可开启`QWindowKit`，前提是要先编译`QWindowKit`

点击运行按钮

![build-cmake-qtc](../../assets/pic/build-cmake-qtc-02.png)

运行结束，会弹出例子窗口，点击左侧边栏的项目标签，Build的步骤，选中install

![build-cmake-qtc](../../assets/pic/build-cmake-qtc-03.png)

再次点击运行按钮，这时候你会看到源码的根目录下多出一个文件夹,文件夹命名方式为`bin_qt{version}_[MSVC/GNU]_x[64/86]`（前提是你没有改变CMAKE_INSTALL_PREFIX）

![build-cmake-qtc](../../assets/pic/build-cmake-install-dir.png)

使用SARibbon的所有内容都在这个文件夹下

!!! warning "注意"
    SARibbon 在 v2.6.3 版本后移除了 qmake 构建方式；3.0 起 qmake 引入文件（`.pri`）也全部删除，仅支持 CMake 构建与引入。如果你需要使用 qmake 构建 SARibbon 库，请使用 v2.6.2 及以下版本；3.0 的 qmake 工程请改用合并文件。
