# 预约系统 (Appointment Booking System)

基于 C++ 实现的 TCP 客户端/服务器预约系统。

## 项目结构

```
yuxm/
├── client/
│   ├── client.cpp      # 客户端主程序
│   ├── client.h        # 客户端头文件
│   └── client          # 已编译的客户端
└── serve/
    ├── ser.cpp          # 服务端主程序
    ├── ser.h            # 服务端头文件
    ├── ser              # 已编译的服务端
    ├── my.conf          # 服务器配置文件
    ├── makefile         # 编译脚本
    └── run.sh           # 一键编译启动脚本
```

## 功能

- **用户注册/登录** — 手机号 + 用户名 + 密码
- **查看可预约票务** — 浏览所有可预约的信息
- **预定** — 预定指定票务
- **查看我的预约** — 查看已预定的票务
- **取消预约** — 取消已预定的票务

## 技术栈

- **语言**: C++
- **通信**: TCP Socket + JSON 协议
- **并发**: epoll (I/O 多路复用) + 线程池
- **数据库**: MySQL
- **依赖库**: jsoncpp、libmysqlclient

## 编译运行

### 环境要求

- Linux 操作系统
- g++ 编译器
- MySQL 数据库
- jsoncpp 库
- mysqlclient 库

### 编译

```bash
cd serve
make
```

### 运行

1. 启动 MySQL 服务
2. 导入数据库表结构
3. 启动服务器：

```bash
cd serve
./run.sh
```

4. 启动客户端：

```bash
cd client
./client
```

## 配置

编辑 `serve/my.conf`：

```
ip 127.0.0.1      # 服务器 IP
port 6000         # 端口号
lismax 1024       # 监听队列大小
threadnum 4       # 线程数
taskmax 1024      # 任务队列大小
```

## 协议

客户端与服务器通过 JSON 格式通信，操作类型定义如下：

| 值 | 操作 | 说明 |
|----|------|------|
| 1 | ZC | 用户注册 |
| 2 | DL | 用户登录 |
| 3 | CKYY | 查看预约信息 |
| 4 | YD | 预定 |
| 5 | WDYY | 查看我的预约 |
| 6 | QXYY | 取消预约 |
| 7 | TC | 退出 |
