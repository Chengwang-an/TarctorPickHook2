
#include "avstream-server.h"

using namespace AvstreamServerName;




DispatchQueue maintask("maintask");

optional<shared_ptr<Stream>> avStream = nullopt;

unordered_map<string, shared_ptr<Client>> clients{};

const string defaultIPAddress = "127.0.0.1";
const uint16_t defaultPort = 8000;//2547


void AvstreamServerName::AvstreamServer::run() 
{

    rtc::Configuration config;
    config.disableAutoNegotiation = true;

    auto ws = make_shared<WebSocket>();
    ws->onOpen([]() { cout << "WebSocket connected, signaling ready" << endl; });

    ws->onClosed([]() { cout << "WebSocket closed" << endl; });

    ws->onError([](const string& error) { cout << "WebSocket failed: " << error << endl; });

    ws->onMessage([&](variant<binary, string> data) {
        if (!holds_alternative<string>(data))
            return;

        json message = json::parse(get<string>(data));

        maintask.dispatch([message, config, ws]() {
            wsOnMessage(message, config, ws);
            });
        });

    //const string url = "ws://127.0.0.1:2547/ws";
    const string url = "ws://127.0.0.1:8000/server";
    //string url = "ws://localhost:8000/server";
    ws->open(url);

    while (!ws->isOpen()) {
        if (ws->isClosed())
            return;
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    
    while (!serverinterrupted) {
        string id;
        cout << "avserver to exit" << endl;
        std::cin >> id;
        std::cin.ignore();
        cout << "exiting" << endl;
        
        break;
    }

}


void AvstreamServerName::wsOnMessage(json message, Configuration config, shared_ptr<WebSocket> ws)
{
    auto it = message.find("id");
    if (it == message.end())
        return;
    string id = it->get<string>();

    it = message.find("type");
    if (it == message.end())
        return;
    string type = it->get<string>();

    if (type == "request") {
        clients.emplace(id, createPeerConnection(config, make_weak_ptr(ws), id));
    }
    else if (type == "answer") {
        if (auto jt = clients.find(id); jt != clients.end()) {
            auto pc = jt->second->peerConnection;
            auto sdp = message["sdp"].get<string>();
            auto description = Description(sdp, type);
            pc->setRemoteDescription(description);
        }
    }
}


std::shared_ptr<Client> AvstreamServerName::createPeerConnection(const Configuration& config, weak_ptr<WebSocket> wws, string id)
{

    //auto pc = std::shared_ptr<PeerConnection>(new PeerConnection(config));

    auto pc = make_shared<PeerConnection>(config);

    auto client = make_shared<Client>(pc);

    pc->onStateChange([id](PeerConnection::State state) {
        cout << "State: " << state << endl;
        if (state == PeerConnection::State::Disconnected ||
            state == PeerConnection::State::Failed ||
            state == PeerConnection::State::Closed) {
            // remove disconnected client
            maintask.dispatch([id]() {
                clients.erase(id);
                });
        }
        });
    
    pc->onGatheringStateChange(
        [wpc = make_weak_ptr(pc), id, wws](PeerConnection::GatheringState state) {
        cout << "Gathering State: " << state << endl;
        if (state == PeerConnection::GatheringState::Complete) {
            if (auto pc = wpc.lock()) {
                auto description = pc->localDescription();
                json message = {
                    {"id", id},
                    {"type", description->typeString()},
                    {"sdp", string(description.value())}
                };
                // Gathering complete, send answer
                if (auto ws = wws.lock()) {
                    ws->send(message.dump());
                }
            }
        }
    });

    client->video = addVideo(pc, 102, 1, "video-stream", "stream1", [id, wc = make_weak_ptr(client)]() {
        
        maintask.dispatch([wc]() {
            if (auto c = wc.lock()) {
                addToStream(c, true);
            }
            });
        cout << "Video from " << id << " opened" << endl;
        
    });

    client->audio = nullopt;
    /*
    client->audio = addAudio(pc, 111, 2, "audio-stream", "stream1", [id, wc = make_weak_ptr(client)]() {
        MainThread.dispatch([wc]() {
            if (auto c = wc.lock()) {
                addToStream(c, false);
            }
            });
        cout << "Audio from " << id << " opened" << endl;
    });
    */
    auto dc = pc->createDataChannel("ping-pong");
    dc->onOpen([id, wdc = make_weak_ptr(dc)]() {
        if (auto dc = wdc.lock()) {
            dc->send("Ping");
        }
    });

    dc->onMessage(nullptr, [id, wdc = make_weak_ptr(dc)](string msg) {
        cout << "Message from " << id << " received: " << msg << endl;
        if (auto dc = wdc.lock()) {
            dc->send("Ping");
        }
    });
    client->dataChannel = dc;

    pc->setLocalDescription();
    return client;
}


std::shared_ptr<ClientTrackData> AvstreamServerName::addVideo(const shared_ptr<PeerConnection> pc, const uint8_t payloadType, const uint32_t ssrc, const string cname, const string msid, const function<void(void)> onOpen) 
{
    auto video = Description::Video(cname);
    video.addH264Codec(payloadType);
    video.addSSRC(ssrc, cname, msid, cname);
    auto track = pc->addTrack(video);
    // create RTP configuration
    auto rtpConfig = make_shared<RtpPacketizationConfig>(ssrc, cname, payloadType, H264RtpPacketizer::ClockRate);
    // create packetizer
    auto packetizer = make_shared<H264RtpPacketizer>(NalUnit::Separator::LongStartSequence, rtpConfig);
    // add RTCP SR handler
    auto srReporter = make_shared<RtcpSrReporter>(rtpConfig);
    packetizer->addToChain(srReporter);
    // add RTCP NACK handler
    auto nackResponder = make_shared<RtcpNackResponder>();
    packetizer->addToChain(nackResponder);
    // set handler
    track->setMediaHandler(packetizer);
    track->onOpen(onOpen);
    auto trackData = make_shared<ClientTrackData>(track, srReporter);
    return trackData;
}

void AvstreamServerName::addToStream(shared_ptr<Client> client, bool isAddingVideo) 
{
    if (client->audio.has_value())
    {
        if (client->getState() == Client::State::Waiting) {
            client->setState(isAddingVideo ? Client::State::WaitingForAudio : Client::State::WaitingForVideo);
        }
        else if ((client->getState() == Client::State::WaitingForAudio && !isAddingVideo)
            || (client->getState() == Client::State::WaitingForVideo && isAddingVideo)) {

            // Audio and video tracks are collected now
            assert(client->video.has_value() && client->audio.has_value());
            auto video = client->video.value();

            if (avStream.has_value()) {
                sendInitialNalus(avStream.value(), video);
            }

            client->setState(Client::State::Ready);
        }
        if (client->getState() == Client::State::Ready) {
            startStream();
        }
    }
    else
    {
        if (client->getState() == Client::State::Waiting) {
            client->setState(isAddingVideo ? Client::State::WaitingForAudio : Client::State::WaitingForVideo);
        }
        if (avStream.has_value()) {
            sendInitialNalus(avStream.value(), client->video.value());
        }
        client->setState(Client::State::Ready);
        startStream();
    }

}

void AvstreamServerName::sendInitialNalus(shared_ptr<Stream> stream, shared_ptr<ClientTrackData> video) 
{
    auto h264 = dynamic_cast<H264CameraParser*>(stream->video.get());
    auto initialNalus = h264->initialNALUS();

    // send previous NALU key frame so users don't have to wait to see stream works
    if (!initialNalus.empty()) {
        const double frameDuration_s = double(h264->getSampleDuration_us()) / (1000 * 1000);
        const uint32_t frameTimestampDuration = video->sender->rtpConfig->secondsToTimestamp(frameDuration_s);
        video->sender->rtpConfig->timestamp = video->sender->rtpConfig->startTimestamp - frameTimestampDuration * 2;
        video->track->send(initialNalus);
        video->sender->rtpConfig->timestamp += frameTimestampDuration;
        // Send initial NAL units again to start stream in firefox browser
        video->track->send(initialNalus);
    }
}
void AvstreamServerName::startStream() 
{
    shared_ptr<Stream> stream;
    if (avStream.has_value()) {
        stream = avStream.value();
        if (stream->isRunning) {
            // stream is already running
            return;
        }
    }
    else {
        //1280x960
        //1920x1080
        //640x480
        stream = createStream(1, 640, 480, 25);
        avStream = stream;
    }
    stream->start();
}


std::shared_ptr<Stream> AvstreamServerName::createStream(int device, int width, int height, int fps)
{

    // video source
    auto video = make_shared<H264CameraParser>(device, width, height, fps);
    // audio source
    //auto audio = make_shared<OPUSFileParser>(opusSamples, true);

    auto stream = make_shared<Stream>(video);
    // set callback responsible for sample sending
    stream->onSample([ws = make_weak_ptr(stream)](Stream::StreamSourceType type, uint64_t sampleTime, rtc::binary sample) {
        vector<ClientTrack> tracks{};
        string streamType = type == Stream::StreamSourceType::Video ? "video" : "audio";
        // get track for given type
        std::function<optional<shared_ptr<ClientTrackData>>(shared_ptr<Client>)> getTrackData = [type](shared_ptr<Client> client) {
            return type == Stream::StreamSourceType::Video ? client->video : client->audio;
        };
        // get all clients with Ready state
        for (auto id_client : clients) {
            auto id = id_client.first;
            auto client = id_client.second;
            auto optTrackData = getTrackData(client);
            if (client->getState() == Client::State::Ready && optTrackData.has_value()) {
                auto trackData = optTrackData.value();
                tracks.push_back(ClientTrack(id, trackData));
            }
        }
        if (!tracks.empty()) {
            for (auto clientTrack : tracks) {
                auto client = clientTrack.id;
                auto trackData = clientTrack.trackData;

                cout << "Sending " << streamType << " sample with size: " << std::to_string(sample.size()) << " to " << client << endl;
                try {
                    // send sample
                    trackData->track->sendFrame(sample, std::chrono::duration<double, std::micro>(sampleTime));
                }
                catch (const std::exception& e) {
                    std::cerr << "Unable to send " << streamType << " packet: " << e.what() << endl;
                }
            }
        }
        maintask.dispatch([ws]() {
            
            if (clients.empty()) {
                // we have no clients, stop the stream
                if (auto stream = ws.lock()) {
                    cout << "main thread thread stop" << endl;
                    stream->stop();
                }
            }
            });
    });
    return stream;
}