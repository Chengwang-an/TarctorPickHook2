

#include "http-ws-server.h"

uint64_t WserverName::Wserver::id_next = 1;
WserverName::ws_sig_map* WserverName::Wserver::client_map = new ws_sig_map;

WserverName::Wserver::Wserver(uv_loop_t* loop, int port, TcpclientName::Tcpclient2* pss)
{
    
    
	//mount set
	this->mount_ws = new lws_http_mount{ NULL,"/ws",NULL,NULL,NULL,NULL,0,0,0,0,0,0,0,LWSMPRO_CALLBACK,3,NULL };
   
	//protocols set
    this->protocols = new lws_protocols[]
    {
        {"ws_connect_ele",Wserver::callback_ws_ele,sizeof(ws_session_ele),w_rx_buffer_size,0,NULL,0},

        {"ws_connect_sor",Wserver::callback_ws_sor,sizeof(ws_session_sor),w_rx_buffer_size,0,NULL,0},

        {"ws_connect_act",Wserver::callback_ws_act,sizeof(ws_session_act),w_rx_buffer_size,0,(void*)pss->async,0},

        {"ws_connect_sig",Wserver::callback_ws_sig,sizeof(ws_session_sig),w_rx_buffer_size,0,(void*)Wserver::client_map,0},
        
        LWS_PROTOCOL_LIST_TERM
    };

    //context set
    lws_context_creation_info creatinfo;
    memset(&creatinfo, 0, sizeof(creatinfo));
    creatinfo.port = port;

    creatinfo.protocols = this->protocols;

    creatinfo.mounts = this->mount_ws;

    creatinfo.error_document_404 = "/404.html";
    
    //creatinfo.options = LWS_SERVER_OPTION_HTTP_HEADERS_SECURITY_BEST_PRACTICES_ENFORCE;
    
    creatinfo.options = LWS_SERVER_OPTION_LIBUV;

    //creatinfo.foreign_loops = (void**)&loop;
    this->context = lws_create_context(&creatinfo);

}


WserverName::Wserver::~Wserver()
{
    delete Wserver::client_map;
    delete protocols;
    delete mount_ws;
    lws_context_destroy(this->context);
}



void WserverName::Wserver::server_run()
{
    while (!serverinterrupted)
    {
        lws_service(this->context, 0);
    }
    std::cout << "my ws server while exit" << std::endl;
}



int WserverName::Wserver::callback_ws_ele(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len)
{
    ws_session_ele* sess = (ws_session_ele*)user;

    switch (reason) {
    case LWS_CALLBACK_PROTOCOL_INIT:
    {
        break;
    }
    case LWS_CALLBACK_PROTOCOL_DESTROY:
    {
        break;
    }
    case LWS_CALLBACK_ESTABLISHED:
    {
        lws_set_timer_usecs(wsi, 1000000);
        break;
    }
    case LWS_CALLBACK_CLOSED:
    {

        break;
    }
    case LWS_CALLBACK_TIMER:
    {
        
        lws_callback_on_writable(wsi);

        lws_set_timer_usecs(wsi, 5000000);

        break;
    }
    case LWS_CALLBACK_SERVER_WRITEABLE:
    {
        char wstime[32];
        WserverName::ObtainTimeStamp(wstime, 32);
        json jspar;
        
        jspar["timestamp"] = wstime;

        if (1)
        {
            jspar["device"] = "electricity";
            jspar["data"]["device"]["equtemper"] = 70;
            jspar["data"]["device"]["equovertemper"] = 0;

            jspar["data"]["array"]["arrv"] = 40;
            jspar["data"]["array"]["arrc"] = 3.6;
            jspar["data"]["array"]["arrw"] = 330;
            jspar["data"]["array"]["arrstatev"] = rand();
            jspar["data"]["array"]["arrstategen"] = 0;



            jspar["data"]["load"]["loadv"] = 24;
            jspar["data"]["load"]["loadc"] = 2;
            jspar["data"]["load"]["loadw"] = 250;
            jspar["data"]["load"]["loadstateoutput"] = 1;


            jspar["data"]["battery"]["batv"] = rand();
            jspar["data"]["battery"]["batc"] = 3.3;
            jspar["data"]["battery"]["batperc"] = 56;
            jspar["data"]["battery"]["levelv"] = 24;
            jspar["data"]["battery"]["battemper"] = 80;
            jspar["data"]["battery"]["batstateoverv"] = rand();
            jspar["data"]["battery"]["batstatetemper"] = 0;
        }
        else
        {
            jspar["name"] = "electricity";
            jspar["state"] = 0;
            jspar["data"] = NULL;
        }
        std::string str = jspar.dump();

        //write buf and send ;
        memset(sess->buf, 0, LWS_PRE + buffer_size);
        uint8_t* p = sess->buf + LWS_PRE;
        size_t size = str.size();
        memcpy(p, str.c_str(), size);
        lws_write(wsi, p, size, LWS_WRITE_TEXT);
        
        break;
    }
    case LWS_CALLBACK_RECEIVE:
    {
        
        break;
    }
    default:
        break;
    }

    return 0;
}


int WserverName::Wserver::callback_ws_sor(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len)
{
    ws_session_sor* sess = (ws_session_sor*)user;

    switch (reason) {
    case LWS_CALLBACK_PROTOCOL_INIT:
    {
        break;
    }
    case LWS_CALLBACK_PROTOCOL_DESTROY:
    {
        break;
    }
    case LWS_CALLBACK_ESTABLISHED:
    {
        //char msg[] = "Websockets connection of sensor data is established.";
        //char buf[LWS_PRE + sizeof(msg)];

        //lws_snprintf(buf + LWS_PRE, sizeof(msg), msg);
        //lws_write(wsi, (uint8_t*)buf + LWS_PRE, sizeof(msg), LWS_WRITE_TEXT);

        lws_set_timer_usecs(wsi, 1000000);

        break;
    }
    case LWS_CALLBACK_CLOSED:
    {

        break;
    }
    case LWS_CALLBACK_TIMER:
    {

        lws_callback_on_writable(wsi);

        lws_set_timer_usecs(wsi, 100000);

        break;
    }
    case LWS_CALLBACK_SERVER_WRITEABLE:
    {
        char wstime[32];
        WserverName::ObtainTimeStamp(wstime, 32);
        json jspar;

        jspar["timestamp"] = wstime;

        auto ptr = GlobalmsgName::GMsg::getInstance();

        jspar["device"]["tof"] = { ptr->tpkg.state.load(),ptr->tpkg.dis.load(),ptr->tpkg.strength.load() };
        float move= (ptr->epkg.turns.load() * 360.0 + ptr->epkg.degs.load()) * 8.72664625e-3;
        jspar["device"]["encoders"] = { ptr->epkg.state.load(),move };
        jspar["device"]["radar"] = { ptr->rpkg.state.load(),ptr->rpkg.dis1.load(),ptr->rpkg.dis2.load(),ptr->rpkg.dis3.load(),ptr->rpkg.dis4.load() };
        jspar["device"]["pushrod"] = { ptr->ppkg.state.load(),ptr->ppkg.pos.load() };
       
        std::string str = jspar.dump();

        //write buf and send ;
        memset(sess->buf, 0, LWS_PRE + buffer_size);
        uint8_t* p = sess->buf + LWS_PRE;
        size_t size = str.size();
        memcpy(p, str.c_str(), size);
        lws_write(wsi, p, size, LWS_WRITE_TEXT);

        break;
    }
    case LWS_CALLBACK_RECEIVE:
    {

        break;
    }
    default:
        break;
    }

    return 0;
}


int WserverName::Wserver::callback_ws_act(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len)
{
    ws_session_act* sess = (ws_session_act*)user;

    switch (reason) {
    case LWS_CALLBACK_PROTOCOL_INIT:
    {
        break;
    }
    case LWS_CALLBACK_PROTOCOL_DESTROY:
    {
        break;
    }
    case LWS_CALLBACK_ESTABLISHED:
    {
        if (sess->errlist == nullptr) 
        {
            sess->errlist = new std::list<JsonErrorName::JsonError>();
        }
        break;
    }
    case LWS_CALLBACK_CLOSED:
    {
        if (sess->errlist != nullptr)
        {
            delete sess->errlist;
            sess->errlist = nullptr;
        }
        break;
    }
    case LWS_CALLBACK_TIMER:
    {

        //lws_callback_on_writable(wsi);

        
        auto ptr = GlobalmsgName::GMsg::getInstance();
        if (ptr->ppkg.state.load() == 1) 
        {
            std::shared_ptr<uint8_t[]> msg;
            msg = make_msg({ 0x01, 0x0F, 0x00, 0x00, 0x00, 0x04, 0x01, 0x00, 0x3E, 0x96 });
            ptr->control_que.enqueue(msg);
            ptr->ppkg.state.store(0);
            const lws_protocols* pl = lws_get_protocol(wsi);
            uv_async_send((uv_async_t*)pl->user);
        }

        break;
    }
    case LWS_CALLBACK_SERVER_WRITEABLE:
    {
        
        if (!sess->errlist->empty()) 
        {
            auto er = std::move(sess->errlist->front());
            cout << er._str << endl;
            memset(sess->buf, 0, LWS_PRE + buffer_size);
            uint8_t* p = sess->buf + LWS_PRE;
            size_t size = er._str.size();
            memcpy(p, er._str.c_str(), size);
            lws_write(wsi, p, size, LWS_WRITE_TEXT);
            sess->errlist->pop_front();
            if (!sess->errlist->empty())
            {
                lws_callback_on_writable(wsi);
            }
        }
        break;
    }
    case LWS_CALLBACK_RECEIVE:
    {
        cout << "len:" << len << endl;
        if (in == nullptr || len == 0) {
            cout << "Input buffer is empty or null." << endl;
            break;
        }
        json j;

        try {
            // ½âÎö JSON
            j = json::parse(reinterpret_cast<const char*>(in), reinterpret_cast<const char*>(in) + len);
        }
        catch (const json::parse_error& e) {
            std::cerr << "JSON parsing error: " << e.what() << " at byte " << e.byte << std::endl;

            sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::ParseError, string(e.what())));
            lws_callback_on_writable(wsi);

            break;
        }
        catch (const std::exception& e) {
            std::cerr << "Unexpected error: " << e.what() << std::endl;
            sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::OtherError, string(e.what())));
            lws_callback_on_writable(wsi);

            break;
        }

        cout << j.dump() << endl;

        if (!j.contains("device") || !j.contains("cmd") || !j.contains("par"))
        {
            sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::KeyError, string("Key error")));
            lws_callback_on_writable(wsi);
            break;
        }
        else
        {
            if (!j["device"].is_number_integer() || !j["cmd"].is_number_integer() || (!j["par"].is_number_integer() && !j["par"].is_array()))
            {
                sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::ValueTypeError, string("Value Type error")));
                lws_callback_on_writable(wsi);
                break;
            }
            else
            {
                //1:"tof",
                //2:"encoders",
                //3:"radar" ,
                //4:"pushrod",
                //5:"alarm"
                //6:"electricity" 
                int device = j["device"].get<int>();
                if (device > 6 || device < 1)
                {
                    sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::ValueRangeError, string("device Value Range error")));
                    lws_callback_on_writable(wsi);
                    break;
                }

                int cmd = j["cmd"].get<int>();
                if (cmd > 6 || cmd < 0)
                {
                    sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::ValueRangeError, string("cmd Value Range error")));
                    lws_callback_on_writable(wsi);
                    break;
                }

                auto ptr = GlobalmsgName::GMsg::getInstance();

                switch (device)
                {
                case 1://1:"tof",
                {
                    break;
                }
                case 2://2:"encoders",
                {
                    switch (cmd)
                    {
                    case 0:
                    {
                        break;
                    }
                    case 1:
                    {
                        std::shared_ptr<uint8_t[]> msg;
                        msg = make_msg({ 0x01,0x06,0x00,0x03,0x00,0x0F,0x39,0xCE });
                        ptr->encode_que.enqueue(msg);
                        ptr->encode_que_cv.notify_all();
                        break;
                    }
                    default:
                        break;
                    }
                }
                case 3://3:"radar" ,
                {
                    break;
                }
                case 4://4:"pushrod",
                {
                    const lws_protocols* pl = lws_get_protocol(wsi);
                    
                    switch (cmd)
                    {
                    case 0://close
                    {
                        std::shared_ptr<uint8_t[]> msg;
                        msg = make_msg({ 0x01, 0x0F, 0x00, 0x00, 0x00, 0x04, 0x01, 0x00, 0x3E, 0x96 });
                        ptr->control_que.enqueue(msg);
                        ptr->ppkg.state.store(0);
                        uv_async_send((uv_async_t*)pl->user);
                        break;
                    }
                    case 1://À­Éý
                    {
                        int pos = ptr->ppkg.pos.load();//um
                        if (!ptr->ppkg.state.load())
                        {
                            if (pos != 400000)
                            {
                                lws_set_timer_usecs(wsi, (lws_usec_t)((400000 - pos) * 100) + 10000);
                                std::shared_ptr<uint8_t[]> msg;
                                msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x1,0x07,0x7F,0x54 });
                                ptr->control_que.enqueue(msg);
                                ptr->ppkg.pos.store(400000);
                                ptr->ppkg.state.store(1);
                                uv_async_send((uv_async_t*)pl->user);
                            }
                        }
                        else
                        {
                            sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::RuntimeError, string("pushrod Runtime error")));
                            lws_callback_on_writable(wsi);
                        }
                        break;
                    }
                    case 2:
                    {
                        int pos = ptr->ppkg.pos.load();//um
                        if (!ptr->ppkg.state.load())
                        {
                            if (pos != 0)
                            {
                                lws_set_timer_usecs(wsi, (lws_usec_t)(pos * 100) + 10000);

                                std::shared_ptr<uint8_t[]> msg;
                                //msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x2,0x0D,0x00,0xE3,0x40 });
                                msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x1,0x0D,0xFF,0x53 });
                                ptr->control_que.enqueue(msg);
                                ptr->ppkg.pos.store(0);
                                ptr->ppkg.state.store(1);
                                uv_async_send((uv_async_t*)pl->user);
                            }

                        }
                        else
                        {
                            sess->errlist->push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::RuntimeError, string("pushrod Runtime error")));
                            lws_callback_on_writable(wsi);
                        }
                        break;
                    }
                    case 3:
                    {
                        /*
                        if (!ptr->ppkg.state.load())
                        {
                            int pos = ptr->ppkg.pos.load();//mm

                            int pdirect = j["par"][0];
                            uint64_t pmove = j["par"][1];
                            std::shared_ptr<uint8_t[]> msg;
                            if (pdirect == 1)
                            {
                                //msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x2,0x07,0x00,0xE5,0xE0 });
                                msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x2,0x07,0x7F,0x54 });
                            }
                            else if ((pdirect == -1))
                            {
                                //msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x2,0x0D,0x00,0xE3,0x40 });
                                msg = make_msg({ 0x01,0x0F,0x00,0x00,0x00,0x04,0x1,0x0D,0xFF,0x53 });
                            }

                            lws_set_timer_usecs(wsi, (lws_usec_t)(pmove * 100));

                            ptr->control_que.enqueue(msg);
                            int pos2 = pdirect > 0 ? pos + pmove : pos - pmove;
                            int pos3 = pos2 > 400000 ? 400000 : pos2;
                            int pos4 = pos3 < 0 ? 0 : pos3;
                            ptr->ppkg.pos.store(pos4);
                            ptr->ppkg.state.store(1);
                            uv_async_send((uv_async_t*)pl->user);
                        }
                        else
                        {
                            sess->errlist.push_back(JsonErrorName::JsonError(JsonErrorName::ErrorCode::RuntimeError, string("pushrod Runtime error")));
                            lws_callback_on_writable(wsi);
                        }
                        */
                        break;
                    }
                    default:
                        break;
                    }
                }
                case 5://5:"alarm"
                {
                    if (cmd == 0)
                    {
                        int par = j["par"].get<int>();
                        shared_ptr<uint8_t[]> msg;

                        if (par == 0)
                        {
                            //msg = make_msg({ 0x01,0x05,0x00,0x04,0x00,0x00,0x8C,0x0B });
                            msg = make_msg({ 0x01,0x0F,0x00,0x04,0x00,0x01,0x01,0x00,0xDF,0x57 });
                            ptr->control_que.enqueue(msg);
                            ptr->apkg.state.store(0);
                        }
                        else
                        {
                            msg = make_msg({ 0x01,0x0F,0x00,0x04,0x00,0x01,0x01,0x01,0x1E,0x97 });
                            ptr->control_que.enqueue(msg);
                            ptr->apkg.state.store(1);
                        }
                    }
                    const lws_protocols* pl = lws_get_protocol(wsi);
                    uv_async_send((uv_async_t*)pl->user);
                    break;
                }
                default:
                    break;
                }
            }
        }
        break;
    }
    default:
        break;
    }

    return 0;
}

int WserverName::Wserver::callback_ws_sig(lws* wsi, lws_callback_reasons reason, void* user, void* in, size_t len)
{
    ws_session_sig* sess = (ws_session_sig*)user;
    //ws_sig_map* map = (ws_sig_map*)sess->protocol->user;

    switch (reason)
    {
    case LWS_CALLBACK_PROTOCOL_INIT: 
    {
       
        break;
    }
    case LWS_CALLBACK_PROTOCOL_DESTROY: 
    {
        if (!Wserver::client_map->empty())
        {
            Wserver::client_map->clear();
        }
 
        break;
    }
    //case LWS_CALLBACK_WSI_CREATE:
    //    break;
    //case LWS_CALLBACK_WSI_DESTROY:
    //    break;
    case LWS_CALLBACK_ESTABLISHED:
    {
        sess->id = Wserver::id_next;
        sess->wsi = wsi;
        sess->protocol = lws_get_protocol(wsi);
        
        Wserver::client_map->insert(std::make_pair(Wserver::id_next, sess));


        Wserver::id_next++;

        break;
    }
    case LWS_CALLBACK_CLOSED:
    {
        Wserver::client_map->erase(sess->id);

        break;
    }
    case LWS_CALLBACK_RECEIVE: 
    {
        //char inbuff[100];
        //lws_snprintf(inbuff, len+1, (const char*)in);
        //cout << inbuff << endl;
        
        //json j = json::parse(reinterpret_cast<const char*>(in), reinterpret_cast<const char*>(in) + len);
        //cout << j.dump() << endl;
        
        //sess->client_json["id"] = sess->id;
        //cout << sess->client_json.dump() << endl;
        //auto ptr = GlobalmsgName::GMsg::getInstance();
        //ptr->sig_que.enqueue(sess->id);
        //ptr->sig_que_cv.notify_one();

        break;
    }
    case LWS_CALLBACK_SERVER_WRITEABLE:
    {
        /*
        
        json* j = &sess->server_json;
        cout << j->dump() << endl;

        memset(sess->buf, 0, LWS_PRE + buffer_size);
        uint8_t* p = &sess->buf[LWS_PRE];
        string str = j->dump();
        size_t size = str.size();
        memcpy(p, str.c_str(), size);
        lws_write(wsi, p, size, LWS_WRITE_TEXT);
        */
        break;
    }
    default:

        break;
    }

    return 0;
}










void WserverName::ObtainTimeStamp(char timestr[], size_t timestr_size)
{

    using namespace std::chrono;
    auto now = system_clock::now();
    time_t now_time_t = system_clock::to_time_t(now);
    tm local_time;
#ifdef _WIN32
    localtime_s(&local_time, &now_time_t);
#else
    localtime_r(&now_time_t, &local_time);
#endif
    milliseconds ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::snprintf(timestr, timestr_size, "%04d-%02d-%02d %02d:%02d:%02d.%03lld",
        local_time.tm_year + 1900, local_time.tm_mon + 1, local_time.tm_mday,
        local_time.tm_hour, local_time.tm_min, local_time.tm_sec,
        ms.count());
}

int WserverName::mapadd(WserverName::ws_sig_map* map, WserverName::ws_session_sig* sess)
{
    
    auto ret = map->insert(std::make_pair(Wserver::id_next, sess));
    Wserver::id_next++;
    
    return ret.second ? 0 : -1;
}

shared_ptr<uint8_t[]> WserverName::make_msg(std::initializer_list<uint8_t> list)
{
    auto p = new uint8_t[list.size()];
    std::copy(list.begin(), list.end(), p);
    return std::shared_ptr<uint8_t[]>(p, std::default_delete<uint8_t[]>());
}