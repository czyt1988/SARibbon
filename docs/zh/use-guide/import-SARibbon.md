# SARibbon库的引入

- ✅ **静态嵌入**：把 `SARibbonWidgets.h` + `SARibbonWidgets.cpp` 两个合并文件加入工程即可（发布附件提供）
- ✅ **CMake find_package**：编译安装后通过 `find_package(SARibbon COMPONENTS Widgets)` 引入动态库
- ✅ **QWindowKit可选**：通过预定义宏启用无边框窗口和 Windows 11 Snap Layout
- ✅ **静态库资源初始化**：静态编译时通过 `Q_INIT_RESOURCE` 自动加载资源
- ⚠️ **不提供 qmake 支持**：3.0 不再提供 qmake 构建和 `.pri` 引入文件；qmake 工程请直接使用合并文件

---

## 选择引入方式

根据项目需求选择合适的引入方式：

```mermaid
flowchart TD
    A[选择引入方式] --> B{是否需要独立编译?}
    B -->|是| C{需要共享库?}
    C -->|是| D[CMake 动态库<br/>find_package 引入]
    C -->|否| E[CMake 静态库<br/>SARIBBON_BUILD_STATIC_LIBS=ON]
    B -->|否| F{项目规模}
    F -->|简单项目<br/>快速集成| G[合并文件引入<br/>拷贝 .h + .cpp]
    F -->|大型项目<br/>多模块共享| H[CMake add_subdirectory<br/>或安装后 find_package]
```

!!! tip "快速选择"
    - **最快上手**：直接使用 `SARibbonWidgets.h` + `SARibbonWidgets.cpp` 合并文件
    - **正式项目**：编译为动态库后通过 `find_package` 引入
    - **qmake 工程**：3.0 不提供 qmake 集成；把合并文件加入 `HEADERS`/`SOURCES` 自行编译（需 C++17 和 moc），不再有 `.pri` 一行引入

下面分别介绍每种方式的具体操作。

## 直接引入（合并文件）

3.0 的合并文件由 Amalgamate 从源码生成，**不随仓库提交**。共 4 个产物：

| 产物 | 内容 | 适用场景 |
|------|------|----------|
| `SARibbonWidgets.h` + `SARibbonWidgets.cpp` | core + widgets | 绝大多数应用，推荐只拷贝这一对 |
| `SARibbonCore.h` + `SARibbonCore.cpp` | 仅 core（布局引擎、主题数据等） | 不使用 widgets 的工程 |

`SARibbonWidgets.h` 已经内含 core 的全部声明，使用它时不需要再包含单个类头文件。

获取方式二选一：

1. 从 GitHub Release 附件下载发布时提供的合并文件（`SARibbonCore.*`、`SARibbonWidgets.*`，或打包好的 zip）；
2. 在仓库本地生成（产物写入 `src/`，已被 `.gitignore` 忽略）：

   ```powershell
   # Windows PowerShell
   pwsh -File tools/Amalgamate.ps1
   ```

   ```bash
   # Git Bash / MSYS2 / WSL
   bash tools/Amalgamate.sh
   ```

把 `SARibbonWidgets.h` 和 `SARibbonWidgets.cpp` 复制到工程目录（或直接引用仓库 `src/` 下的产物），加入编译目标即可。合并文件内部已经定义了 `SA_RIBBON_BAR_NO_EXPORT` / `SA_COLOR_WIDGETS_NO_DLL`，不需要用户再定义。

此时默认不开启 `QWindowKit`（qwk）。如果你需要开启 `qwk`，需要添加预定义宏：

- 设置 `SARIBBON_USE_3RDPARTY_FRAMELESSHELPER` 为 1
- 设置 `SARIBBON_ENABLE_SNAP_LAYOUT` 为 1（可选）

CMake 项目：

```cmake
target_compile_definitions(${YOUR_TARGET} PRIVATE
    SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1
    SARIBBON_ENABLE_SNAP_LAYOUT=1
)
```

如果使用 Visual Studio 工程：

- 右键点击项目 → 属性 (Properties)
- 选择 C/C++ → 预处理器 (Preprocessor)
- 在 预处理器定义 (Preprocessor Definitions) 中添加宏

!!! warning "qmake 工程"
    3.0 已删除 `cmake/*.pri`、`importSARibbonBarLib.pri` 等全部 qmake 引入文件，SARibbon 也不再提供 `.pro` 工程，官方不支持 qmake 构建/引入。如果必须在 qmake 工程中使用 SARibbon，只能自行把合并文件加入 `HEADERS` 与 `SOURCES`，并配置 C++17 与 moc；这条路径不在官方测试范围内。

## 基于cmake引入SARibbon库

基于cmake引入SARibbon库，首先要通过cmake编译SARibbon并执行安装。

安装后在自己的工程 `CMakeLists.txt` 按照如下步骤执行：

### 1. 指定SARibbon的安装目录

把安装目录下的`lib/cmake/SARibbon`位置设置给`SARibbon_DIR`变量(CMake在执行`find_package(xx)`时，会先查看是否有`xx_DIR`变量，如果有，会先查询`xx_DIR`下是否有对应的`xxConfig.cmake`文件)

例如:

```cmake
set(SARibbon_DIR "C:/src/Qt/SARibbon/bin_qt6.7.3_MSVC_x64/lib/cmake/SARibbon")
```

### 2. 使用find_package加载库

3.0 起包名组件化，`find_package(SARibbon ...)` 会加载 `lib/cmake/SARibbon/SARibbonConfig.cmake`，
把 include 路径、预定义宏和依赖（Qt、可选的 QWindowKit）指定好：

```cmake
find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)   # 或 Core / Qml
```

> **2.x 工程迁移**：3.0 只保留 `SARibbon` 这一个包名与 `SARibbon::Core` /
> `SARibbon::Widgets` 目标，旧包名 `SARibbonBar`、旧 include 路径都已删除。
> 逐条替代写法见 [3.0 迁移指南](../migration-3.0.md)。

### 3. 链接到项目

最后在`cmake`中调用`target_link_libraries`把 SARibbon 库加到自己的工程中,这里${myapp_target_name}是自己工程的target名字

```cmake
target_link_libraries(${myapp_target_name} PUBLIC
    SARibbon::Widgets
)
```

## 静态库的引入

如果你编译时使用静态编译，(cmake中把`SARIBBON_BUILD_STATIC_LIBS`设置为ON)，引入方法和动态库一样，但在程序的`main`函数中应该手动进行资源初始化，否则会找不到资源

```c++ hl_lines="4-6"
int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
#ifdef SA_RIBBON_BAR_NO_EXPORT
    Q_INIT_RESOURCE(SARibbonResource);  // 针对静态库的资源加载
#endif
    MyRibbonWindow w;
    w.show();
    return a.exec();
}

```

## 公开的预定义宏

SARibbon在编译过程中有些预定义宏，这些宏在基于visual studio的库引入是必须的

`SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1/0`,此宏用来定义是否引入了`QWindowkit`库

`SARIBBON_ENABLE_SNAP_LAYOUT=1/0`,此宏在SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1时才有用，用于定义是否开始windows11的snap layout效果

## 直接引入方式的完整CMakeLists.txt示例

以下是一个直接将 `SARibbonWidgets.h` 和 `SARibbonWidgets.cpp` 嵌入到工程中的完整 CMakeLists.txt 配置（参考自 `examples/widgets/StaticExample`）：

```cmake
cmake_minimum_required(VERSION 3.21)
project(MyRibbonApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 3.0 的合并文件固定使用 C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Qt
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Svg)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Svg)

# 合并文件路径（根据实际位置调整；也可以直接指向 Release 附件解压目录）
set(SARIBBON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/SARibbon/src)

# 添加你的源文件和 SARibbon 的两个合并文件
add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ${SARIBBON_DIR}/SARibbonWidgets.h
    ${SARIBBON_DIR}/SARibbonWidgets.cpp
)

# 让 #include "SARibbonWidgets.h" 可解析
target_include_directories(${PROJECT_NAME} PRIVATE ${SARIBBON_DIR})

# 未启用 QWindowKit 时，必须显式定义为 0（见 StaticExample）
target_compile_definitions(${PROJECT_NAME} PRIVATE
    SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0
)

# 链接 Qt 库；Ribbon 的图标与主题资源使用 Qt Svg
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Svg
)
```

!!! tip "提示"
    直接嵌入方式最为简单，适合快速上手。如果项目规模较大或需要多个项目共享 SARibbon，建议采用编译为动态库后通过 `find_package` 引入的方式。
