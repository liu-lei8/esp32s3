#include "wavplay.h"


_wavctrl wavctrl;                           /*WAV音频解码参数结构体*/

uint8_t wav_decode_init(uint8_t* fname, _wavctrl* wavx)
{
    FIL* ftemp;
    uint8_t* buf;
    uint8_t res = 0;
    uint32_t br = 0;

    ChunkRIFF* riff;
    ChunkFMT* fmt;
    ChunkFACT* fact;
    ChunkDATA* data;

    ftemp = (FIL*)malloc(sizeof(FIL));
    buf = malloc(512);

    if (ftemp && buf)
    {
        res = f_open(ftemp, (const TCHAR*)fname, FA_READ);      /*打开文件*/
        if (res == FR_OK)
        {
            f_read(ftemp, buf, 512, (UINT*)&br);         /*读取512个字节到缓冲区*/
            riff = (ChunkRIFF*)buf;

            if (riff->Format == 0X45564157)                     /*是WAV文件*/
            {
                fmt = (ChunkFMT*)(buf + 12);
                fact = (ChunkFACT*)(buf + 12 + 8 + fmt->ChunkSize);

                if (fact->ChunkID == 0X74636166 || fact->ChunkID == 0X5453494C) /*连带LIST块一起判断了*/
                {
                    wavx->datastart = 12 + 8 + fmt->ChunkSize + 8 + fact->ChunkSize;
                }
                else
                {
                    wavx->datastart = 12 + 8 + fmt->ChunkSize;
                }

                data = (ChunkDATA*)(buf + wavx->datastart);

                if (data->ChunkID == 0X61746164)
                {
                    wavx->audioformat = fmt->AudioFormat;
                    wavx->nchannels = fmt->NumOfChannels;
                    wavx->samplerate = fmt->SampleRate;
                    wavx->bitrate = fmt->ByteRate * 8;
                    wavx->blockalign = fmt->BlockAlign;
                    wavx->bps = fmt->BitsPerSample;

                    wavx->datasize = data->ChunkSize;
                    wavx->datastart = wavx->datastart + 8;      /*不包括ID和Size*/

                    wavx->totsec = wavx->datasize / (wavx->bitrate / 8);    /*歌曲总长度（单位：秒）*/

                    printf("wavx->audioformat:%d\r\n", wavx->audioformat);
                    printf("wavx->nchannels:%d\r\n", wavx->nchannels);
                    printf("wavx->samplerate:%ld\r\n", wavx->samplerate);
                    printf("wavx->bitrate:%ld\r\n", wavx->bitrate);
                    printf("wavx->blockalign:%d\r\n", wavx->blockalign);
                    printf("wavx->bps:%d\r\n",wavx->bps);
                    printf("wavx->datasize:%ld\r\n", wavx->datasize);
                    printf("wavx->datastart:%ld\r\n",wavx->datastart);
                }
                else
                {
                    res = 3;    /*DATA区域未找到*/
                }
            }
            else
            {
                res = 2;    /*非WAV文件*/
            }
        }
        else
        {
            res = 1;        /*打开文件失败*/
        }
    }

    f_close(ftemp);
    free(ftemp);
    free(buf);

    return res;
}




