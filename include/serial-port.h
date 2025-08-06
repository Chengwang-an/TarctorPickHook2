
#ifndef SERIAL_PORT_H_
#define SERIAL_PORT_H_


#include "libserialport/libserialport.h"
#include "mydef.h"
#include "parser.h"

namespace SerialportName 
{
	
	using parser_fp_t = std::function<int(void*, uint8_t*, uint16_t)>;

	
	class Serialport 
	{
	public:
		Serialport(uv_loop_t* loop, const char* name, int buadrate, int bits, sp_parity parity, int stopbits, sp_flowcontrol flowcontrol = SP_FLOWCONTROL_NONE);
		~Serialport();

		void open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize);

		void close();

		void settimer(uint64_t ms);

		void setque(ConcurrentQueue<shared_ptr<uint8_t[]>>* que);

		void setpkg(void* pkg);

		void setfun(parser_fp_t fun);

		static int check(enum sp_return result);
		
		shared_ptr<uint8_t[]> wptr;
		uint16_t wbuf_size;
		ConcurrentQueue<std::shared_ptr<uint8_t[]>>* que_c = nullptr;



		uint8_t* rbuf;
		uint16_t rbuf_size;
		void* pkg_c = nullptr;
		parser_fp_t fun_c;



		int ret = 0;
		sp_port_config* port_config;
		sp_port* port;

		uv_loop_t* myloop = nullptr;
		uv_timer_t* timer;


		static void timer_cb(uv_timer_t* handle);

		std::mutex mtx_close;

		uint64_t timer_interv;

#ifdef _WIN32
		
		int writer_running = 1;
		std::unique_ptr<std::thread> writer_thread;
		std::mutex* mtx_c = nullptr;
		std::condition_variable* cv_c = nullptr;
		void writer();

		void set_mtx_c(std::mutex* mtx);

		void set_cv_c(std::condition_variable* cv);

		int reader_running = 1;
		std::unique_ptr<std::thread> reader_thread;
		std::mutex mtx_c2;
		std::condition_variable cv_c2;
		void reader();

		
#elif defined(__linux__)

		int fd;
		uv_poll_t* wpoll;
		static void poll_w_cb(uv_poll_t* handle, int status, int events);
		uv_poll_t* rpoll;
		static void poll_r_cb(uv_poll_t* handle, int status, int events);

#endif

	};
}





#endif // !SERIALPORT_H_

