# nifti-viewer

从 [magaim-qt](D:/2025WorkSpace/magaim-qt) 抽离的独立核磁（NIfTI / DICOM）查看器，保留与原软件一致的内部命名与操作逻辑。

## 功能

- 加载 **NIfTI**（`.nii` / `.nii.gz` / `.hdr` / `.img`）与 **DICOM 序列目录**
- **三视图**联动：矢状面、冠状面、横断面
- 十字光标点击/拖拽切换切片
- **坐标转换**（与 magaim-qt `Operation.qml` 一致）：
  - **IJK**：体素索引坐标
  - **RAS**：三维物理坐标（Right-Anterior-Superior）
  - 归一化十字线 ↔ RAS 仿射矩阵 ↔ IJK 逆变换
  - 冠状面 J 轴显示反转：`maxCoronalSlice - coronalSlice`

## 内部命名（与参考工程一致）

| 名称 | 说明 |
|------|------|
| `nifti-viewer` | 应用程序名 |
| `itkViwer` | QML 全局上下文对象 |
| `ITKViwer` | C++ 查看器类（保留原拼写） |
| `DicomReader` | ITK 图像加载与坐标计算 |
| `DicomImageProvider` | `image://itk/` 切片图像提供器 |
| `windowRoot2` | 主窗口根对象（与 `main2.qml` 一致） |

## 依赖

- **CMake** ≥ 3.16
- **Qt 5.15**（Core, Gui, Widgets, Quick, QuickControls2）
- **ITK 5.4**
  - **MinGW 套件**（推荐，与 Qt Creator 默认套件一致）：通过 [MSYS2](https://www.msys2.org/) 安装
  - **MSVC 套件**：使用 magaim-qt 内置 MSVC 预编译包

### MinGW 首次准备（一次性）

已安装 MSYS2 后，在项目根目录执行：

```bat
scripts\install-itk-msys2.bat
```

或手动：

```bash
pacman -S mingw-w64-x86_64-itk mingw-w64-x86_64-gdcm mingw-w64-x86_64-eigen3
```

ITK 默认路径：`C:/msys64/mingw64`

## 构建（Qt Creator / MinGW）

1. 套件选择：**Desktop Qt 5.15.2 MinGW 64-bit**
2. 删除旧的 `build` 目录后重新 **运行 CMake**
3. 构建项目

命令行：

```powershell
cd c:\Users\wangchang\Desktop\nifti-viewer
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/qt5.15.2/5.15.2/mingw81_64"
cmake --build build -j
```

## 构建（MSVC + magaim-qt ITK）

```powershell
cd c:\Users\wangchang\Desktop\nifti-viewer
mkdir build
cd build

# 指定 Qt 与 ITK（ITK 默认指向 magaim-qt 工程内 MSVC 预编译包）
cmake .. -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019_64" `
  -DITK_ROOT="D:/2025WorkSpace/magaim-qt/3dLib/itk/5.4.4/x64"

cmake --build . --config Release
```

构建完成后可执行文件：`build/Release/nifti-viewer.exe`（ITK DLL 会自动复制到同目录）。

## 运行

```powershell
.\Release\nifti-viewer.exe
# 或命令行直接打开文件
.\Release\nifti-viewer.exe "D:\path\to\brain.nii"
```

## 操作说明

1. 点击 **打开 NIfTI** 或 **打开 DICOM 目录** 加载数据
2. 在任意视图中 **单击或拖拽** 移动十字光标，三视图与 RAS/IJK 坐标同步更新
3. 在右侧 **RAS** 或 **IJK** 输入框填入完整三维坐标后回车，跳转到对应位置

## 项目结构

```
nifti-viewer/
├── CMakeLists.txt
├── res.qrc
├── src/
│   ├── main.cpp
│   ├── filedialoghelper.cpp
│   ├── dicom/          # DicomReader, DicomImageProvider
│   └── itk/            # ITKViwer
└── ui/
    ├── main.qml        # 主窗口（windowRoot2）
    └── Operation.qml   # 三视图 + 坐标面板
```

## 与 magaim-qt 的差异

本独立版仅保留核磁查看与 IJK↔RAS 坐标转换，未包含：

- VTK 三维头模查看
- MNI 坐标（`ToSubject.exe` / `ToMNI.exe`）
- TMS 方案、数据库、机器人导航等模块

如需 MNI 转换，可在后续接入 `NavigationServiceImpl` 与外部工具。
