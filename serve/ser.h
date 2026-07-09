#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <iostream>
#include <string>
#include <fcntl.h>
#include <sys/epoll.h>
#include <pthread.h>
#include <jsoncpp/json/json.h>
#include <mysql/mysql.h>

using namespace std;

const int EV_MAX = 128; // epoll_wait,一次最多返回128个描述符（事件）

enum OPTYPE
{
    ZC = 1,
    DL,
    CKYY,
    YD,
    WDYY,
    QXYY,
    TC
};
// 操作配置文件
class SerConf
{
public:
    SerConf()
    {
        ips = "127.0.0.1";
        port = 6000;
        lismax = 1024;
        taskmax = 1024;
        threadnum = 4;
    }
    bool ReadConf(string filename);
    void PrintInfo();

public:
    string ips;    // ip地址
    short port;    // 端口
    int lismax;    // 监听队列的大小
    int taskmax;   // 存放就绪事件的任务对列大小
    int threadnum; // 线程数目
};

class Socket; // 前置声明
// 任务--
typedef struct
{
    Socket *con;
} task_t;

// 线程池(包含 任务对列)
class ThreadPool
{
public:
    ThreadPool(int num, int task_num) : thread_num(num), max_queue(task_num)
    {
    }

    bool Thread_pool_init();
    void Add_Task(Socket *csocket); // 向任务对列添加任务
    void Start_Thread();            // 线程启动
    void Work();                    // 工作线程要做的事情

private:
    task_t *queue; // 任务对列
    int front;     // 队头指针
    int rear;      // 队尾指针
    int count;     // 当前任务数量

    int stop; // 线程是否退出

    int max_queue = 1024; // 任务对列的大小
    int thread_num = 4;   // 线程数目

    pthread_mutex_t mutex; // 互斥锁
    pthread_cond_t cond;   // 唤醒线程的条件变量
};

// 操作数据库
class MysqlClient
{
public:
    MysqlClient()
    {
        db_ip = "127.0.0.1";
        db_port = 3306;
        db_name = "c2501db";
        db_username = "root";
        db_passwd="541782";
    };
    MysqlClient(string ip, short port, string dbname, string username,string passwd)
    {
        db_ip = ip;
        db_port = port;
        db_name = dbname;
        db_username = username;
        db_passwd=passwd;
    }

    ~MysqlClient()
    {
        mysql_close(&mysql_con);
    }
    //连接数据库
    bool Connect_To_MysqlServer();
    bool Db_user_Register(const string &tel,const string&name,const string &passwd);
    bool Db_User_Login(const string &tel,string &name,const string &passwd);
    bool Db_Show_Ticket(Json::Value &res);
    bool Db_Yd_Ticket(string usertel,string tk_id);
    bool Db_Show_MyTicket(Json::Value &res,string tel);
    bool Cancle_MyTicket(string userTel,string tk_id);

    void Mysql_Begin();//开启事务
    void Mysql_RollBack();//事物回滚
    void MYsql_Commit();//提交事务

private:
    string db_ip;
    short db_port;
    string db_name;
    string db_username;
    string db_passwd;
    MYSQL mysql_con;
};

// 基类
class Socket
{
public:
    Socket(int fd, int epfd) : m_fd(fd), m_epfd(epfd) {};
    ~Socket()
    {
        close(m_fd);
    }
    virtual void Handle_Data() = 0;

    int m_fd;   // socket描述符
    int m_epfd; // 属于哪个epoll的内核事件表（红黑树）
};

// 派生类，处理监听套接字
class LisSocket : public Socket
{
public:
    LisSocket(int fd, int epfd) : Socket(fd, epfd) {}
    void Handle_Data(); // 接受客户端连接
private:
    void RestEvent(); // 重置事件，让epoll_wait继续触发事件
private:
    static int m_Count;
};

// 派生类，处理连接套接字
class ConSocket : public Socket
{
public:
    ConSocket(int fd, int epfd) : Socket(fd, epfd)
    {
        m_OpType = -1;
    };
    void Handle_Data(); // 接受客户端发送的数据
private:
    void RestEvent();
    void Get_OpType(char buff[]);
    void Send_OK();
    void Send_Err();
    void Send_JsonObj(Json::Value &root);

    void User_Register();
    void User_Login();
    void Show_Ticket();//查看预约信息
    void Yd_Ticket();//预定
    void Show_MyTicket();//查看我的预约
    void Cancle_Yd();//取消预约

private:
    Json::Value m_val;
    int m_OpType; // 客户端操作类型
};

// tcp服务器
class TcpSer
{
public:
    TcpSer(SerConf &sc) : m_conf(sc), m_pool(sc.threadnum, sc.taskmax)
    {
        m_sockfd = -1;
        m_epfd = -1;
    }
    bool Ser_Init();
    void Run();

private:
    bool create_socket();
    void do_events();

private:
    SerConf m_conf; // 配置文件信息
    int m_sockfd;   // 服务器监听套接字

    int m_epfd; // 内核事件表epoll
    int m_num;  // 记录就绪事件个数,epoll_wait()返回值
    struct epoll_event m_evs[EV_MAX];

    ThreadPool m_pool;
};