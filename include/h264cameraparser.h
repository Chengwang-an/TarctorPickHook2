
#ifndef H264CAMERAPARSER_H_
#define H264CAMERAPARSER_H_






#include "mydef.h"
extern "C" {
#include "libavformat/avformat.h"
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
    // 其他FFmpeg相关头文件
}




uint64_t currentTimeInMicroSeconds();

class StreamSource 
{
protected:

public:
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual void loadNextSample() = 0;

    virtual uint64_t getSampleTime_us() = 0;
    virtual uint64_t getSampleDuration_us() = 0;
    virtual rtc::binary getSample() = 0;
};

class FFmpegH264Encoder
{
public:
    FFmpegH264Encoder(int width, int height, int fps)
        : _width(width), _height(height), _fps(fps) {
        initialize();
    }

    ~FFmpegH264Encoder() {
        avcodec_free_context(&codecCtx);
        av_frame_free(&frame);
        sws_freeContext(swsCtx);
    }

    uint64_t encode(rtc::binary* simple, const cv::Mat& bgrFrame);

private:
    
    void initialize();

    int _width, _height, _fps;
    AVCodecContext* codecCtx = nullptr;
    AVFrame* frame = nullptr;
    struct SwsContext* swsCtx = nullptr;
    int64_t pts = -1;
    //int fileCounter = 0;  // 文件计数器
    //std::mutex fileMutex; // 线程安全锁（如果多线程需要）
};









class H264CameraParser : public StreamSource 
{
   
    cv::VideoCapture* cap;
    int _device, _width, _height, _fps;
    cv::Mat* cvframe;
    FFmpegH264Encoder* H264Encoder;
    uint64_t sampleDuration_us;
    uint64_t sampleTime_us = 0;
 
    uint64_t loopTimestampOffset = 0;
protected:
    rtc::binary sample = {};

    std::optional<std::vector<std::byte>> previousUnitType5 = std::nullopt;
    std::optional<std::vector<std::byte>> previousUnitType7 = std::nullopt;
    std::optional<std::vector<std::byte>> previousUnitType8 = std::nullopt;

public:
    H264CameraParser(int device, int width, int height, int fps);
    virtual ~H264CameraParser();
    virtual void start() override;
    virtual void stop() override;
    virtual void loadNextSample() override;

    rtc::binary getSample() override;

    std::vector<std::byte> initialNALUS();

    uint64_t getSampleTime_us() override;
    uint64_t getSampleDuration_us() override;
};







#endif /* H264CAMERAPARSER_H_ */
