# 课程教育平台 EduPlatform

基于 Qt 6 + Flask 的课程教育平台，支持教师上传视频、管理学生，学生观看视频、参与讨论。

## 项目结构

```
project0/
├── client/                        # Qt 6 桌面客户端
│   ├── CMakeLists.txt             # CMake 构建文件
│   ├── include/                   # 头文件
│   │   ├── mainwindow.h
│   │   ├── networkmanager.h       # HTTP 网络通信封装
│   │   ├── loginwidget.h          # 登录界面
│   │   ├── registerwidget.h       # 注册界面
│   │   ├── teacherwidget.h        # 教师端主界面
│   │   ├── studentwidget.h        # 学生端主界面
│   │   ├── videoplayerwidget.h    # 视频播放器控件
│   │   └── discussionwidget.h     # 讨论模块（资源+问答）
│   └── src/                       # 源文件
│       ├── main.cpp
│       ├── mainwindow.cpp
│       ├── networkmanager.cpp
│       ├── loginwidget.cpp
│       ├── registerwidget.cpp
│       ├── teacherwidget.cpp
│       ├── studentwidget.cpp
│       ├── videoplayerwidget.cpp
│       └── discussionwidget.cpp
├── server/                        # Flask 服务端
│   ├── app.py                     # 主应用 & API 路由
│   ├── database.py                # SQLite 数据库初始化
│   ├── requirements.txt           # Python 依赖
│   └── uploads/                   # 上传文件存储
│       ├── videos/
│       └── resources/
└── README.md
```

## 启动方式

### 1. 启动服务端

```bash
cd server
pip install -r requirements.txt
python app.py
```

服务端运行在 `http://localhost:5000`

### 2. 启动客户端

需要安装 Qt 6（含 Multimedia、Network 模块）和 CMake：

```bash
cd client
cmake -B build
cmake --build build
./build/EduPlatform.exe
```

或使用 VS Code + CMake 插件直接构建运行。

## API 接口

| 功能     | 方法 | 接口                    | 请求体                              |
| -------- | ---- | ----------------------- | ----------------------------------- |
| 注册     | POST | `/api/auth/register`    | `{username, password, class, profession}` |
| 登录     | POST | `/api/auth/login`       | `{username, password}`              |
| 课程列表 | GET  | `/api/courses`          | 参数：`?class=&tag=&teacher=`       |
| 上传视频 | POST | `/api/courses/upload`   | `multipart/form-data`               |
| 资源列表 | GET  | `/api/resources`        | 参数：`?class=&course=`             |
| 上传资源 | POST | `/api/resources/upload` | `multipart/form-data`               |
| 问答列表 | GET  | `/api/questions`        | 参数：`?class=&course=`             |
| 发布问答 | POST | `/api/questions/publish`| `{course, content, parent_id}`      |
| 下载文件 | GET  | `/api/files/<path>`     | 路径参数                            |

## 数据库

使用 SQLite，包含 4 张表：
- `users` — 用户（A）
- `courses` — 课程视频（B）
- `resources` — 讨论区资源（C）
- `questions` — 问答（D）

首次启动服务端时自动初始化。
