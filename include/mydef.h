

#ifndef MYDEF_H_
#define MYDEF_H_


//std C
#include <cstdio>
#include <cstdlib>
//std C++
#include <iostream>
#include <chrono>
#include <memory>
#include <cmath>

#include <thread>
#include <mutex>
#include <shared_mutex>
#include <condition_variable>

#include <iomanip>
#include <list>
#include <vector>
#include <queue>
#include <unordered_map>

#include <functional>
#include <optional>

using std::string;
using std::list;
using std::vector;
using std::queue;
using std::cout;
using std::endl;
using std::unordered_map;
using std::shared_ptr;
using std::make_shared;
using std::atomic;

//third party dll
#include "nlohmann/json.hpp"

using nlohmann::json;

#include "uv.h"
#include "rtc/rtc.hpp"
#include "opencv2/opencv.hpp"
#include "libwebsockets.h"


//wc defiend global queue£¬using msg queue;
#include "global-msg.hpp"





#endif // !MYDEF_H_
