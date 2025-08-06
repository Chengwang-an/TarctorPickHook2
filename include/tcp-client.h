
#ifndef TCP_CLIENT_H_
#define TCP_CLIENT_H_

#include "mydef.h"


namespace TcpclientName 
{
#undef ssize_t
    using parser_fp_t = std::function<int(void*, uint8_t*, uint16_t)>;



	class Tcpclient
	{

	public:

		Tcpclient(uv_loop_t* loop, const char* ip, int port);
		~Tcpclient();


        int open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize);
        
        int close();

        void settimer(uint64_t ms);

        void setpkg(void* pkg);

        void setfun(parser_fp_t fun);

        static void on_connect_cb(uv_connect_t* req, int status);

        static void alloc_buff_cb(uv_handle_t* client, size_t suggested_size, uv_buf_t* buf);
        
        static void read_cb(uv_stream_t* client, ssize_t nread, const uv_buf_t* buf);

        static void timer_cb(uv_timer_t* handle);

        static void write_cb(uv_write_t* req, int status);
        
        static void on_shutdown_cb(uv_shutdown_t* req, int status);
        
        
       


        string* ip;
        int tcp_port;
        sockaddr_in* addr;

        uv_tcp_t* tcp_client;
        
        uv_buf_t wbuf;

        void* pkg_c = nullptr;

        parser_fp_t fun_c;

        uint64_t timer_interv;

        uv_timer_t* timer;
        
        uv_loop_t* myloop = nullptr;
	};
    
    struct write_buf_t
    {
        uv_buf_t buf;
        shared_ptr<uint8_t[]> dp;
    };
   
   
    class Tcpclient2
	{

	public:

		Tcpclient2(uv_loop_t* loop, const char* ip, int port);
		~Tcpclient2();

        int open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize);
        
        int close();

        void settimer(uint64_t ms);

        void setque(ConcurrentQueue<shared_ptr<uint8_t[]>>* que);

        void setpkg(void* pkg);

        void setfun(parser_fp_t fun);

        static void on_connect_cb(uv_connect_t* req, int status);

        static void alloc_buff_cb(uv_handle_t* client, size_t suggested_size, uv_buf_t* buf);

        static void read_cb(uv_stream_t* client, ssize_t nread, const uv_buf_t* buf);

        static void timer_cb(uv_timer_t* handle);

        static void write_cb(uv_write_t* req, int status);
        
        static void on_shutdown_cb(uv_shutdown_t* req, int status);
        
        static void async_cb(uv_async_t* handle);


        string* ip;
        int tcp_port;
        sockaddr_in* addr;

        uv_tcp_t* tcp_client;
        
        ConcurrentQueue<shared_ptr<uint8_t[]>>* que_c;

        uv_buf_t wbuf;

        void* pkg_c = nullptr;

        parser_fp_t fun_c;

        uint64_t timer_interv;

        uv_timer_t* timer;
       
        uv_async_t* async;

        
        uv_loop_t* myloop = nullptr;
	};
    
}
#endif // !TCP_CLIENT_H_

