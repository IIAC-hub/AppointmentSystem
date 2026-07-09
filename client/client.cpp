#include "client.h"

bool TcpClient::Socket_Init()
{
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1)
    {
        cout << "create socket err" << endl;
        return false;
    }

    struct sockaddr_in saddr; // 服务器
    memset(&saddr, 0, sizeof(saddr));
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(port);
    saddr.sin_addr.s_addr = inet_addr(ips.c_str());

    int res = connect(sockfd, (struct sockaddr *)&saddr, sizeof(saddr));
    if (res == -1)
    {
        cout << "connect ser err" << endl;
        return false;
    }

    return true;
}

void TcpClient::User_Register()
{
    cout << "=========注册界面===========" << endl;
    cout << "请输入电话号" << endl;
    cin >> usertel;
    cout << "请输入用户名" << endl;
    cin >> username;
    string passwd;
    cout << "请输入密码" << endl;
    cin >> passwd;

    Json::Value val;
    val["type"] = ZC;
    val["user_tel"] = usertel;
    val["user_name"] = username;
    val["user_passwd"] = passwd;

    // 发送json格式字符串到服务器
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    char buff[256] = {0}; // 接受服务器返回的状态信息
    int n = recv(sockfd, buff, 255, 0);
    if (n <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value rval;
    Json::Reader Read;
    if (!Read.parse(buff, rval))
    {
        cout << "json格式解析错误,注册失败" << endl;
        return;
    }

    string rstatus = rval["status"].asString();
    if (rstatus.compare("OK") != 0)
    {
        cout << "注册失败" << endl;
        return;
    }

    cout << "注册成功" << endl;
    login_status = true;
}

void TcpClient::User_Login()
{
    cout << "=========登陆界面===========" << endl;
    cout << "请输入手机号码" << endl;
    cin >> usertel;
    cout << "请输入用户名" << endl;
    cin >> username;
    cout << "请输入密码:" << endl;
    string passwd;
    cin >> passwd;

    Json::Value val;
    val["type"] = DL;
    val["user_tel"] = usertel;
    val["user_name"] = username;
    val["user_passwd"] = passwd;
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    char buff[256] = {0};
    int n = recv(sockfd, buff, 255, 0);
    if (n <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value root;
    Json::Reader Read;
    if (!Read.parse(buff, root))
    {
        cout << "json解析失败" << endl;
        return;
    }

    string s = root["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "登陆失败" << endl;
        return;
    }

    username = root["user_name"].asString();
    login_status = true;
    cout << "登陆成功" << endl;
}

void TcpClient::Show_Ticket() // 显示可预约信息；
{
    Json::Value val;
    val["type"] = CKYY;
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    // 接受服务器回复的数据
    char buff[1024] = {0};
    if (recv(sockfd, buff, 1023, 0) <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value res_val;
    Json::Reader Read;
    if (!Read.parse(buff, res_val))
    {
        cout << "json 解析错误" << endl;
        return;
    }
    string s = res_val["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "查看预约信息失败" << endl;
        return;
    }

    int num = res_val["num"].asInt();
    if (num == 0)
    {
        cout << "暂时没有可预约的信息" << endl;
        return;
    }
    cout << "| 序号 | 名称 | 总票数 | 已预定 | 时间 |" << endl;
    for (int i = 0; i < num; i++)
    {
        cout << "  " << res_val["ticket_arr"][i]["ticket_id"].asString();
        cout << "  " << res_val["ticket_arr"][i]["ticket_name"].asString();
        cout << "  " << res_val["ticket_arr"][i]["ticket_max"].asString();
        cout << "  " << res_val["ticket_arr"][i]["ticket_count"].asString();
        cout << "  " << res_val["ticket_arr"][i]["day_time"].asString();
        cout << endl;
    }
    return;
}
void TcpClient::Yd_Ticket() // 预定功能
{
    Show_Ticket(); // 显示可预约信息
    cout << "请输入要预定的序号:" << endl;
    int index;
    cin >> index;

    // 有效性检查（自己做）

    Json::Value val;
    val["type"] = YD;
    val["user_tel"] = usertel;
    val["ticket_id"] = to_string(index);

    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    char buff[128] = {0};
    int n = recv(sockfd, buff, 127, 0);
    if (n <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value res_val;
    Json::Reader Read;
    if (!Read.parse(buff, res_val))
    {
        cout << "Json 无法解析" << endl;
        return;
    }

    string s = res_val["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "预定失败" << endl;
        return;
    }

    cout << "预订成功" << endl;
    return;
}

void TcpClient::Check_myticket() // 查看我的预约
{
    Json::Value val;
    val["type"] = WDYY;
    val["user_tel"] = usertel;
    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);

    char buffer[1024] = {0};
    if (recv(sockfd, buffer, 1023, 0) <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value val_res;
    Json::Reader reader;
    if (!reader.parse(buffer, val_res))
    {
        cout << "Json 无法解析" << endl;
        return;
    }
    string s = val_res["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "查看我的预约失败" << endl;
        return;
    }

    int num = val_res["num"].asInt();
    if (num == 0)
    {
        cout << "没有预约" << endl;
        return;
    }
    cout << "|  序号  |  电话  |  票ID  |  时间  |  状态  |" << endl;
    for (int i = 0; i < num; i++)
    {
        cout << "  " << val_res["ticket_arr"][i]["yd_id"].asString();
        cout << "  " << val_res["ticket_arr"][i]["tel"].asString();
        cout << "  " << val_res["ticket_arr"][i]["tk_id"].asString();
        cout << "  " << val_res["ticket_arr"][i]["ctime"].asString();
        cout << "  " << val_res["ticket_arr"][i]["status"].asString();
        cout << endl;
    }
    return;
}

void TcpClient::Cancle_YD() // 取消预定
{
    int index;
    cout<<"请选择取消的票id:"<<endl;
    cin >> index;
    Json::Value val;
    val["type"] = QXYY;
    val["ticket_id"] = index;
    val["user_tel"] = usertel;

    send(sockfd, val.toStyledString().c_str(), strlen(val.toStyledString().c_str()), 0);
    char buff[128];
    int n = recv(sockfd, buff, 127, 0);
    if (n <= 0)
    {
        cout << "ser close" << endl;
        return;
    }

    Json::Value set;
    Json::Reader Read;
    if (!Read.parse(buff, set))
    {
        cout << "json 无法解析" << endl;
        return;
    }

    string s = set["status"].asString();
    if (s.compare("OK") != 0)
    {
        cout << "取消失败" << endl;
        return;
    }

    cout<<"取消成功"<<endl;
    return;
}
void TcpClient::Run()
{
    while (runing)
    {
        Print_info();
        switch (op_type)
        {
        case DL:
            User_Login();
            break;
        case ZC:
            User_Register();
            break;
        case CKYY:
            Show_Ticket();
            break;
        case YD:
            Yd_Ticket();
            break;
        case WDYY:
            Check_myticket();
            break;
        case QXYY:
            Cancle_YD();
            break;
        case TC:
            runing = false;
            cout<<"退出成功"<<endl;
            break;
        default:
            cout << "无效操作" << endl;
            break;
        }
    }
}

void TcpClient::Print_info()
{
    if (!login_status)
    {
        cout << "--------用户名：游客--------状态：未登录--------" << endl;
        cout << " 1 注册    2  登陆   3 退出" << endl;
        cout << "---------------------------------------------" << endl;
        cout << "请输入要执行的操作序号：" << endl;
        cin >> op_type;
        if (op_type == 3)
        {
            op_type = TC;
        }
    }
    else
    {
        cout << "--------用户名：" << usertel << "--------状态：已登陆--------" << endl;
        cout << "1 查看可预约的信息    2  预定  " << endl;
        cout << "3 查看我的预约       4 取消预约" << endl;
        cout << " 5 退出" << endl;
        cout << "请输入要执行的操作序号：" << endl;
        cin >> op_type;
        op_type = op_type + 2;
    }
}

int main()
{
    TcpClient cli;
    if (!cli.Socket_Init())
    {
        exit(1);
    }
    cli.Run();
}