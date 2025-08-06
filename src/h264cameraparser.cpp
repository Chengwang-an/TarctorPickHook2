

#include "h264cameraparser.h"


//#include <limits>
#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>

#else
#include <arpa/inet.h>
#endif


#include <ctime>

#ifdef _MSC_VER
// taken from https://stackoverflow.com/questions/10905892/equivalent-of-gettimeday-for-windows

#include <winsock2.h> // for struct timeval
#include <windows.h>


struct timezone
{
    int tz_minuteswest;
    int tz_dsttime;
};

int gettimeofday(struct timeval* tv, struct timezone* tz)
{
    if (tv) {
        FILETIME filetime; /* 64-bit value representing the number of 100-nanosecond intervals since
                              January 1, 1601 00:00 UTC */
        ULARGE_INTEGER x;
        ULONGLONG usec;
        static const ULONGLONG epoch_offset_us =
            11644473600000000ULL; /* microseconds betweeen Jan 1,1601 and Jan 1,1970 */

#if _WIN32_WINNT >= _WIN32_WINNT_WIN8
        GetSystemTimePreciseAsFileTime(&filetime);
#else
        GetSystemTimeAsFileTime(&filetime);
#endif
        x.LowPart = filetime.dwLowDateTime;
        x.HighPart = filetime.dwHighDateTime;
        usec = x.QuadPart / 10 - epoch_offset_us;
        tv->tv_sec = long(usec / 1000000ULL);
        tv->tv_usec = long(usec % 1000000ULL);
    }
    if (tz) {
        TIME_ZONE_INFORMATION timezone;
        GetTimeZoneInformation(&timezone);
        tz->tz_minuteswest = timezone.Bias;
        tz->tz_dsttime = 0;
    }
    return 0;
}
#else
#include <sys/time.h>
#endif


uint64_t currentTimeInMicroSeconds() 
{
    struct timeval time;
    gettimeofday(&time, NULL);
    return uint64_t(time.tv_sec) * 1000 * 1000 + time.tv_usec;
}


void FFmpegH264Encoder::initialize() 
{
    
    const AVCodec* codec = avcodec_find_encoder(AV_CODEC_ID_H264);
    //const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
    if (!codec) throw std::runtime_error("找不到H.264编码器");

    codecCtx = avcodec_alloc_context3(codec);
    if (!codecCtx) throw std::runtime_error("无法分配编码上下文");
    codecCtx->profile = FF_PROFILE_H264_CONSTRAINED_BASELINE;
    // 编码参数配置
    //codecCtx->bit_rate = width * height * fps; // 根据分辨率调整
    codecCtx->width = _width;
    codecCtx->height = _height;
    codecCtx->time_base = { 1, _fps };
    codecCtx->framerate = { _fps, 1 };
    codecCtx->gop_size = _fps;
    codecCtx->pix_fmt = AV_PIX_FMT_YUV420P;
    //codecCtx->thread_count = 8;
    //codecCtx->slices = 8;
    codecCtx->bit_rate = 1500000;
    codecCtx->max_b_frames = 0;
    
    AVDictionary* opts = nullptr;
    //av_dict_set(&opts, "x264-params", "annexb=0", 0); // 禁用Annex B
    //av_dict_set(&opts, "bf", "0", 0);
    //av_dict_set(&opts, "profile", "66", 0);
    //av_dict_set(&opts, "tune", "zerolatency", 0);
    //av_dict_set(&opts, "enable_frame_skip", "1", 0);

    //open264
    // Profile: main 或 baseline (77 或 578)
    av_dict_set(&opts, "profile", "578", 0); // main profile，兼容大多数 WebRTC 端

    // Loop filter on (默认)
    // 无需设置，除非你想禁用以降低延迟（会降低画质）
    //av_dict_set(&opts, "loopfilter", "0", 0);

    //  码率控制模式
    // rc_mode = 1 => Bitrate mode (CBR)，保持带宽稳定
    av_dict_set(&opts, "rc_mode", "1", 0);

    //  Bitrate (例如 1.5Mbps)
    av_dict_set(&opts, "bitrate", "4000000", 0);

    // 允许跳帧以满足码率限制（实时流常用）
    av_dict_set(&opts, "allow_skip_frames", "1", 0);

    // 最大 NALU 大小（若 RTP MTU 需要限制，单位字节，例如 1200）
    //av_dict_set(&opts, "max_nal_size", "1200", 0);

    // coder: 使用 CAVLC 可降低解码复杂度，但 CABAC 压缩率更高
    // 若关注解码兼容性和 CPU 占用，可使用 CAVLC (0)
    // av_dict_set(&opts, "coder", "0", 0);

   

    if (avcodec_open2(codecCtx, codec, &opts) < 0)
    {
        throw std::runtime_error("无法打开编码器");
    }
    av_dict_free(&opts);
    frame = av_frame_alloc();
    frame->format = codecCtx->pix_fmt;
    frame->width = codecCtx->width;
    frame->height = codecCtx->height;
    if (av_frame_get_buffer(frame, 32) < 0)
        throw std::runtime_error("分配帧缓冲失败");

    swsCtx = sws_getContext(_width, _height, AV_PIX_FMT_BGR24,
        _width, _height, AV_PIX_FMT_YUV420P,
        SWS_BILINEAR, nullptr, nullptr, nullptr);
}

uint64_t FFmpegH264Encoder::encode(rtc::binary* simple, const cv::Mat& bgrFrame)
{

    // 转换颜色空间 BGR -> YUV420P
    const int srcStride = static_cast<int>(bgrFrame.step);
    const uint8_t* srcData[] = { bgrFrame.data };
    int srcLinesize[] = { srcStride };

    sws_scale(swsCtx, srcData, srcLinesize, 0, _height,
        frame->data, frame->linesize);

    frame->pts = pts++;

    // 保存当前时间戳


    // 发送帧到编码器
    if (avcodec_send_frame(codecCtx, frame) < 0) {
        throw std::runtime_error("发送帧到编码器失败");
    }
    simple->clear();
    // 接收编码包
    AVPacket* pkt = av_packet_alloc();
    while (true) {
        int ret = avcodec_receive_packet(codecCtx, pkt);
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
        if (ret < 0) {
            av_packet_free(&pkt);
            throw std::runtime_error("编码错误");
        }

        simple->insert(simple->end(), reinterpret_cast<std::byte*>(pkt->data), reinterpret_cast<std::byte*>(pkt->data + pkt->size));

        av_packet_unref(pkt);
    }
    av_packet_free(&pkt);
    //auto now = std::chrono::steady_clock::now();
    //auto timestamp_us = currentTimeInMicroSeconds();

    return 0;// timestamp_us;
}


H264CameraParser::H264CameraParser(int device, int width, int height, int fps)
{
    
    cap = new cv::VideoCapture;
    
    cvframe = new cv::Mat;

    H264Encoder = new FFmpegH264Encoder(width, height, fps);
    this->sampleDuration_us = (uint64_t)(1000 * 1000 / fps);
    this->_device = device;
    this->_width = width;
    this->_height = height;
    this->_fps = fps;
}

H264CameraParser::~H264CameraParser()
{

	stop();
    delete cvframe;
    delete cap;
    delete H264Encoder;
}

void H264CameraParser::start()
{
    std::cout << "start" << std::endl;
	//sampleTime_us = std::numeric_limits<uint64_t>::max() - sampleDuration_us + 1;
    sampleTime_us = ULLONG_MAX - sampleDuration_us + 1;
    //cap->open(device, cv::CAP_DSHOW);

    cap->open(_device);
    cap->set(cv::CAP_PROP_FRAME_WIDTH, _width);
    cap->set(cv::CAP_PROP_FRAME_HEIGHT, _height);

    cap->set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));

    if (!cap->isOpened()) {
        std::cerr << "无法打开摄像头" << std::endl;
    }
	loadNextSample();
}
void H264CameraParser::stop() 
{
    std::cout << "stop" << std::endl;
    sample.clear();
    sampleTime_us = 0;
    cap->release();

}
void H264CameraParser::loadNextSample() 
{

    (*this->cap) >> (*cvframe);


    H264Encoder->encode(&sample, *cvframe);


    sampleTime_us += sampleDuration_us;
    size_t i = 0;
    while (i < sample.size()) {
        assert(i + 4 < sample.size());
        auto lengthPtr = (uint32_t*)(sample.data() + i);
        uint32_t length;
        std::memcpy(&length, lengthPtr, sizeof(uint32_t));
        length = ntohl(length);
        auto naluStartIndex = i + 4;
        auto naluEndIndex = naluStartIndex + length;
        assert(naluEndIndex <= sample.size());
        auto header = reinterpret_cast<rtc::NalUnitHeader*>(sample.data() + naluStartIndex);
        auto type = header->unitType();
        switch (type) {
        case 7:
            previousUnitType7 = { sample.begin() + i, sample.begin() + naluEndIndex };
            break;
        case 8:
            previousUnitType8 = { sample.begin() + i, sample.begin() + naluEndIndex };;
            break;
        case 5:
            previousUnitType5 = { sample.begin() + i, sample.begin() + naluEndIndex };;
            break;
        }
        i = naluEndIndex;
    }

    
}



std::vector<std::byte> H264CameraParser::initialNALUS() 
{
    std::vector<std::byte> units{};
    if (previousUnitType7.has_value()) {
        auto nalu = previousUnitType7.value();
        units.insert(units.end(), nalu.begin(), nalu.end());
    }
    if (previousUnitType8.has_value()) {
        auto nalu = previousUnitType8.value();
        units.insert(units.end(), nalu.begin(), nalu.end());
    }
    if (previousUnitType5.has_value()) {
        auto nalu = previousUnitType5.value();
        units.insert(units.end(), nalu.begin(), nalu.end());
    }
    return units;
}





rtc::binary H264CameraParser::getSample() 
{
	return sample;
}

uint64_t H264CameraParser::getSampleTime_us() 
{
	return sampleTime_us;
}

uint64_t H264CameraParser::getSampleDuration_us() 
{
	return sampleDuration_us;
}
