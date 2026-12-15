#include "roseplayer/Player/Decoder.hpp"

extern "C"{

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/opt.h>
}

#include <miniaudio/miniaudio.h>
#include <vector>
#include <cstdint>
#include <cstring>

namespace Rose{

    namespace{

        struct FfmpegDataSource{

            ma_data_source_base base{};
            ma_uint64 cursorFrames{0};
            ma_bool32 looping{MA_FALSE};

            AVFormatContext* formatContext{nullptr};
            AVCodecContext* codecContext{nullptr};
            SwrContext* swrContext{nullptr};
            AVPacket* packet{nullptr};
            AVFrame* frame{nullptr};
            int audioStreamIndex{-1};
            int outSampleRate{48000};
            int outChannels{2};
            bool endOfFile{false};

            std::vector<std::uint8_t> leftoverBytes{};
            std::size_t leftoverOffset{0};

        };

        ma_result onSeek(ma_data_source* dataResource, ma_uint64 frameIndex){

            auto* dataSource = reinterpret_cast<FfmpegDataSource*>(dataResource);

            if(!dataSource || !dataSource->formatContext || dataSource->audioStreamIndex < 0) return MA_INVALID_ARGS;

            AVStream* stream = dataSource->formatContext->streams[dataSource->audioStreamIndex];

            const int64_t pts = av_rescale_q(static_cast<std::int64_t>(frameIndex), AVRational{1, dataSource->outSampleRate}, stream->time_base);

            if(av_seek_frame(dataSource->formatContext, dataSource->audioStreamIndex, pts, AVSEEK_FLAG_BACKWARD) < 0) return MA_ERROR;
            
            avcodec_flush_buffers(dataSource->codecContext);

            dataSource->leftoverBytes.clear();

            dataSource->leftoverOffset = 0;

            dataSource->endOfFile = false;
            
            dataSource->cursorFrames = frameIndex;

            return MA_SUCCESS;
        }

        ma_result onRead(ma_data_source* dataSource, void* framesOut, ma_uint64 frameCount, ma_uint64* framesRead){

            auto* dataSourceStream = reinterpret_cast<FfmpegDataSource*>(dataSource);

            if(framesRead) *framesRead = 0;
            
            if(!dataSourceStream || !dataSourceStream->codecContext || frameCount == 0) return MA_INVALID_ARGS;

            const std::size_t frameSizeBytes = static_cast<std::size_t>(dataSourceStream->outChannels) * sizeof(float);

            auto* out = static_cast<uint8_t*>(framesOut);

            ma_uint64 totalFramesWritten = 0;

            auto consumeLeftover = [&](){

                const std::size_t availableBytes = dataSourceStream->leftoverBytes.size() - dataSourceStream->leftoverOffset;

                const std::size_t neededBytes = static_cast<std::size_t>(frameCount - totalFramesWritten) * frameSizeBytes;

                const std::size_t bytesToCopy = std::min(availableBytes, neededBytes);

                if(bytesToCopy > 0){

                        std::memcpy(out, dataSourceStream->leftoverBytes.data() + dataSourceStream->leftoverOffset, bytesToCopy);

                        out += bytesToCopy;

                        dataSourceStream->leftoverOffset += bytesToCopy;

                        totalFramesWritten += bytesToCopy / frameSizeBytes;
                    }
                    
                    if (dataSourceStream->leftoverOffset >= dataSourceStream->leftoverBytes.size()){

                        dataSourceStream->leftoverBytes.clear();

                        dataSourceStream->leftoverOffset = 0;
                    }
                };

                consumeLeftover();

                while(totalFramesWritten < frameCount){

                    int retained = avcodec_receive_frame(dataSourceStream->codecContext, dataSourceStream->frame);

                    if(retained == 0){

                        const int maxOutSamples = swr_get_out_samples(dataSourceStream->swrContext, dataSourceStream->frame->nb_samples);

                        if(maxOutSamples > 0){

                            std::vector<uint8_t> converted(static_cast<std::size_t>(maxOutSamples) * frameSizeBytes);

                            uint8_t* outPlanes[1]{converted.data()};

                            const int convertedSamples = swr_convert(dataSourceStream->swrContext, outPlanes, maxOutSamples, const_cast<const uint8_t**>(dataSourceStream->frame->extended_data), dataSourceStream->frame->nb_samples);
                            av_frame_unref(dataSourceStream->frame);

                            if(convertedSamples > 0){

                                const std::size_t convertedBytes = static_cast<std::size_t>(convertedSamples) * frameSizeBytes;

                                dataSourceStream->leftoverBytes.insert(dataSourceStream->leftoverBytes.end(), converted.begin(), converted.begin() + convertedBytes);

                                consumeLeftover();
                            }
                        }

                        continue;
                    }

                    if(retained == AVERROR_EOF){

                        if(dataSourceStream->looping){

                            if(onSeek(dataSource, 0) != MA_SUCCESS) return MA_ERROR;

                            continue;
                            
                        }

                        dataSourceStream->cursorFrames += totalFramesWritten;

                        if(framesRead) *framesRead = totalFramesWritten;

                        return (totalFramesWritten > 0) ? MA_SUCCESS : MA_AT_END;
                    }

                    if(retained != AVERROR(EAGAIN)){

                        if(framesRead) *framesRead = totalFramesWritten;

                        dataSourceStream->cursorFrames += totalFramesWritten;

                        return MA_ERROR;
                    }

                    if(dataSourceStream->endOfFile){

                        avcodec_send_packet(dataSourceStream->codecContext, nullptr);

                        continue;
                    }

                    while(true){

                        int readRetained = av_read_frame(dataSourceStream->formatContext, dataSourceStream->packet);

                        if(readRetained == AVERROR_EOF){

                            dataSourceStream->endOfFile = true;

                            avcodec_send_packet(dataSourceStream->codecContext, nullptr);

                            break;
                        }

                        if(readRetained < 0){

                            if(framesRead) *framesRead = totalFramesWritten;
                            
                            dataSourceStream->cursorFrames += totalFramesWritten;

                            return MA_ERROR;
                        }

                        if(dataSourceStream->packet->stream_index == dataSourceStream->audioStreamIndex){

                            avcodec_send_packet(dataSourceStream->codecContext, dataSourceStream->packet);

                            av_packet_unref(dataSourceStream->packet);

                            break;
                        }

                        av_packet_unref(dataSourceStream->packet);
                    }
                }

            if(framesRead) *framesRead = totalFramesWritten;
            
            dataSourceStream->cursorFrames += totalFramesWritten;

            return MA_SUCCESS;
        }
        
        ma_result onGetAudioFormat( ma_data_source* dataSource, ma_format* format, ma_uint32* channels, ma_uint32* sampleRate, ma_channel* channelMap, std::size_t channelMapCapacity){

            auto* dataSourceStream = reinterpret_cast<FfmpegDataSource*>(dataSource);

            if(!dataSourceStream) return MA_INVALID_ARGS;

            if(format) *format = ma_format_f32;

            if(channels) *channels = static_cast<ma_uint32>(dataSourceStream->outChannels);

            if(sampleRate) *sampleRate = static_cast<ma_uint32>(dataSourceStream->outSampleRate);

            if(channelMap && channelMapCapacity > 0){

                ma_channel_map_init_blank(channelMap, channelMapCapacity);

                ma_channel_map_init_standard(ma_standard_channel_map_default, channelMap, channelMapCapacity, static_cast<ma_uint32>(dataSourceStream->outChannels));
            }

            return MA_SUCCESS;
        }

        ma_result onGetLength(ma_data_source* dataResource, ma_uint64* lengthInFrames){

            auto* dataSource = reinterpret_cast<FfmpegDataSource*>(dataResource);
            
            if(!lengthInFrames) return MA_INVALID_ARGS;

            *lengthInFrames = 0;

            if(!dataSource || !dataSource->formatContext || dataSource->audioStreamIndex < 0) return MA_SUCCESS;

            AVStream* stream = dataSource->formatContext->streams[dataSource->audioStreamIndex];

            if(stream->duration != AV_NOPTS_VALUE){

                *lengthInFrames = static_cast<ma_uint64>(av_rescale_q(stream->duration, stream->time_base, AVRational{1, dataSource->outSampleRate}));
                
            }else if(dataSource->formatContext->duration != AV_NOPTS_VALUE){

                *lengthInFrames = static_cast<ma_uint64>(av_rescale_q(dataSource->formatContext->duration, AV_TIME_BASE_Q, AVRational{1, dataSource->outSampleRate}));
            }

            return MA_SUCCESS;
        }

        ma_result onGetCursor(ma_data_source* dataSource, ma_uint64* cursor){

            if(!dataSource || !cursor) return MA_INVALID_ARGS;

            auto* stream = reinterpret_cast<FfmpegDataSource*>(dataSource);

            *cursor = stream->cursorFrames;

            return MA_SUCCESS;
        }

        ma_result onSetLooping(ma_data_source* dataSource, ma_bool32 loop){

            auto* dataSourceStream = reinterpret_cast<FfmpegDataSource*>(dataSource);

            if (!dataSourceStream) return MA_INVALID_ARGS;

            dataSourceStream->looping = (loop != MA_FALSE);

            return MA_SUCCESS;
        }

        const ma_data_source_vtable kFfmpegVtable{
            onRead,
            onSeek,
            onGetAudioFormat,
            onGetCursor,
            onGetLength,
            onSetLooping, 
            0
        };
        
    }

    struct Decoder::Impl{

        FfmpegDataSource dataSource{};
        bool initialized{false};
        AudioSpec audioSpec{};
        std::filesystem::path file{};
    };

    Decoder::Decoder() 
        :
        impl(std::make_unique<Impl>()) 
        {}

    Decoder::~Decoder(){
        close(); 
    }

    bool Decoder::open(std::filesystem::path filepath){

        close();
        
        auto& dataSource = impl->dataSource;

        dataSource.cursorFrames = 0;
        dataSource.looping = MA_FALSE;
        
        if(avformat_open_input(&dataSource.formatContext, filepath.string().c_str(), nullptr, nullptr) < 0) return false;
        
        if(avformat_find_stream_info(dataSource.formatContext, nullptr) < 0){

            close();
            return false;
        }

        const AVCodec* codec = nullptr;
        
        dataSource.audioStreamIndex = av_find_best_stream(dataSource.formatContext, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);

        if(dataSource.audioStreamIndex < 0 || !codec){

            close();
            
            return false;
        }

        AVCodecParameters* codecParameters = dataSource.formatContext->streams[dataSource.audioStreamIndex]->codecpar;

        dataSource.codecContext = avcodec_alloc_context3(codec);

        if(!dataSource.codecContext || avcodec_parameters_to_context(dataSource.codecContext, codecParameters) < 0 || avcodec_open2(dataSource.codecContext, codec, nullptr) < 0){
            
            close();

            return false;
        }

        AVChannelLayout outLayout = AV_CHANNEL_LAYOUT_STEREO;

        dataSource.outSampleRate = dataSource.codecContext->sample_rate > 0 ? dataSource.codecContext->sample_rate : 48000;

        dataSource.outChannels = 2;

        if(swr_alloc_set_opts2(
            &dataSource.swrContext,
            &outLayout,
            AV_SAMPLE_FMT_FLT,
            dataSource.outSampleRate,
            &dataSource.codecContext->ch_layout,
            dataSource.codecContext->sample_fmt,
            dataSource.codecContext->sample_rate,
            0,
            nullptr) < 0 ||
            swr_init(dataSource.swrContext) < 0){

            close();

            return false;
        }

        dataSource.packet = av_packet_alloc();

        dataSource.frame = av_frame_alloc();

        if(!dataSource.packet || !dataSource.frame){

            close();

            return false;
        }

        ma_data_source_config cfg = ma_data_source_config_init();

        cfg.vtable = &kFfmpegVtable;

        if(ma_data_source_init(&cfg, &dataSource.base) != MA_SUCCESS){

            close();

            return false;
        }

        impl->audioSpec = AudioSpec{.sampleRate = dataSource.outSampleRate, .channels = dataSource.outChannels};

        impl->initialized = true;

        impl->file = std::move(filepath);

        return true;
    }

    bool Decoder::isOpen() const noexcept{

        return impl->initialized;
    }   

    void Decoder::close(){
        
        auto& dataSource = impl->dataSource;

        if(impl->initialized){

            ma_data_source_uninit(&dataSource.base);

            impl->initialized = false;
        }

        if(dataSource.frame) av_frame_free(&dataSource.frame);

        if(dataSource.packet) av_packet_free(&dataSource.packet);

        if(dataSource.swrContext) swr_free(&dataSource.swrContext);

        if(dataSource.codecContext) avcodec_free_context(&dataSource.codecContext);

        if(dataSource.formatContext) avformat_close_input(&dataSource.formatContext);

        dataSource.audioStreamIndex = -1;

        dataSource.endOfFile = false;

        dataSource.leftoverBytes.clear();

        dataSource.leftoverOffset = 0;

    }

    ma_data_source* Decoder::dataSource() noexcept{

        return impl->initialized ? &impl->dataSource.base : nullptr;
    }

    const std::filesystem::path& Decoder::lastFile() const{

        return impl->file;
    }
}