# TrafficFlow 3D — 基于 Qt 6 与 OpenGL 的多视图交通流仿真可视化系统

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6.8.3-41CD52?logo=qt)
![OpenGL](https://img.shields.io/badge/OpenGL-Compatibility_Profile-5586A4?logo=opengl)
![Platform](https://img.shields.io/badge/Platform-Windows_x64-0078D6?logo=windows)

**TrafficFlow 3D** 是一款基于 **C++ / Qt 6 / OpenGL** 构建的桌面端微观交通流仿真可视化与监控平台。系统支持解析标准 SUMO `.net.xml` 静态路网拓扑与按帧组织的动态车辆轨迹 JSON 数据，在一个集成界面内同时提供 **2D/3D 拟真主视口、全局路网鹰眼图、局部路口特写、时间轴回放控制与实时车辆遥测分析**。

![TrafficFlow 3D 实时演示](docs/demo.gif)

---

## 核心功能

- **SUMO XML 路网解析与拟真路面渲染**
  - 使用 `QDomDocument` 解析 `.net.xml` 中的 `<edge>`、`<lane>` 和 `<junction>` 几何拓扑与边界范围。
  - 通过道路中心线相邻折线段的角平分法向量向两侧偏移半宽，构建连续无裂隙的 `GL_QUAD_STRIP` 宽车道面片。
  - 结合世界坐标平面 UV 映射实现沥青纹理无缝平铺，自动绘制车道虚实分道线、道路边线及路口停止线。
- **多视图协同监控布局**
  - **左侧主视口**：拟真风格渲染，配备悬浮 `2D View / 3D View` 与 `Reset View` 快捷按钮。
  - **右上全局鹰眼图**：扁平风格且逆时针旋转 90° 展示完整路网宏观车流态势。
  - **右下局部路口视图**：支持点击 `J2 / J11 / J9 / J1` 快捷按钮一键聚焦重点交叉口微观运行情况。
  - **全局交通态势卡片**：实时统计当前在网车辆总数、静止/拥堵车辆数（速度 < 0.5 m/s）、全局平均车速与最高车速。
- **2D 正交 / 3D 透视自由漫游**
  - 独立 `MapCamera` 模块封装正交投影（`glOrtho`）与透视投影（`glFrustum` / `QMatrix4x4::perspective`）切换逻辑。
  - 支持 2D 平面平移、缩放、旋转，以及 3D 空间平移、航向/俯仰角（10°–89°）立体漫游与一键视角复位。
- **跨 2D/3D 射线车辆拾取与遥测追踪**
  - 基于逆视图投影矩阵 $(PV)^{-1}$ 将鼠标点击的屏幕坐标反投影为世界空间射线。
  - 将射线变换至每辆车的局部坐标系后，使用 Slab AABB 相交算法筛选距摄像机最近的命中目标。
  - 选中车辆在 2D/3D 视口下以红色高亮线框标识，并在右侧遥测面板实时刷新 ID、车型、坐标、速度（m/s 与 km/h）、航向角、所在路段/车道与尺寸信息。
- **3D 车型差异化渲染与确定性着色**
  - 内置轻量级 OBJ 模型加载器，支持多边形扇形三角化、缺省法线自动计算与模型包围盒居中贴底归一化，并编译为 OpenGL 显示列表提升渲染性能。
  - 按车辆长度自动区分渲染轿车（`car.obj`）与大型客车（`bus.obj`），当外部模型缺失时自动回退至带法线光照的 3D 车体。
  - 使用 `qHash(vehicle.id) % 360` 映射 HSV 色相环，确保跨帧同一车辆颜色恒定不闪烁且相邻车辆具备良好视觉区分度。
- **时间轴回放与可配置缺帧平滑**
  - 支持播放/暂停/重置、1–60 FPS 动态调速、时间轴滑块任意拖拽跳转，以及运行时通过 `Open JSON...` 切换任意轨迹数据目录。
  - 提供可实时开关的 **Gap Smoothing** 选项：针对原始仿真数据在交叉口偶发缺帧的情况，按物理步长 `speed * dt` 进行短时限位平滑，避免边缘车辆残留与跨周期跳变。

---

## 系统架构

系统遵循**数据驱动视图（MVC 分层变体）**思想，将数据状态、摄像机数学变换与 OpenGL 渲染管线解耦，使三个 `MapWidget` 视口共享同一份 `std::shared_ptr<MapData>` 并以不同投影风格同步刷新：

```mermaid
graph TD
    Main[QtWidgetsApplication1 主窗口与布局管理] --> Left[MapWidget 拟真主视口 2D/3D]
    Main --> Global[MapWidget 全局鹰眼图 Flat]
    Main --> Local[MapWidget 局部路口视图 Flat]
    Main --> Ctrl[ControlPanel 回放控制与时间轴]
    Main --> Info[InfoPanel 交通统计与单车遥测]

    Left --> Cam[MapCamera 投影/视图矩阵与射线反投影]
    Left --> Ren[MapRenderer 路网/纹理/OBJ显示列表渲染]
    Left --> Data[MapData 共享数据模型与统计]
    Global --> Data
    Local --> Data

    Data --> Road[RoadNetworkLoader XML 路网解析]
    Data --> Sim[SimulationLoader JSON 帧序列加载]
    Main --> Cfg[ConfigLoader JSON 配置与多级路径解析]
```

### 核心模块职责

| 模块文件 | 职责说明 |
| :--- | :--- |
| `Types.h` | 定义 `Lane`、`Edge`、`Junction`、`Vehicle` 与 `TrafficStats` 核心数据结构 |
| `Config.h` / `ConfigLoader.*` | 读取 `config.json`，提供跨当前目录、可执行目录与上级目录的自适应资源路径解析 |
| `RoadNetworkLoader.*` | 解析 SUMO `.net.xml` 静态路网文件，计算全局包围盒并填充至 `MapData` |
| `SimulationLoader.*` | 扫描并按文件名升序加载单帧车辆轨迹 `.json` 文件，执行确定性 HSV 着色 |
| `MapData.*` | 维护路网、车辆与选中状态，负责帧推进、时间轴跳转、短时缺帧平滑与实时交通指标统计 |
| `MapCamera.*` | 管理 2D/3D 投影与模型视图变换、鼠标交互参数更新及屏幕到世界空间的射线反投影 |
| `MapRenderer.*` | 负责沥青纹理路面、标线、停止线、OBJ 3D 车型显示列表、回退 3D 车体与高亮选中框绘制 |
| `MapWidget.*` | 继承 `QOpenGLWidget`，管理 OpenGL 上下文生命周期、HiDPI 视口适配与 Slab 射线拾取 |
| `ControlPanel.*` | 封装帧率调节、启停重置、目录选择、缺帧平滑开关与时间轴滑块 |
| `InfoPanel.*` | 展示全局交通态势卡片（在网数/静止数/均速/峰速）与选中车辆实时遥测文本 |
| `QtWidgetsApplication1.*` | 组装多视图主界面、统一暗色系 QSS 样式表并协调各模块信号槽联动 |

---

## 关键技术细节

1. **防拉伸平面纹理映射与宽车道法线扩展**：绘制宽车道时对折线顶点求前后段法向量均值并单位化，按车道半宽向两侧扩展为 `GL_QUAD_STRIP`；路面与路口统一以 `(worldX * 0.2, worldY * 0.2)` 生成重复纹理坐标，避免不同长度路段产生贴图拉伸。
2. **光照状态隔离与法线归一化**：仅在 3D 车辆绘制阶段动态开启 `GL_LIGHTING` 与 `GL_NORMALIZE`，道路、标线、2D 车体与选中红框阶段保持关闭，彻底避免光照与法线状态污染；同时支持对非均匀缩放后的 OBJ 模型自动修正法线长度。
3. **跨维度射线拾取**：将鼠标点击点转为 NDC 坐标，乘以 $(PV)^{-1}$ 得到近平面（$z=-1$）与远平面（$z=1$）对应世界点以构造射线，再经逆刚体变换转入车辆局部坐标系，将有向包围盒（OBB）求交化简为标准三轴 Slab AABB 测试。
4. **程序化 3D 车辆资产生成**：提供零外部依赖的 `scripts/generate_vehicle_models.py`，可直接生成 Y-up、外法线正确的低模轿车与城市客车 `.obj` 文件，也兼容直接替换为 Kenney Car Kit 等第三方 `.obj` 模型。

---

## 项目目录结构

```text
├── assets/                          # 渲染资产（沥青贴图与 3D 车辆模型）
│   ├── asphalt.jpg
│   ├── car.obj
│   └── bus.obj
├── docs/                            # 文档与演示媒体
│   └── demo.gif
├── scripts/
│   └── generate_vehicle_models.py   # 低模 car.obj / bus.obj 程序化生成脚本
├── Json/                            # 仿真轨迹 JSON 帧序列目录（按文件名排序回放）
├── road.net.xml                     # 示例 SUMO 路网文件
├── config.json                      # 窗口、仿真参数与资源路径配置文件
├── Config.h / ConfigLoader.*        # 配置管理与路径解析
├── Types.h                          # 基础数据结构定义
├── RoadNetworkLoader.*              # XML 路网解析器
├── SimulationLoader.*               # JSON 仿真帧加载器
├── MapData.*                        # 数据模型、回放控制与态势统计
├── MapCamera.*                      # 2D/3D 摄像机与射线反投影
├── MapRenderer.*                    # OpenGL 路网/标线/车辆渲染器
├── MapWidget.*                      # QOpenGLWidget 封装与拾取交互
├── ControlPanel.*                   # 回放控制面板
├── InfoPanel.*                      # 交通统计与车辆遥测面板
├── QtWidgetsApplication1.*          # 主窗口、布局与主题样式
└── QtWidgetsApplication1.sln/.vcxproj
```

---

## 环境依赖与构建指南

### 开发环境

- **操作系统**：Windows 10 / 11 (x64)
- **IDE 与编译器**：Visual Studio 2022（MSVC 64-bit，C++17）
- **Qt 框架**：Qt 6.8.3 (`msvc2022_64`) + Qt Visual Studio Tools
- **依赖 Qt 模块**：`core`、`gui`、`widgets`、`opengl`、`openglwidgets`、`xml`

### 构建与运行步骤

1. **克隆仓库**
   ```bash
   git clone [https://github.com/aszmthsfm/QtWidgetsApplication1.git](https://github.com/aszmthsfm/QtWidgetsApplication1.git)
   cd QtWidgetsApplication1
   ```
2. **准备渲染资产**（若 `assets/car.obj` 与 `assets/bus.obj` 已随仓库提供则可跳过）
   ```bash
   python scripts/generate_vehicle_models.py
   ```
3. **编译运行**
   - 使用 Visual Studio 2022 打开 `QtWidgetsApplication1.sln`。
   - 确认 `Qt VS Tools -> Qt Versions` 已配置本地 Qt 6.8.3（`msvc2022_64`），并根据本机环境核对项目属性中的平台工具集版本。
   - 选择 `x64` 平台生成并运行。
4. **加载仿真数据**
   - 程序启动时自动按 `config.json` 加载 `road.net.xml` 与 `simulation.dataDir` 指定的 `Json` 目录。
   - 运行后也可点击右侧控制面板的 **Open JSON...** 按钮动态切换其他轨迹目录。

---

## 配置与数据格式

### `config.json` 说明

```json
{
  "window": {
    "width": 1600,
    "height": 900,
    "title": "TrafficFlow 3D - Qt6 & OpenGL Traffic Simulation Visualizer"
  },
  "simulation": {
    "targetFPS": 5,
    "dataDir": "Json",
    "frameIntervalSec": 0.2,
    "enableGhostPrediction": false,
    "maxGhostFrames": 5
  },
  "map": {
    "netFilePath": "road.net.xml",
    "asphaltTexturePath": "assets/asphalt.jpg",
    "carModelPath": "assets/car.obj",
    "busModelPath": "assets/bus.obj",
    "backgroundColor": "#E8F1EC",
    "roadColor": "#60706A",
    "roadLineWidth": 2.5,
    "defaultLocalZoom": 5.0
  }
}
```

### 仿真帧 JSON 格式

每个 `.json` 文件对应一个时间步的车辆快照，按文件名升序回放，顶层为 JSON 数组：

```json
[
  {
    "id": "flow6.76",
    "position_x": 49.00,
    "position_y": 64.50,
    "heading": 90.0,
    "length": 12.0,
    "width": 2.5,
    "velocity": 10.85,
    "road_id": "E00",
    "lane_index": 2
  }
]
```

---

## 交互操作指南

| 交互操作 | 2D 模式 | 3D 模式 |
| :--- | :--- | :--- |
| **鼠标左键拖拽** | 平面平移地图 | 平面平移观察中心 |
| **鼠标右键拖拽** | 绕 Z 轴旋转视图 | 调整航向角与俯仰角（10°–89°） |
| **鼠标滚轮** | 正交视野缩放 | 调整摄像机观察高度与距离 |
| **鼠标左键单击车辆** | 2D 红色线框高亮并刷新右侧遥测 | 3D 红色包围盒高亮并刷新右侧遥测 |
| **2D View / 3D View** | 切换正交与透视投影模式 | 切换正交与透视投影模式 |
| **Reset View** | 复位朝向并自适应全图范围 | 复位俯仰角/高度并自适应全图范围 |
| **Timeline 滑块** | 实时跳转至任意仿真帧 | 实时跳转至任意仿真帧 |
| **Quick Junction Focus** | 局部视图一键跳转至指定交叉口 | 局部视图一键跳转至指定交叉口 |

---

## 后续演进方向 (Roadmap)

- 将渲染底层由 OpenGL 兼容上下文固定管线迁移至 **OpenGL Core Profile（VAO/VBO + GLSL Shader + Instanced Rendering）**，进一步提升大规模车流场景下的渲染性能。
- 在车辆拾取阶段引入 **四叉树或均匀空间网格索引**，将单次点击查询复杂度由 $O(N)$ 降至 $O(\log N)$。
- 扩展交通分析可视化图层：支持车速分段着色、历史轨迹尾迹绘制与路段拥堵热力图叠加。