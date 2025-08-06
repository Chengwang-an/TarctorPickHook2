
#ifndef AVSTREAM_SERVER_H_
#define AVSTREAM_SERVER_H_

#include "mydef.h"
#include "stream.hpp"
#include "helpers.hpp"

namespace AvstreamServerName 
{
	using std::shared_ptr;
	using std::weak_ptr;
	using std::optional;
	using std::nullopt;
	using std::make_shared;
	using std::function;

	using namespace rtc;
	
	template <class T> weak_ptr<T> make_weak_ptr(shared_ptr<T> ptr) { return ptr; }



	void wsOnMessage(json message, Configuration config, shared_ptr<WebSocket> ws);

	shared_ptr<Client> createPeerConnection(const Configuration& config, weak_ptr<WebSocket> wws, string id);

	shared_ptr<ClientTrackData> addVideo(const shared_ptr<PeerConnection> pc, const uint8_t payloadType, const uint32_t ssrc, const string cname, const string msid, const function<void(void)> onOpen);

	shared_ptr<Stream> createStream(int device, int width, int height, int fps);

	void addToStream(shared_ptr<Client> client, bool isAddingVideo);

	void sendInitialNalus(shared_ptr<Stream> stream, shared_ptr<ClientTrackData> video);

	void startStream();

	class AvstreamServer 
	{
	public:

		AvstreamServer() = default;
		~AvstreamServer() = default;

		void run();
		
		int serverinterrupted = 0;

	};

}

#endif // !AVSTREAM_SERVER_H_
