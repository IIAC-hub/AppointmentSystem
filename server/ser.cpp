#include "ser.h"

bool SerConf::ReadConf(string filename)
{
    FILE *fp = fopen(filename.c_str(), "r");
    if (fp == NULL)
    {
        cout << "open file: " << filename << " err!" << endl;
        return false;
    }

    char buff[128] = {0};
    int num = 1;
    while (fgets(buff, 127, fp) != NULL)
    {
        if (strncmp(buff, "#", 1) == 0 || strncmp(buff, "\n", 1) == 0)
        {
            num++;
            continue;
        }

        if (buff[strlen(buff) - 1] == '\n')
        {
            buff[strlen(buff) - 1] = '\0';
        }

        char *k = strtok(buff, " ");
        char *v = strtok(NULL, " ");

        if (k == NULL || v == NULL)
        {
            cout << "文件第: " << num++ << " 行无法解析" << endl;
            continue;
        }

        if (strcmp(k, "ip") == 0)
        {
            ips = v;
        }
        else if (strcmp(k, "port") == 0)
        {
            port = atoi(v);
        }
        else if (strcmp(k, "lismax") == 0)
        {
            lismax = atoi(v);
        }
        else if (strcmp(k, "taskmax") == 0)
        {
            taskmax = atoi(v);
        }
        else if (strcmp(k, "threadnum") == 0)
        {
            threadnum = atoi(v);
        }
        else
        {
            cout << "无效k:" << k << endl;
        }

        num++;
    }

    fclose(fp);
    return true;
}
void SerConf::PrintInfo()
{
    cout << "----SerConf----" << endl;
    cout << "ip: " << ips << endl;
    cout << "port: " << port << endl;
    cout << "lismax:" << lismax << endl;
    cout << "tasknum:" << taskmax << endl;
    cout << "threadnum:" << threadnum << endl;
    cout << "---------------" << endl;
}

// 线程函数
void *worker_thread(void *arg)
{
    ThreadPool *pool = (ThreadPool *)arg;
    pool->Work();
    return NULL;
}
// 线程池类的实现
bool ThreadPool::Thread_pool_init()
{
    queue = (task_t *)malloc(sizeof(task_t) * max_queue); // 任务队列分配空间
    if (queue == nullptr)
    {
        return false;
    }

    front = 0;
    rear = 0;
    count = 0;

    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&cond, NULL);

    stop = 0; // 不退出，

    return true;
}
void ThreadPool::Add_Task(Socket *csocket) // 向任务队列添加任务，
{
    pthread_mutex_lock(&mutex);
    if (count >= max_queue) // 任务队列满了
    {
        delete csocket;
        pthread_mutex_unlock(&mutex);
        return;
    }

    queue[rear].con = csocket; // 添加任务
    rear = (rear + 1) % max_queue;
    count++;

    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&mutex);
}
void ThreadPool::Start_Thread() // 线程启动
{
    pthread_t ids[thread_num];
    for (int i = 0; i < thread_num; i++)
    {
        pthread_create(&ids[i], NULL, worker_thread, this); // 启动线程函数，将线程池对象指针传递
    }
}
void ThreadPool::Work() // 工作线程要做的事情
{
    while (true)
    {
        pthread_mutex_lock(&mutex);
        while (count == 0 && !stop)
        {
            pthread_cond_wait(&cond, &mutex);
        }

        if (stop) // 退出线程，结束程序
        {
            break;
        }

        Socket *con = queue[front].con; // con, LisSocket* , ConSocet*
        front = (front + 1) % max_queue;
        count--;

        pthread_mutex_unlock(&mutex);

        if (con != nullptr)
        {
            con->Handle_Data();
        }
    }
}

// LisSocket
int LisSocket::m_Count = 0;
void LisSocket::RestEvent()
{
    struct epoll_event ev;
    ev.data.ptr = this;
    ev.events = EPOLLIN | EPOLLONESHOT;
    if (epoll_ctl(m_epfd, EPOLL_CTL_MOD, m_fd, &ev) == -1)
    {
        cout << "ResetEvent err" << endl;
    }
}
void LisSocket::Handle_Data()
{
    // 测试
    int c = accept(m_fd, NULL, NULL);
    if (c < 0)
    {
        return;
    }

    RestEvent(); //

    cout << "accept c=" << c << "客户端连接数:" << ++m_Count << endl;

    ConSocket *cs = new ConSocket(c, m_epfd);
    if (cs == nullptr)
    {
        close(c);
        return;
    }
    struct epoll_event ev;
    ev.data.ptr = cs;                   //
    ev.events = EPOLLIN | EPOLLONESHOT; // 只触发一次
    if (epoll_ctl(m_epfd, EPOLL_CTL_ADD, c, &ev) == -1)
    {
        cout << "epoll ctl add c err" << endl;
        return;
    }
}
// 数据库
bool MysqlClient::Connect_To_MysqlServer()
{
    // 1 初始化连接句柄
    if (mysql_init(&mysql_con) == NULL)
    {
        return false;
    }
    // 2 连接数据库
    if (mysql_real_connect(&mysql_con, db_ip.c_str(), db_username.c_str(), db_passwd.c_str(), db_name.c_str(), db_port, NULL, 0) == NULL)
    {
        return false;
    }

    return true;
}
bool MysqlClient::Db_user_Register(const string &tel, const string &name, const string &passwd)
{
    // insert into user_info values(0,'13700000001','小王','111111',1,curdate());
    string sql = string("insert into user_info values(0,'") + tel + string("','") + name + string("','") + passwd + string("',1,curdate())");
    if (mysql_query(&mysql_con, sql.c_str()) != 0)
    {
        return false;
    }
    return true;
}
bool MysqlClient::Db_User_Login(const string &tel, string &name, const string &passwd)
{
    // select Name from user_info where Tel=13400000002 and Passwd=111111
    string sql = string("select Name from user_info where Tel=") + tel + string(" and Passwd=") + passwd;
    if (mysql_query(&mysql_con, sql.c_str()) != 0)
    {
        return false;
    }

    MYSQL_RES *r = mysql_store_result(&mysql_con); // 获取结果集
    if (r == NULL)
    {
        return false;
    }

    int num = mysql_num_rows(r); // 获取结果集有几行记录（实际应该只有1行）
    if (num != 1)
    {
        mysql_free_result(r);
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(r); // 获取一行记录（实际也就这一行)
    name = row[0];
    mysql_free_result(r);
    return true;
}

bool MysqlClient::Db_Show_Ticket(Json::Value &res)
{
    string sql = "select * from ticket_table"; // 补充，根据日期处理
    if (mysql_query(&mysql_con, sql.c_str()) != 0)
    {
        return false;
    }

    MYSQL_RES *r = mysql_store_result(&mysql_con);
    if (r == nullptr)
    {
        return false;
    }

    int num = mysql_num_rows(r); // 获取结果集有多少行
    res["status"] = "OK";
    res["num"] = num;

    if (num == 0)
    {
        mysql_free_result(r);
        return true;
    }

    for (int i = 0; i < num; i++)
    {
        Json::Value tmp;
        MYSQL_ROW row = mysql_fetch_row(r); // 获取一行信息，
        tmp["ticket_id"] = row[0];
        tmp["ticket_name"] = row[1];
        tmp["ticket_max"] = row[2];
        tmp["ticket_count"] = row[3];
        tmp["day_time"] = row[4];
        res["ticket_arr"].append(tmp);
    }
    mysql_free_result(r);
    return true;
}

bool MysqlClient::Db_Show_MyTicket(Json::Value &res, string tel)
{
    string sql = "select * from yd_table where tel=" + tel;
    if (mysql_query(&mysql_con, sql.c_str()) != 0)
    {
        return false;
    }
    MYSQL_RES *r = mysql_store_result(&mysql_con);
    if (r == nullptr)
    {
        return false;
    }

    int num = mysql_num_rows(r); // 获取结果集有多少行
    res["status"] = "OK";
    res["num"] = num;

    if (num == 0)
    {
        mysql_free_result(r);
        return true;
    }

    for (int i = 0; i < num; i++)
    {
        Json::Value tmp;
        MYSQL_ROW row = mysql_fetch_row(r); // 获取一行信息，
        tmp["yd_id"] = row[0];
        tmp["tel"] = row[1];
        tmp["tk_id"] = row[2];
        tmp["ctime"] = row[3];
        tmp["status"] = row[4];
        res["ticket_arr"].append(tmp);
    }
    mysql_free_result(r);
    return true;
}

bool MysqlClient::Db_Yd_Ticket(string usertel, string tk_id)
{
    // select tk_max,tk_count from ticket_table where tk_id=1;
    string sql_max_count = string("select tk_max,tk_count from ticket_table where tk_id=") + tk_id;
    if (mysql_query(&mysql_con, sql_max_count.c_str()) != 0)
    {
        return false;
    }

    MYSQL_RES *r = mysql_store_result(&mysql_con); // 获取结果集
    if (r == nullptr)
    {
        return false;
    }

    int num = mysql_num_rows(r); // 获取查询结果有几条记录
    if (num == 0)
    {
        mysql_free_result(r);
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(r); // 获取一条记录（也只能是一条) 包含 max,count
    int max = atoi(row[0]);
    int count = atoi(row[1]);
    mysql_free_result(r);

    if (count >= max) // 没票可以定,
    {
        return false;
    }

    count++;

    Mysql_Begin(); // 开启事物
    // update ticket_table set tk_count = 2 where tk_id = 1;
    string sql_setcount = string("update ticket_table set tk_count = ") + to_string(count) + string(" where tk_id = ") + tk_id;
    if (mysql_query(&mysql_con, sql_setcount.c_str()) != 0)
    {
        Mysql_RollBack();
        return false;
    }

    // insert into yd_table values(0,13700000001,1,now(),1);
    string sql_yd = string("insert into yd_table values(0,") + usertel + string(",") + tk_id + string(",now(),1)");
    if (mysql_query(&mysql_con, sql_yd.c_str()) != 0)
    {
        Mysql_RollBack();
        return false;
    }

    MYsql_Commit();
    return true;
}

bool MysqlClient::Cancle_MyTicket(string userTel, string tk_id)
{
    // select *from yd_table;
    string my_select = string("select * from yd_table where tel=") + userTel;
    if (mysql_query(&mysql_con, my_select.c_str()) != 0)
    {
        return false;
    }
    MYSQL_RES *r = mysql_store_result(&mysql_con);
    if (r == nullptr)
    {
        return false;
    }

    int num = mysql_num_rows(r);
    if (num == 0)
    {
        mysql_free_result(r);
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(r); // 获取一条记录（也只能是一条) 包含 max,count
    if (row[1] == NULL)
    {
        mysql_free_result(r);
        return false;
    }
    int count = atoi(row[1]);
    mysql_free_result(r);

    if (count <= 0)
    {
        return false;
    }
    count++;

    Mysql_Begin();
    // update ticket set tk_count=2 where tk_id=1;
    string sql_num = string("update ticket_table set tk_count=") + to_string(count) + string(" where tk_id=") + tk_id;
    if (mysql_query(&mysql_con, sql_num.c_str()) != 0)
    {
        Mysql_RollBack();
        return false;
    }

    // delete from yd_table where tel=userTel;
    string sql_qx = string("delete from yd_table where tel=") + userTel + string(" and tk_id=") + tk_id;
    if (mysql_query(&mysql_con, sql_qx.c_str()) != 0)
    {
        Mysql_RollBack();
        return false;
    }

    MYsql_Commit();
    return true;
}

void MysqlClient::Mysql_Begin() // 开启事物
{
    if (mysql_query(&mysql_con, "begin") != 0)
    {
        cout << "启动事物失败" << endl;
    }
}
void MysqlClient::Mysql_RollBack() // 回滚事物
{
    if (mysql_query(&mysql_con, "rollback") != 0)
    {
        cout << "回滚事物失败" << endl;
    }
}
void MysqlClient::MYsql_Commit() // 提交事物
{
    if (mysql_query(&mysql_con, "commit") != 0)
    {
        cout << "提交事物失败" << endl;
    }
}
// ConSocket
void ConSocket::RestEvent()
{
    struct epoll_event ev;
    ev.data.ptr = this;
    ev.events = EPOLLIN | EPOLLONESHOT;
    if (epoll_ctl(m_epfd, EPOLL_CTL_MOD, m_fd, &ev) == -1)
    {
        cout << "ResetEvent err" << endl;
    }
}
void ConSocket::Send_OK()
{
    Json::Value val;
    val["status"] = "OK";
    send(m_fd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
}
void ConSocket::Send_Err()
{
    Json::Value val;
    val["status"] = "ERR";
    send(m_fd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
}
void ConSocket::Send_JsonObj(Json::Value &root)
{
    send(m_fd, root.toStyledString().c_str(), strlen(root.toStyledString().c_str()), 0);
}
void ConSocket::Get_OpType(char buff[])
{
    Json::Reader Read;
    m_val.clear();
    if (!Read.parse(buff, m_val))
    {
        cout << "json 解析失败" << endl;
        m_OpType = -1;
        return;
    }

    m_OpType = m_val["type"].asInt();
}

void ConSocket::User_Register()
{
    // 从json对象获取各个字段
    string username = m_val["user_name"].asString();
    string usertel = m_val["user_tel"].asString();
    string passwd = m_val["user_passwd"].asString();
    // 操作数据库
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    if (!cli.Db_user_Register(usertel, username, passwd))
    {
        Send_Err();
        return;
    }

    Send_OK();
    return;
}
void ConSocket::User_Login()
{
    // 从json对象获取各个字段
    string usertel = m_val["user_tel"].asString();
    string passwd = m_val["user_passwd"].asString();
    string username = m_val["user_name"].asString();
    // 操作数据库
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    if (!cli.Db_User_Login(usertel, username, passwd))
    {
        Send_Err();
        return;
    }

    Json::Value res;
    res["status"] = "OK";
    res["user_name"] = username;
    Send_JsonObj(res);
    return;
}
void ConSocket::Show_Ticket() // 查看预约信息
{
    Json::Value res;
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    if (!cli.Db_Show_Ticket(res))
    {
        Send_Err();
        return;
    }

    send(m_fd, res.toStyledString().c_str(), strlen(res.toStyledString().c_str()), 0);
}
void ConSocket::Yd_Ticket() // 预定
{
    string user_tel = m_val["user_tel"].asString();
    string tk_id = m_val["ticket_id"].asString();

    // op mysql
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    if (!cli.Db_Yd_Ticket(user_tel, tk_id))
    {
        Send_Err();
        return;
    }

    Send_OK();
    return;
}

void ConSocket::Show_MyTicket() // 查看我的预约
{
    Json::Value res;
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    string tel = m_val["user_tel"].asString();

    if (!cli.Db_Show_MyTicket(res, tel))
    {
        Send_OK();
        return;
    }

    send(m_fd, res.toStyledString().c_str(), strlen(res.toStyledString().c_str()), 0);
}
void ConSocket::Cancle_Yd() // 取消预约
{
    string user_tel = m_val["user_tel"].asString();
    string tk_id = m_val["ticket_id"].asString();
    MysqlClient cli;
    if (!cli.Connect_To_MysqlServer())
    {
        Send_Err();
        return;
    }

    if (!cli.Cancle_MyTicket(user_tel, tk_id))
    {
        Send_Err();
        return;
    }
    Send_OK();
    return;
}
void ConSocket::Handle_Data()
{
    char buff[1024] = {0}; // json字符串
    int n = recv(m_fd, buff, 1023, 0);
    if (n <= 0)
    {
        cout << "client close" << endl;
        delete this;
        return;
    }
    Get_OpType(buff);

    switch (m_OpType)
    {
    case ZC:
        User_Register();
        break;
    case DL:
        User_Login();
        break;
    case CKYY:
        Show_Ticket();
        break;
    case YD:
        Yd_Ticket();
        break;
    case WDYY:
        Show_MyTicket();
        break;
    case QXYY:
        Cancle_Yd();
        break;
    default:
        break;
    }

    RestEvent();
}
bool TcpSer::Ser_Init()
{
    if (!create_socket())
    {
        return false;
    }

    m_epfd = epoll_create1(0); // 创建内核事件表
    if (m_epfd == -1)
    {
        return false;
    }

    // 线程池类 创建初始化

    return true;
}

void TcpSer::do_events()
{
    for (int i = 0; i < m_num; i++)
    {
        if (m_evs[i].events & EPOLLIN)
        {
            m_pool.Add_Task((Socket *)m_evs[i].data.ptr);
        }
    }
}
void TcpSer::Run()
{
    if (!Ser_Init())
    {
        cout << "服务初始化失败" << endl;
        return;
    }

    LisSocket *sock = new LisSocket(m_sockfd, m_epfd);
    if (sock == nullptr)
    {
        cout << "create LisSocket err" << endl;
        return;
    }

    struct epoll_event ev;
    ev.data.ptr = sock;                 // 用户数据，是处理该描述符的类的对象的地址(指针)
    ev.events = EPOLLIN | EPOLLONESHOT; // 读事件
    if (epoll_ctl(m_epfd, EPOLL_CTL_ADD, m_sockfd, &ev) == -1)
    {
        cout << "epoll ctl add err" << endl;
        return;
    }

    m_pool.Thread_pool_init(); //
    m_pool.Start_Thread();

    while (true)
    {
        m_num = epoll_wait(m_epfd, m_evs, EV_MAX, 5000);
        if (m_num == -1) // epoll_wait失败
        {
            cout << "epoll wait err" << endl;
        }
        else if (m_num == 0) // 超时
        {
            cout << "time out" << endl;
        }
        else // 就绪事件
        {
            do_events();
        }
    }
}
bool TcpSer::create_socket()
{
    m_sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (m_sockfd == -1)
    {
        return false;
    }

    struct sockaddr_in saddr;
    memset(&saddr, 0, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(m_conf.port);
    saddr.sin_addr.s_addr = inet_addr(m_conf.ips.c_str());
    if (bind(m_sockfd, (struct sockaddr *)&saddr, sizeof(saddr)) == -1)
    {
        return false;
    }

    if (listen(m_sockfd, m_conf.lismax) == -1)
    {
        return false;
    }
    return true;
}
int main()
{
    SerConf conf;
    if (!conf.ReadConf("my.conf"))
    {
        exit(1);
    }

    conf.PrintInfo();

    TcpSer ser(conf);
    ser.Run();

    exit(0);
}