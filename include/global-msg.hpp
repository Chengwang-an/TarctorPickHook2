
#ifndef GLOBAL_MSG_H_
#define GLOBAL_MSG_H_

#include "concurrentqueue/concurrentqueue.h"
#include <memory>
#include "parser.h"

using moodycamel::ConcurrentQueue;

namespace GlobalmsgName 
{
	using namespace ParserName;

	using std::shared_ptr;
	using std::mutex;
	using std::condition_variable;
	class GMsg
	{
	public:
		static shared_ptr<GMsg> getInstance() 
		{
			static std::shared_ptr<GMsg> instance(new GMsg());
			return instance;
		}
		~GMsg() = default;


		//ConcurrentQueue<uint64_t> sig_que;
		//mutex sig_que_mtx;
		//condition_variable sig_que_cv;


		ConcurrentQueue<shared_ptr<uint8_t[]>> encode_que;
#ifdef _WIN32
		std::mutex encode_que_mtx;
		std::condition_variable encode_que_cv;
#endif

		ConcurrentQueue<shared_ptr<uint8_t[]>> tof_que;
#ifdef _WIN32
		std::mutex tof_que_mtx;
		std::condition_variable tof_que_cv;
#endif

		//shared_ptr<uint8_t[]> data(new uint8_t[size], std::default_delete<uint8_t[]>());
		ConcurrentQueue<shared_ptr<uint8_t[]>> control_que;


		coderpkg epkg;
		tofpkg tpkg;
		radarpkg rpkg;
		pushrodpkg ppkg;
		batterypkg bpkg;
		alarmpkg apkg;
	private:

		GMsg() = default;

		GMsg(const GMsg&) = delete;
		GMsg& operator=(const GMsg&) = delete;


	};

}




#endif // !GLOBAL_MSG_H_
