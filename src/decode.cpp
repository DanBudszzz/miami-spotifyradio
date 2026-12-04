#include "decode.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
}
#include <cstring>
#include <algorithm>
#include "log.hpp"

struct Input{const std::vector<unsigned char>&b;size_t pos=0;};
static int rd(void *opaque,uint8_t *out,int n){auto&i=*(Input*)opaque;size_t k=std::min((size_t)n,i.b.size()-i.pos);if(!k)return AVERROR_EOF;memcpy(out,i.b.data()+i.pos,k);i.pos+=k;return (int)k;}
static int64_t seek(void *opaque,int64_t off,int whence){auto&i=*(Input*)opaque;if(whence&AVSEEK_SIZE)return (int64_t)i.b.size();whence&=~AVSEEK_FORCE;int64_t p=whence==SEEK_SET?off:whence==SEEK_CUR?(int64_t)i.pos+off:whence==SEEK_END?(int64_t)i.b.size()+off:-1;if(p<0||(uint64_t)p>i.b.size())return AVERROR(EINVAL);i.pos=(size_t)p;return p;}

/* The decode loop is shared: only how the container bytes arrive differs (a whole buffer, or a stream
   that is still being downloaded). */
static bool run(AVIOContext *io,const PcmSink &sink,const PcmCancel &cancelled,std::string &error){
 AVFormatContext *fmt=avformat_alloc_context();AVCodecContext *dec=nullptr;SwrContext *swr=nullptr;AVFrame *frame=av_frame_alloc();AVPacket *pkt=av_packet_alloc();
 bool success=false,cancelled_by_caller=false;int rc=0;
 auto emit=[&](const int16_t *data,size_t frames){if(cancelled&&cancelled()){cancelled_by_caller=true;return false;}return sink(data,frames);};
 if(!fmt||!frame||!pkt){error="Not enough memory to decode";goto done;}
 fmt->pb=io;fmt->flags|=AVFMT_FLAG_CUSTOM_IO;
 rc=avformat_open_input(&fmt,nullptr,nullptr,nullptr);if(rc<0)goto done;
 LOG("decode: container open (%s)",fmt->iformat?fmt->iformat->name:"?");
 rc=avformat_find_stream_info(fmt,nullptr);if(rc<0)goto done;
 LOG("decode: stream info ready");
 {const AVCodec *codec=nullptr;int stream=av_find_best_stream(fmt,AVMEDIA_TYPE_AUDIO,-1,-1,&codec,0);if(stream<0){rc=stream;goto done;}
 dec=avcodec_alloc_context3(codec);if(!dec){rc=AVERROR(ENOMEM);goto done;}
 rc=avcodec_parameters_to_context(dec,fmt->streams[stream]->codecpar);if(rc<0)goto done;dec->thread_count=1;
 rc=avcodec_open2(dec,codec,nullptr);if(rc<0)goto done;
 AVChannelLayout stereo=AV_CHANNEL_LAYOUT_STEREO;
 rc=swr_alloc_set_opts2(&swr,&stereo,AV_SAMPLE_FMT_S16,48000,&dec->ch_layout,dec->sample_fmt,dec->sample_rate,0,nullptr);if(rc<0)goto done;
 rc=swr_init(swr);if(rc<0)goto done;
 auto receive=[&](){int r;while((r=avcodec_receive_frame(dec,frame))>=0){int count=swr_get_out_samples(swr,frame->nb_samples);std::vector<int16_t> pcm((size_t)count*2);uint8_t*out=(uint8_t*)pcm.data();int n=swr_convert(swr,&out,count,(const uint8_t**)frame->extended_data,frame->nb_samples);av_frame_unref(frame);if(n<0){rc=n;return false;}if(n&&!emit(pcm.data(),(size_t)n))return false;}return r==AVERROR(EAGAIN)||r==AVERROR_EOF;};
 bool first=true;
 while((rc=av_read_frame(fmt,pkt))>=0){if(first){first=false;LOG("decode: first packet");}if(cancelled&&cancelled()){cancelled_by_caller=true;av_packet_unref(pkt);goto done;}if(pkt->stream_index==stream){rc=avcodec_send_packet(dec,pkt);if(rc<0||!receive()){av_packet_unref(pkt);goto done;}}av_packet_unref(pkt);}
 if(rc!=AVERROR_EOF)goto done;
 rc=avcodec_send_packet(dec,nullptr);if(rc<0||!receive())goto done;
 // Drain resampler delay at end of track, avoiding a cut at the boundary.
 while(swr_get_delay(swr,48000)>0){int16_t pcm[4096];uint8_t*out=(uint8_t*)pcm;int n=swr_convert(swr,&out,2048,nullptr,0);if(n<=0)break;if(!emit(pcm,(size_t)n))goto done;}
 success=true;}
 done:
 if(!success&&error.empty()&&!cancelled_by_caller){char b[128];av_strerror(rc,b,sizeof b);error=b;}
 swr_free(&swr);avcodec_free_context(&dec);av_packet_free(&pkt);av_frame_free(&frame);if(fmt)avformat_close_input(&fmt);return success;
}

bool decode_audio(const std::vector<unsigned char>&bytes,const PcmSink &sink,std::string &error){
 Input input{bytes};
 AVIOContext *io=avio_alloc_context((unsigned char*)av_malloc(32768),32768,0,&input,rd,nullptr,seek);
 if(!io){error="Not enough memory to decode";return false;}
 bool ok=run(io,sink,PcmCancel(),error);
 if(io){av_freep(&io->buffer);avio_context_free(&io);}
 return ok;
}

bool decode_audio_stream(const PcmRead &read,const PcmCancel &cancelled,const PcmSink &sink,std::string &error){
 /* No seek callback: the bytes are still arriving, so the demuxer reads straight through (the same
    way YouTube's own player does). */
 /* The opaque pointer must be the std::function itself: a lambda object is a different type. */
 PcmRead source=read;
 AVIOContext *io=avio_alloc_context((unsigned char*)av_malloc(32768),32768,0,&source,
   [](void *o,uint8_t *out,int n){return (*(PcmRead*)o)(out,n);},nullptr,nullptr);
 if(!io){error="Not enough memory to decode";return false;}
 bool ok=run(io,sink,cancelled,error);
 if(io){av_freep(&io->buffer);avio_context_free(&io);}
 return ok;
}
