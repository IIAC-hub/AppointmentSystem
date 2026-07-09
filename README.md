# 预约系统 (Appointment Booking System)

基于 C++ 实现的 TCP 客户端/服务器架构预约系统，支持多用户并发访问。

## 项目结构

```
yuxm/
├── client/
│   ├── client.cpp      # 客户端主程序
│   ├── client.h        # 客户端头文件
│   └── client          # 已编译的客户端可执行文件
└── server/
    ├── ser.cpp          # 服务端主程序
    ├── ser.h            # 服务端头文件
    ├── ser              # 已编译的服务端可执行文件
    ├── my.conf          # 服务器配置文件
    ├── makefile         # 编译脚本
    └── run.sh           # 一键编译启动脚本
```

## 功能

- **用户注册 / 登录** — 手机号 + 用户名 + 密码
- **查看可预约票务** — 浏览所有可预约的信息
- **预定** — 提交预约
- **查看我的预约** — 查看已预约记录
- **取消预约** — 取消已预约记录

## 技术栈

- **语言**: C++
- **通信协议**: TCP Socket + JSON
- **并发模型**: epoll I/O 多路复用 + 线程池
- **数据库**: MySQL（支持事务，保证预定操作的原子性）
- **依赖库**: jsoncpp、libmysqlclient

## 服务端架构

```
主线程 (epoll_wait)
    │
    ├── 监听套接字 → accept() 新连接 → 注册到 epoll
    │
    └── 就绪事件分发 → 线程池任务队列
                          │
                          ├── 工作线程 1
                          ├── 工作线程 2
                          ├── 工作线程 3
                          └── 工作线程 4
```

- **epoll** 负责 I/O 多路复用，监听所有客户端套接字
- **EPOLLONESHOT** 模式保证同一时刻只有一个线程处理一个连接
- **线程池** 并发处理业务逻辑，避免频繁创建销毁线程

## 通信协议

客户端与服务端通过 JSON 格式通信，操作类型定义如下：

| 操作码 | 操作类型 | 功能说明 |
|--------|----------|----------|
| 1 | ZC (注册) | 用户注册 |
| 2 | DL (登录) | 用户登录 |
| 3 | CKYY (查看预约) | 查看所有可预约票务信息 |
| 4 | YD (预定) | 提交票务预定 |
| 5 | WDYY (我的预约) | 查询当前用户的预约记录 |
| 6 | QXYY (取消预约) | 取消已提交的预约 |
| 7 | TC (退出) | 退出客户端 |

### 请求/响应示例

```json
// 注册请求
{
    "type": 1,
    "user_tel": "13700000001",
    "user_name": "张三",
    "user_passwd": "123456"
}

// 服务器响应
{
    "status": "OK"
}
```

## 编译运行

### 环境要求

- Linux 操作系统
- g++ 编译器
- MySQL 5.7+
- jsoncpp 开发库
- mysqlclient 开发库

### 安装依赖 (Ubuntu/Debian)

```bash
sudo apt install g++ libmysqlclient-dev libjsoncpp-dev
```

### 编译

```bash
cd server
make
```

### 运行

1. 确保 MySQL 服务已启动
2. 创建数据库和表结构（见下方）
3. 启动服务端：

```bash
cd server
chmod +x run.sh
./run.sh
```

4. 启动客户端：

```bash
cd client
./client
```

## 数据库表结构

```sql
-- 用户信息表
CREATE TABLE user_info (
    id INT PRIMARY KEY AUTO_INCREMENT,
    Tel VARCHAR(20),
    Name VARCHAR(50),
    Passwd VARCHAR(50),
    status INT,
    create_time DATE
);

-- 票务信息表
CREATE TABLE ticket_table (
    tk_id INT PRIMARY KEY AUTO_INCREMENT,
    tk_name VARCHAR(100),
    tk_max INT,
    tk_count INT DEFAULT 0,
    day_time DATE
);

-- 预约记录表
CREATE TABLE yd_table (
    yd_id INT PRIMARY KEY AUTO_INCREMENT,
    tel VARCHAR(20),
    tk_id INT,
    ctime DATETIME,
    status INT DEFAULT 1
);
```

## 配置文件

编辑 `server/my.conf`：

```
ip 127.0.0.1      # 服务端监听 IP
port 6000         # 服务端监听端口
lismax 1024       # listen() 最大等待队列
threadnum 4       # 线程池线程数量
taskmax 1024      # 任务队列最大长度
```

## 关键技术点

- **线程池**：预创建固定数量工作线程，通过互斥锁 + 条件变量实现生产者-消费者模型
- **epoll 多路复用**：使用 EPOLLONESHOT 保证一个连接同时只被一个线程处理，避免竞态
- **数据库事务**：预定操作使用 BEGIN/COMMIT/ROLLBACK 保证库存扣减与订单创建的原子性
- **JSON 协议**：客户端与服务端统一使用 JSON 序列化/反序列化传递数据
