

#ifndef HTTP_WS_SERVER_H_
#define HTTP_WS_SERVER_H_

#include "mydef.h"
#include "concurrentqueue/concurrentqueue.h"
#include "tcp-client.h"
#include "my-error.h"

#define buffer_size 1024

namespace WserverName
{
	
	//const struct lws_http_mount mount0 = {
		/* .mount_next */		//NULL,		/* linked-list "next" */
		/* .mountpoint */		//"/",		/* mountpoint URL */
		/* .origin */			//NULL,	/* protocol */
		/* .def */			//NULL,
		/* .protocol */			//"http",
		/* .cgienv */			//NULL,
		/* .extra_mimetypes */		//NULL,
		/* .interpret */		//NULL,
		/* .cgi_timeout */		//0,
		/* .cache_max_age */		//0,
		/* .auth_mask */		//0,
		/* .cache_reusable */		//0,
		/* .cache_revalidate */		//0,
		/* .cache_intermediaries */	//0,
		/* .origin_protocol */		//LWSMPRO_CALLBACK, /* dynamic */
		/* .mountpoint_len */		//1,		/* char count */
		/* .basic_auth_login_file */	//NULL,
	//};

	

	constexpr size_t w_rx_buffer_size = 1024;


	void ObtainTimeStamp(char timestr[], size_t timestr_size);
	

	struct ws_session_ele
	{
		uint8_t buf[LWS_PRE + buffer_size];
	};

	struct ws_session_sor
	{
		uint8_t buf[LWS_PRE + buffer_size];
	};

	struct ws_session_act
	{
		list<JsonErrorName::JsonError>* errlist = nullptr;
 		uint8_t buf[LWS_PRE + buffer_size];
	};

	struct ws_session_sig
	{
		uint64_t id;
		lws* wsi;
		const lws_protocols* protocol;
		uint8_t buf[LWS_PRE + buffer_size];
		json client_json;
		json server_json;
	};

	using ws_sig_map = unordered_map<uint64_t, ws_session_sig*>;

	int mapadd(WserverName::ws_sig_map* map, WserverName::ws_session_sig* sess);

	shared_ptr<uint8_t[]> make_msg(std::initializer_list<uint8_t> list); 


	class Wserver 
	{
	public:

		

		Wserver(uv_loop_t* loop, int port, TcpclientName::Tcpclient2* pss);
		~Wserver();

		void server_run();

		int serverinterrupted = 0;

		static uint64_t id_next;

		static ws_sig_map* client_map;

		//shared_ptr<GlobalmsgName::GMsg> gmsg;
	private:
		
		lws_protocols* protocols;

		lws_context* context;

		//const lws_http_mount* mount_http;

		const lws_http_mount* mount_ws;

		static int callback_ws_ele(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len);
		static int callback_ws_sor(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len);
		static int callback_ws_act(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len);
		static int callback_ws_sig(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len);


	};




	



}



#endif // !HTTP_WS_SERVER_H_


