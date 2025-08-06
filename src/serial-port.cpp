
#include "serial-port.h"



SerialportName::Serialport::Serialport(uv_loop_t* loop, const char* name, int buadrate, int bits, sp_parity parity, int stopbits, sp_flowcontrol flowcontrol)
{
	
	this->myloop = loop;

	check(sp_get_port_by_name(name, &port));
	sp_new_config(&port_config);
	check(sp_set_config_baudrate(this->port_config, buadrate));
	check(sp_set_config_bits(this->port_config, bits));
	check(sp_set_config_parity(this->port_config, parity));
	check(sp_set_config_stopbits(this->port_config, stopbits));
	check(sp_set_config_flowcontrol(this->port_config, flowcontrol));
	cout << "Setting port to " << buadrate << " " << bits << " ";
	switch (parity)
	{
	case SP_PARITY_INVALID:
		cout << "INVALID ";
		break;
	case SP_PARITY_NONE:
		cout << "NONE ";
		break;
	case SP_PARITY_ODD:
		cout << "ODD ";
		break;
	case SP_PARITY_EVEN:
		cout << "EVEN ";
		break;
	case SP_PARITY_MARK:
		cout << "MARK ";
		break;
	case SP_PARITY_SPACE:
		cout << "SPACE ";
		break;
	default:
		break;
	}
	cout << stopbits << ", no flow control" << endl;

}

SerialportName::Serialport::~Serialport()
{
	sp_free_config(this->port_config);
}

void SerialportName::Serialport::open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize)
{
	
	this->wptr = std::shared_ptr<uint8_t[]>(new uint8_t[wbufsize], std::default_delete<uint8_t[]>());
	memcpy(wptr.get(), writedata, wbufsize);



	this->rbuf = new uint8_t[rbufsize];
	memset(this->rbuf, 0, rbufsize);


	this->wbuf_size = wbufsize;
	this->rbuf_size = rbufsize;

	ret = sp_open(this->port, SP_MODE_READ_WRITE);
	//check(sp_open(*this->portptr, SP_MODE_READ_WRITE));
	check(sp_set_config(this->port, this->port_config));


	this->timer = new uv_timer_t;
	uv_timer_init(this->myloop, this->timer);
	this->timer->data = (void*)this;
	uv_timer_start(this->timer, timer_cb, 100, timer_interv);

#ifdef _WIN32
	
	writer_thread = std::make_unique<std::thread>(&Serialport::writer, this);
	reader_thread = std::make_unique<std::thread>(&Serialport::reader, this);
	
#elif defined(__linux__)

	ret = sp_get_port_handle(this->port, &fd);
	if (ret == SP_OK)
	{
		this->wpoll = (uv_poll_t*)malloc(sizeof(uv_poll_t));
		uv_poll_init(this->myloop, this->wpoll, fd);
		this->wpoll->data = this;
		uv_poll_start(this->wpoll, UV_WRITABLE, poll_w_cb);

		this->rpoll = (uv_poll_t*)malloc(sizeof(uv_poll_t));
		uv_poll_init(this->myloop, this->rpoll, fd);
		this->rpoll->data = this;
		uv_poll_start(this->rpoll, UV_READABLE, poll_r_cb);

	}

#endif 

	
}

void SerialportName::Serialport::close()
{
	std::unique_lock wlock(mtx_close);
	this->writer_running = 0;
	this->reader_running = 0;
	uv_timer_stop(this->timer);
	
	uv_close((uv_handle_t*)this->timer, NULL);
	free(this->timer);
	wlock.unlock();
#ifdef _WIN32
	
	if (this->writer_thread->joinable())
	{
		this->writer_thread->join();
	}
	if (this->reader_thread->joinable())
	{
		this->reader_thread->join();
	}
#elif defined(__linux__)
	
	uv_poll_stop(this->wpoll);
	free(this->poll)
	
	uv_poll_stop(this->rpoll);
	free(this->poll)

#endif 	
	sp_close(this->port);
	sp_free_port(this->port);

	
	delete[] rbuf;

}

void SerialportName::Serialport::timer_cb(uv_timer_t* handle)
{
	auto ptr_c = ((Serialport*)(handle->data));
	ptr_c->wptr.get();

	shared_ptr<uint8_t[]> msg = std::shared_ptr<uint8_t[]>(new uint8_t[ptr_c->wbuf_size], std::default_delete<uint8_t[]>());
	std::memcpy(msg.get(), ptr_c->wptr.get(), ptr_c->wbuf_size);

	ptr_c->que_c->enqueue(msg);
	ptr_c->cv_c->notify_all();

}
void SerialportName::Serialport::settimer(uint64_t ms)
{
	timer_interv = ms;
}

void SerialportName::Serialport::setpkg(void* pkg)
{
	pkg_c = pkg;
}

void SerialportName::Serialport::setfun(parser_fp_t fun)
{
	fun_c = fun;
}

void SerialportName::Serialport::setque(ConcurrentQueue<shared_ptr<uint8_t[]>>* que)
{
	que_c = que;
}

#ifdef _WIN32
void SerialportName::Serialport::set_mtx_c(std::mutex* mtx) 
{
	mtx_c = mtx;
}

void SerialportName::Serialport::set_cv_c(std::condition_variable* cv) 
{
	cv_c = cv;
}

void SerialportName::Serialport::writer()
{
	while (writer_running)
	{
		shared_ptr<uint8_t[]> sptr;
		std::unique_lock wlock(*this->mtx_c);
		this->cv_c->wait(wlock, [this, &sptr]{ return this->que_c->try_dequeue(sptr);});
		
		int n = sp_nonblocking_write(this->port, sptr.get(), this->wbuf_size);
		if (n == 8) 
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
			cv_c2.notify_all();
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}
	cout << "writer thread exit" << endl;
}


void SerialportName::Serialport::reader()
{
	while (reader_running)
	{
		std::unique_lock rlock(this->mtx_c2);
		cv_c2.wait(rlock);
		int n = sp_nonblocking_read(this->port, this->rbuf, this->rbuf_size);
		fun_c(pkg_c, this->rbuf, this->rbuf_size);

	}
	cout << "read thread exit" << endl;
}






#endif

#ifdef __linux__
void SerialportName::Serialport::poll_w_cb(uv_poll_t* handle, int status, int events)
{
	if (status < 0) {
		// 发生 libuv 层错误
		cout << "poll_w_cb error: " << uv_strerror(status) << endl;
		return;
	}
	if (events & UV_WRITABLE) {
		// 处理可读事件
		auto s1 = ((Serialport*)(handle->data));
		shared_ptr<uint8_t> sptr;
		if (s1->que_c.try_dequeue(sptr)) 
		{
			int ret = sp_nonblocking_read(s1->port, sptr.get(), sptr->wbuf_size);
		}
	}
	return;
}

void SerialportName::Serialport::poll_r_cb(uv_poll_t* handle, int status, int events)
{
	if (status < 0) {
		// 发生 libuv 层错误
		cout << "poll_r_cb error: " << uv_strerror(status) << endl;
		return;
	}
	if (events & UV_READABLE) {
		// 处理可读事件
		auto s1 = ((Serialport*)(handle->data));
		int ret = sp_nonblocking_read(s1->port, s1->rbuf, s1->rbuf_size);
		s1->fun_c(s1->pkg_c, s1->rbuf, s1->rbuf_size);
	}
	return;
}

#endif


int SerialportName::Serialport::check(enum sp_return result)
{
	int error_code;
	char* error_message;

	switch (result) {


	case SP_ERR_ARG:

		printf("Error: Invalid argument.\n");

	case SP_ERR_FAIL:

		error_code = sp_last_error_code();
		error_message = sp_last_error_message();
		printf("Error: Failed: OS error code: %d, message: '%s'\n",
			error_code, error_message);
		sp_free_error_message(error_message);

	case SP_ERR_SUPP:
		
		printf("Error: Not supported.\n");

	case SP_ERR_MEM:

		printf("A memory allocation failed.\n");

	case SP_OK:
	default:
		
		printf("Operation succeeded.\n");

		return result;
	}
}