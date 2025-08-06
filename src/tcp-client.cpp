



#include "tcp-client.h"


TcpclientName::Tcpclient::Tcpclient(uv_loop_t* loop, const char* ip, int port)
{
    this->myloop = loop;

    this->ip = new string(ip);
    this->tcp_port = port;
    this->addr = new sockaddr_in;
    uv_ip4_addr(ip, port, this->addr);

    this->fun_c = [](void*, uint8_t*, uint16_t)->int {return 0; };

}

TcpclientName::Tcpclient::~Tcpclient()
{
    delete this->ip;
    delete this->addr;
}


int TcpclientName::Tcpclient::open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize)
{
    
    this->tcp_client = (uv_tcp_t*)malloc(sizeof(uv_tcp_t));
    this->tcp_client->data = (void*)this;
    uv_tcp_init(this->myloop, this->tcp_client);

    char* wbufbase = new char[wbufsize];
    memcpy(wbufbase, writedata, wbufsize);
    this->wbuf = uv_buf_init(wbufbase, wbufsize);

    uv_connect_t* tcp_client_connect = (uv_connect_t*)malloc(sizeof(uv_connect_t));
    tcp_client_connect->data = (void*)this;
    int ret = uv_tcp_connect(tcp_client_connect, this->tcp_client, (const struct sockaddr*)this->addr, on_connect_cb);
    if (ret < 0) 
    {
        fprintf(stderr, "connect submit failed %s\n", uv_strerror(ret));
        return ret;
    }
    
    return 0;
}


int TcpclientName::Tcpclient::close()
{
    uv_timer_stop(this->timer);
    uv_read_stop((uv_stream_t*)this->tcp_client);
    
    uv_shutdown_t* shutdown_req = (uv_shutdown_t*)malloc(sizeof(uv_shutdown_t));
    shutdown_req->data = (void*)this;
    uv_shutdown(shutdown_req, (uv_stream_t*)this->tcp_client, on_shutdown_cb);

    
    return 0;
}

void TcpclientName::Tcpclient::settimer(uint64_t ms) 
{
    this->timer_interv = ms;
}

void TcpclientName::Tcpclient::setpkg(void* pkg) 
{
    this->pkg_c = pkg;
}

void TcpclientName::Tcpclient::setfun(parser_fp_t fun) 
{
    this->fun_c = fun;
}


void TcpclientName::Tcpclient::on_connect_cb(uv_connect_t* req, int status)
{
    
    if (status < 0) 
    {
        auto sptr = (Tcpclient*)req->handle->data;
        fprintf(stderr, "connect fail %s\n", uv_strerror(status));
        uv_close((uv_handle_t*)req->handle, NULL);
        free(req->handle);
        
        delete[] sptr->wbuf.base;

        return;
    }
    else 
    {
        auto sptr = (Tcpclient*)req->handle->data;
       
        sptr->timer = (uv_timer_t*)malloc(sizeof(uv_timer_t));
        sptr->timer->data = sptr;
        uv_timer_init(sptr->myloop, sptr->timer);



        uv_read_start((uv_stream_t*)req->handle, alloc_buff_cb, read_cb);
        uv_timer_start(sptr->timer, timer_cb, 1000, sptr->timer_interv);

        
    }
    free(req);
}



void TcpclientName::Tcpclient::alloc_buff_cb(uv_handle_t* client, size_t suggested_size, uv_buf_t* buf)
{
    auto sptr = (Tcpclient*)client->data;
    buf->base = new char[suggested_size]; 
    buf->len = suggested_size;
    //memset(buf->base, 0, buf->len);
}

void TcpclientName::Tcpclient::read_cb(uv_stream_t* client, ssize_t nread, const uv_buf_t* buf)
{
    if (nread > 0) 
    {
        auto sptr = ((Tcpclient*)client->data);
        sptr->fun_c(sptr->pkg_c, (uint8_t*)buf->base, nread);
    }
    else if(nread < 0)
    {
        if (nread != UV_EOF)
            fprintf(stderr, "Read error %s\n", uv_err_name(nread));
        //uv_close((uv_handle_t*)client, NULL);
        return;
    }
    delete[] buf->base;
}


void TcpclientName::Tcpclient::timer_cb(uv_timer_t* handle)
{
    auto sptr = (Tcpclient*)handle->data;
    auto tptr = (uv_stream_t*)sptr->tcp_client;
    uv_write_t* req = (uv_write_t*)malloc(sizeof(uv_write_t));
    if (uv_is_writable(tptr))
    {

        uv_write(req, tptr, &sptr->wbuf, 1, write_cb);
    }
    else
    {
        cout << "client is occupied" << endl;
    }
    return;
}

void TcpclientName::Tcpclient::write_cb(uv_write_t* req, int status)
{
    if (status < 0) 
    {
        fprintf(stderr, "Write error %s\n", uv_strerror(status));
    }
    free(req);
    return;
}


void TcpclientName::Tcpclient::on_shutdown_cb(uv_shutdown_t* req, int status) 
{

    if (status < 0) 
    {
        fprintf(stderr, "send FIN error %s\n", uv_strerror(status));
        
    }
    auto sptr = (Tcpclient*)req->data;
    uv_close((uv_handle_t*)sptr->timer, NULL);
    uv_close((uv_handle_t*)sptr->tcp_client, NULL);

    free(sptr->timer);
    free(sptr->tcp_client);

    delete[] sptr->wbuf.base;

    printf("Shutdown completed\n");
    free(req);

    return;
}



//---------------------------------------------------------

TcpclientName::Tcpclient2::Tcpclient2(uv_loop_t* loop, const char* ip, int port)
{
    this->myloop = loop;

    this->ip = new string(ip);
    this->tcp_port = port;
    this->addr = new sockaddr_in;

    uv_ip4_addr(ip, port, this->addr);

    this->fun_c = [](void*, uint8_t*, uint16_t)->int {return 0; };

    this->async = (uv_async_t*)malloc(sizeof(uv_async_t));
    this->async->data = this;
    uv_async_init(myloop, async, async_cb);

}

TcpclientName::Tcpclient2::~Tcpclient2()
{
    delete this->ip;
    delete this->addr;
    free(async);
}


int TcpclientName::Tcpclient2::open(uint8_t writedata[], uint16_t wbufsize, uint16_t rbufsize) 
{
    this->tcp_client = (uv_tcp_t*)malloc(sizeof(uv_tcp_t));
    this->tcp_client->data = (void*)this;
    uv_tcp_init(this->myloop, this->tcp_client);

    char* wbufbase = new char[wbufsize];
    memcpy(wbufbase, writedata, wbufsize);
    this->wbuf = uv_buf_init(wbufbase, wbufsize);


    uv_connect_t* tcp_client_connect = (uv_connect_t*)malloc(sizeof(uv_connect_t));
    tcp_client_connect->data = (void*)this;

    int ret = uv_tcp_connect(tcp_client_connect, this->tcp_client, (const struct sockaddr*)this->addr, on_connect_cb);
    
    if (ret < 0)
    {
        fprintf(stderr, "connect submit failed %s\n", uv_strerror(ret));
        return ret;
    }

    return 0;
}


int TcpclientName::Tcpclient2::close()
{
    uv_timer_stop(this->timer);
    uv_read_stop((uv_stream_t*)this->tcp_client);
    
    uv_shutdown_t* shutdown_req = (uv_shutdown_t*)malloc(sizeof(uv_shutdown_t));
    shutdown_req->data = (void*)this;
    uv_shutdown(shutdown_req, (uv_stream_t*)this->tcp_client, on_shutdown_cb);

    return 0;
}


void TcpclientName::Tcpclient2::settimer(uint64_t ms) 
{
    this->timer_interv = ms;
}

void TcpclientName::Tcpclient2::setque(ConcurrentQueue<shared_ptr<uint8_t[]>>* que)
{
    this->que_c = que;
}

void TcpclientName::Tcpclient2::setpkg(void* pkg)
{
    this->pkg_c = pkg;
}

void TcpclientName::Tcpclient2::setfun(parser_fp_t fun)
{
    this->fun_c = fun;
}


void TcpclientName::Tcpclient2::on_connect_cb(uv_connect_t* req, int status)
{
    if (status < 0)
    {
        auto sptr = (Tcpclient2*)req->handle->data;
        fprintf(stderr, "connect fail %s\n", uv_strerror(status));
        uv_close((uv_handle_t*)req->handle, NULL);
        free(req->handle);

        delete[] sptr->wbuf.base;

        return;
    }
    else
    {
        auto sptr = (Tcpclient2*)req->handle->data;

        sptr->timer = (uv_timer_t*)malloc(sizeof(uv_timer_t));
        sptr->timer->data = sptr;
        uv_timer_init(sptr->myloop, sptr->timer);
        
        uv_read_start((uv_stream_t*)req->handle, alloc_buff_cb, read_cb);
        uv_timer_start(sptr->timer, timer_cb, 1000, sptr->timer_interv);


    }
    free(req);

}

void TcpclientName::Tcpclient2::alloc_buff_cb(uv_handle_t* client, size_t suggested_size, uv_buf_t* buf)
{
    auto sptr = (Tcpclient2*)client->data;
    buf->base = new char[suggested_size];
    buf->len = suggested_size;
    //memset(buf->base, 0, buf->len);
}

void TcpclientName::Tcpclient2::read_cb(uv_stream_t* client, ssize_t nread, const uv_buf_t* buf)
{
    if (nread >= 0)
    {
        //auto sptr = ((Tcpclient2*)client->data);
        //sptr->fun_c(sptr->pkg_c, (uint8_t*)buf->base, buf->len);
        auto sptr = ((Tcpclient2*)client->data);
        
        uv_async_send(sptr->async);
        //cout << "io sucess:"<< nread << endl;
    }
    else if (nread < 0)
    {
        if (nread != UV_EOF)
            fprintf(stderr, "Read error %s\n", uv_err_name(nread));
        //uv_close((uv_handle_t*)client, NULL);
        return;
    }
    delete[] buf->base;
}

void TcpclientName::Tcpclient2::timer_cb(uv_timer_t* handle)
{
    auto sptr = (Tcpclient2*)handle->data;
    auto tptr = (uv_stream_t*)sptr->tcp_client;
    uv_write_t* req = (uv_write_t*)malloc(sizeof(uv_write_t));
    if (uv_is_writable(tptr))
    {

        uv_write(req, tptr, &sptr->wbuf, 1, write_cb);
    }
    else
    {
        cout << "client is occupied" << endl;
    }
    return;
}

void TcpclientName::Tcpclient2::write_cb(uv_write_t* req, int status)
{
    if (status < 0)
    {
        fprintf(stderr, "Write error %s\n", uv_strerror(status));
    }

    free(req);
    return;
}


void TcpclientName::Tcpclient2::on_shutdown_cb(uv_shutdown_t* req, int status)
{
    if (status < 0)
    {
        fprintf(stderr, "send FIN error %s\n", uv_strerror(status));

    }
    auto sptr = (Tcpclient2*)req->data;
    uv_close((uv_handle_t*)sptr->timer, NULL);
    uv_close((uv_handle_t*)sptr->async, NULL);
    uv_close((uv_handle_t*)sptr->tcp_client, NULL);

    free(sptr->timer);
    
    free(sptr->tcp_client);

    delete[] sptr->wbuf.base;

    printf("Shutdown completed\n");
    free(req);

    return;
}

void TcpclientName::Tcpclient2::async_cb(uv_async_t* handle) 
{
    auto sptr = (Tcpclient2*)handle->data;
    
    write_buf_t* buf = new write_buf_t;
    if (sptr->que_c->try_dequeue(buf->dp))
    {
        
        buf->buf = uv_buf_init((char*)(buf->dp.get()), 10);
        uv_write_t* req = (uv_write_t*)malloc(sizeof(uv_write_t));
        req->data = buf;


        uv_write(req, (uv_stream_t*)sptr->tcp_client, &buf->buf, 1, [](uv_write_t* req, int status) {

            delete (write_buf_t*)req->data;
            free(req);
            });

        //cout << "write ret:" << ret << endl;

    }
    else
    {
        delete buf;
    }

}