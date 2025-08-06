// TarctorPickHook2.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>


#include "include/serial-port.h"
#include "include/tcp-client.h"
#include "include/avstream-server.h"
#include "include/http-ws-server.h"



int main()
{
    shared_ptr<GlobalmsgName::GMsg> gmsg = GlobalmsgName::GMsg::getInstance();

    
    uv_loop_t* myloop;
    myloop = uv_default_loop();

    
    //encoder
    // 01 03 00 01 00 02 95 CB 
    // 01 06 00 03 00 0F 39 CE set 
    SerialportName::Serialport sp1(myloop, "COM8", 19200, 8, SP_PARITY_EVEN, 1);
    sp1.setfun(ParserName::coder_parser);
    sp1.settimer(50);
    sp1.setpkg(&gmsg->epkg);
    sp1.setque(&gmsg->encode_que);
    sp1.set_cv_c(&gmsg->encode_que_cv);
    sp1.set_mtx_c(&gmsg->encode_que_mtx);
    uint8_t msg1[] = { 0x01,0x03,0x00,0x01,0x00,0x02,0x95,0xCB };
    sp1.open(msg1, 8, 9);
    //TOF
    // 01 03 00 00 00 02 C4 0B 
    SerialportName::Serialport sp2(myloop, "COM11", 115200, 8, SP_PARITY_NONE, 1);
    sp2.setfun(ParserName::tof_parser);
    sp2.settimer(50);
    sp2.setpkg(&gmsg->tpkg);
    sp2.setque(&gmsg->tof_que);
    sp2.set_cv_c(&gmsg->tof_que_cv);
    sp2.set_mtx_c(&gmsg->tof_que_mtx);
    uint8_t msg2[] = { 0x01,0x03,0x00,0x00,0x00,0x02,0xC4,0x0B };
    sp2.open(msg2, 8, 9);
    
    //io control
    TcpclientName::Tcpclient2 io_tcp(myloop, "192.168.1.12", 8801);
    io_tcp.settimer(60000);
    io_tcp.setque(&gmsg->control_que);
    uint8_t msg3[] = { 0x01};
    io_tcp.open(msg3, 1, 13);
    
    //radar
    //01 03 01 06 00 04 A5 F4
    TcpclientName::Tcpclient radar_tcp(myloop, "192.168.1.12", 8802);
    radar_tcp.settimer(500);
    radar_tcp.setfun(ParserName::radar_parser);
    radar_tcp.setpkg(&gmsg->rpkg);
    uint8_t msg4[] = { 0x01,0x03,0x01,0x06,0x00,0x04,0xA5,0xF4 };
    radar_tcp.open(msg4, 8, 13);
    

    //battery
    //TcpclientName::Tcpclient tc1(myloop, "192.168.1.12", 8803);

    
    WserverName::Wserver wsserver(myloop, 2547, &io_tcp);
    
    std::thread ws_thread(&WserverName::Wserver::server_run, &wsserver);
    
    AvstreamServerName::AvstreamServer avserver;
    //avserver.run();
    std::thread av_thread(&AvstreamServerName::AvstreamServer::run, &avserver);
    

    uv_run(myloop, UV_RUN_DEFAULT);

    wsserver.serverinterrupted = 1;
    avserver.serverinterrupted = 1;

    ws_thread.join();
    av_thread.join();

    uv_loop_close(myloop);
 

    return 0;
}

// 运行程序: Ctrl + F5 或调试 >“开始执行(不调试)”菜单
// 调试程序: F5 或调试 >“开始调试”菜单

// 入门使用技巧: 
//   1. 使用解决方案资源管理器窗口添加/管理文件
//   2. 使用团队资源管理器窗口连接到源代码管理
//   3. 使用输出窗口查看生成输出和其他消息
//   4. 使用错误列表窗口查看错误
//   5. 转到“项目”>“添加新项”以创建新的代码文件，或转到“项目”>“添加现有项”以将现有代码文件添加到项目
//   6. 将来，若要再次打开此项目，请转到“文件”>“打开”>“项目”并选择 .sln 文件
