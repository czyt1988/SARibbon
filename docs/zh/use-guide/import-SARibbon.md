# SARibbon库的引入

- ✅ **静态嵌入**：只需拷贝 `SARibbon.h` + `SARibbon.cpp` 两个文件即可集成
- ✅ **CMake find_package**：编译安装后通过 `find_package(SARibbon COMPONENTS Widgets)` 引入动态库（2.x 的 `find_package(SARibbonBar)` 在过渡期内仍可用）
- ✅ **qmake pri引入**：提供 `importSARibbonBarLib.pri` 一行语句完成引入
- ✅ **QWindowKit可选**：通过预定义宏启用无边框窗口和 Windows 11 Snap Layout
- ✅ **静态库资源初始化**：静态编译时通过 `Q_INIT_RESOURCE` 自动加载资源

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
    F -->|简单项目<br/>快速集成| G[Amalgamate 单文件引入<br/>拷贝 .h + .cpp]
    F -->|大型项目<br/>多模块共享| H[CMake add_subdirectory<br/>或 qmake pri 引入]
```

!!! tip "快速选择"
    - **最快上手**：直接拷贝 `SARibbon.h` + `SARibbon.cpp` 到项目中
    - **正式项目**：编译为动态库后通过 `find_package` 引入
    - **qmake 项目**：使用 `importSARibbonBarLib.pri` 一行引入（Qt6 不推荐）

下面分别介绍每种方式的具体操作。

## 直接引入

直接引入是最简单的集成方式，只需把 `src/SARibbon.h` 和 `src/SARibbon.cpp` 添加到工程里即可。此时默认不开启 `QWindowKit`（qwk），如果你需要开启 `qwk`，那么需要做如下处理：

1. 添加预定义宏

- 设置`SARIBBON_USE_3RDPARTY_FRAMELESSHELPER`为1
- 设置`SARIBBON_ENABLE_SNAP_LAYOUT`为1

如果是使用qmake，那么在`pro`文件中添加如下内容：

```shell
# 定义带值的宏
DEFINES += SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1
DEFINES += SARIBBON_ENABLE_SNAP_LAYOUT=1
```

如果使用vsproj：

你可如下操作：

- 右键点击项目 → 属性 (Properties)
- 选择 C/C++ → 预处理器 (Preprocessor)
- 在 预处理器定义 (Preprocessor Definitions) 中添加宏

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

> **2.x 工程迁移**：旧包名 `SARibbonBar` 与 `SARibbonBar::SARibbonBar` 目标在过渡期内仍可用，
> 头文件可以用 `<SARibbonWidgets/...>`（推荐）或经兼容转发头继续用 `<SARibbonBar/...>`、
> 扁平 `#include "SARibbonBar.h"`。安装时 `-DSARIBBON_INSTALL_LEGACY_COMPAT=OFF` 可得到纯 3.0 布局。

### 3. 链接到项目

最后在`cmake`中调用`target_link_libraries`把 SARibbon 库加到自己的工程中,这里${myapp_target_name}是自己工程的target名字

```cmake
target_link_libraries(${myapp_target_name} PUBLIC
    SARibbon::Widgets
)
```

## 基于qmake引入SARibbon库

!!! warning "警告"
    Qt6开始，不再推荐使用`qmake`，SARibbon未来的版本有可能会取消qmake的支持

qmake的编译过程会在SARibbon下生成`bin_qt{Qt version}_{MSVC/GNU}_x{32/64}`文件夹，库文件和dll文件都在此文件夹下，importSARibbonBarLib.pri会自动把这个文件夹下的库引用进来，在引入之前需要先进行配置，配置内容位于`common.pri`中

步骤如下：

### 1. 工程拷贝

先在你的工程中建立一个`3rdparty`文件夹，再把整个`SARibbon`文件夹拷贝过去

> SARibbon内部已经有几个pri文件可以很方便的让你把工程引入到自己目录中，`./importSARibbonBarLib.pri`文件就是用于引入SARibbon库的

importSARibbonBarLib.pri文件按照本库目录结构引入了依赖和头文件，如果你自己需要调整目录结构，可参考此文件进行修改

### 2. 配置common.pri文件

按照你实际的库的编译情况，配置SARibbon/common.pri文件，目前可选配置如下：

```shell
# SA_RIBBON_CONFIG+=use_frameless
#     此选项将使用frameless第三方库，这个选项在SARibbonBar.pri中会自动判断，如果，达到frameless的使用要求将会自动定义
#     frameless第三方库必须C++17且只有几个版本的qt可用，目前支持（qt5.14,qt5.15,qt6.4以上）
#     除了上诉版本SA_RIBBON_CONFIG中不会加入use_frameless
#     frameless库能实现Ubuntu下和mac下的显示，同时多屏幕的支持也较好
# 使用frameless库，需要定义QWindowKit的安装目录，默认在SARIBBON_BIN_DIR
# SA_RIBBON_QWindowKit_Install_DIR = $$SARIBBON_BIN_DIR
# 
# SA_RIBBON_CONFIG+=enable_snap_layout
#      此选项将允许开启windows11的snap layout效果，目前在qt6.5下是正常显示位置，其它已知qt版本的snap layout位置会有偏移
#      此选项必须在 SA_RIBBON_CONFIG+=use_frameless 下才有效
```

你根据实际情况打开配置项（把注释去掉）

### 3. pro文件引入

在自己的Qt工程pro文件中加入如下语句即可

```shell
include($$PWD/3rdparty/SARibbon/importSARibbonBarLib.pri)
```

此时你的工程目录结构大致如下：

```
|-[you-project-dir]
|  |-you-project.pro
|  |-[3rdparty]
|     |-[SARibbon](直接把SARibbon完整复制过来)
|        |-importSARibbonBarLib.pri（这个是方面你的qmake工程导入的文件，实际是引入了SARibbonBar.pri）
|        |-SARibbonBar.pri（用于引入库和依赖）
|        |-common.pri（这里是你的配置内容）
|        |-[bin_qtx.x.x_{MSVC/GNU}_x{32/64}]
|        |-[src]
|        |   |-[SARibbonBar]
```

`importSARibbonBarLib.pri`、`SARibbonBar.pri`、`common.pri`这三个文件是引入工程的关键文件

!!! warning "再次声明"
    Qt6.0版本后已经放弃qmake，建议使用cmake来管理工程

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

以下是一个直接将 `SARibbon.h` 和 `SARibbon.cpp` 嵌入到工程中的完整 CMakeLists.txt 配置（参考自 `example/StaticExample`）：

```cmake
cmake_minimum_required(VERSION 3.5)
project(MyRibbonApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6 要求 C++17，Qt5 使用 C++14
if(QT_VERSION_MAJOR EQUAL 6)
    set(CMAKE_CXX_STANDARD 17)
else()
    set(CMAKE_CXX_STANDARD 14)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 Qt
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets)

# SARibbon 源文件路径（根据实际位置调整）
set(SARIBBON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/SARibbon/src)

# 添加你的源文件和 SARibbon 的两个文件
add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.cpp
    mainwindow.h
    ${SARIBBON_DIR}/SARibbon.h
    ${SARIBBON_DIR}/SARibbon.cpp
)

# 静态嵌入需要定义此宏
target_compile_definitions(${PROJECT_NAME} PRIVATE SA_RIBBON_BAR_NO_EXPORT)

# 链接 Qt 库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets
)
```

!!! tip "提示"
    直接嵌入方式最为简单，适合快速上手。如果项目规模较大或需要多个项目共享 SARibbon，建议采用编译为动态库后通过 `find_package` 引入的方式。
