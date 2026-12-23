#pragma once

#include <string>

#include <video_frame.hpp>
#include <ffmpeg_context.hpp>

class VideoDecoder
{
public:

    explicit VideoDecoder(std::string videoPath);

    bool open();

    void close();

    bool readFrame(VideoFrame& frame);

    bool seek(double seconds);

    bool finished() const;

    int width() const;

    int height() const;

    double fps() const;

    double duration() const;

private:

    bool transferToSwFrame(AVFrame* hwFrame, AVFrame* swFrame);

    bool receiveAndStore(VideoFrame& frame);

    std::string videoPath_;

    FFmpegContext context_;

    AVPacket* packet_;

    AVFrame* tempFrame_;

    AVFrame* swTransferFrame_;

    bool finished_;

    bool opened_;
};
