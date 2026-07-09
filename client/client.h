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

using namespace std;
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

class TcpClient
{
public:
    TcpClient(string ip, short ser) : ips(ip), port(ser)
    {
        login_status = false;
        runing = true;
        op_type = -1;
    }
    TcpClient()
    {
        ips = "127.0.0.1";
        port = 6000;
        runing = true;
        login_status = false;
        op_type = -1;
    }
    bool Socket_Init();
    void Run();
    ~TcpClient()
    {
        close(sockfd);
    }

private:
    string ips;        // 服务器的ip
    short port;        // 服务器端口
    void Print_info(); // 打印提示信息
    void User_Register();//注册
    void User_Login();//登陆
    void Show_Ticket();//显示可预约信息；
    void Yd_Ticket();//预定功能
    void Check_myticket();//查看我的预约
    void Cancle_YD();//取消预定

    int sockfd;
    bool runing;       // 是否继续运行
    bool login_status; // 登陆状态

    int op_type;     // 用户选择的操作类型
    string username; // 用户名
    string usertel;  // 手机号
};