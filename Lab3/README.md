# 医院诊疗信息管理系统（Lab3）

东莞理工学院《Qt 应用程序开发》实验三：**QtSQL 数据库模块与 View/Model 结构的使用**。

- 开发者：吴敏希
- 学号：2024414290132
- 班级：2024 级软件工程（卓越计划）2 班
- 开发环境：Qt 6（Qt Widgets + Qt SQL）、CMake + Ninja、MinGW 64 位、SQLite（QSQLITE 驱动）、Git

## 一、功能概述

1. 基于 MVC / View-Model 架构：数据层（`Database` 单例 + `QSqlTableModel`）、视图层（`QTableView`、`QStackedWidget`）、控制层（各页面与对话框）相互分离。
2. 用户登录校验：读取 `User` 表校验用户名与密码，区分正确 / 错误凭据，空输入直接拦截。
3. 患者信息管理：列表显示、按编号 / 姓名 / 身份证号 / 手机号通用查询（`QSqlQuery` 绑定参数）、新增、修改、删除（带确认）。
4. 自定义代理 `PatientDelegate`：性别下拉框、出生日期选择器、身高 / 体重 / 年龄数值编辑器，直接在 `QTableView` 中编辑并提交数据库。
5. 科室信息管理、医生信息管理（选做）：通用 `RecordPage` 复用同一套 Model/View 逻辑。
6. 操作日志（选做）：登录、查询、新增、修改、删除均写入 `History` 表。
7. 界面中展示开发者学号与姓名（登录页、欢迎页、状态栏）。
8. 数据完整性：数据库连接失败提示、必填字段校验、重复主键拦截、修改后视图刷新、删除二次确认、查询无结果状态提示。

## 二、数据库设计（SQLite）

| 数据表 | 说明 | 字段 |
| --- | --- | --- |
| `User` | 登录用户 | `ID`(PK)、`FULLNAME`、`USERNAME`、`PASSWORD` |
| `Patient` | 患者信息 | `ID`(PK)、`ID_CARD`、`NAME`、`SEX`、`DOB`、`HEIGHT`、`WEIGHT`、`MOBILE_PHONE`、`AGE`、`CREATED_TIMESTAMP` |
| `Doctor` | 医生信息 | `ID`(PK)、`EMPLOYEE_NO`、`NAME`、`DEPARTMENT_ID`(FK) |
| `Department` | 科室信息 | `ID`(PK)、`NAME` |
| `History` | 操作日志 | `ID`(PK)、`USER_ID`(FK)、`EVENT`、`TIMESTAMP` |

建表语句位于 `database.cpp` 的 `Database::createTables()`，首次运行自动创建 `hospital.db` 并写入演示数据。

## 三、编译运行

```bash
# 1. 配置（把路径替换为本机 Qt 安装位置）
cmake -S . -B build -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  -DCMAKE_CXX_COMPILER=<Qt>/Tools/mingw1310_64/bin/g++.exe ^
  -DCMAKE_PREFIX_PATH=<Qt>/6.11.2/mingw_64

# 2. 编译
cmake --build build

# 3. 部署运行库
windeployqt build/HospitalSystem.exe

# 4. 运行
build/HospitalSystem.exe
```

测试账号：`admin / 123456`、`doctor / 123456`。

## 四、验证方式

程序内置两个命令行入口，便于复现实验数据与截图：

```bash
# 自动化数据 / 异常场景验证（10 个场景，输出到指定文本文件）
HospitalSystem.exe --selftest selftest_result.txt --db hospital.db

# 批量生成界面截图
HospitalSystem.exe --capture screenshots --db hospital.db
```

`--selftest` 覆盖：正确凭据登录、错误凭据、必填与格式校验、重复主键、查询无结果、修改后刷新、新增后删除、数据库连接失败、连续增删改查一致性、操作日志写入。
