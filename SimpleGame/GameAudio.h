#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#pragma comment(lib,"winmm.lib")

namespace game {
enum class SoundCue { Purchase, Denied, Harvest, Rest, Greeting };

// Original, synthesized score; both voices belong to this process, never the system mixer.
class GameAudio {
    HWAVEOUT music_=nullptr, effect_=nullptr;
    WAVEHDR musicHeader_{}, effectHeader_{};
    std::vector<std::int16_t> musicData_, effectData_;
    bool muted_=false, suspended_=false;
    float gain_=.22f;
    static constexpr int Rate=22050;
    static double Frequency(int midi) {return 440*std::pow(2.,(midi-69)/12.);}
    static void Note(std::vector<float> &out,double start,double length,int midi,float gain,bool bell) {
        const int begin=static_cast<int>(start*Rate),count=static_cast<int>(length*Rate);
        const double frequency=Frequency(midi),pi=3.141592653589793;
        for(int i=0;i<count && begin+i<static_cast<int>(out.size());++i) {
            const double t=static_cast<double>(i)/Rate;
            const double envelope=(std::min)(1.,t/.025)*(std::min)(1.,(length-t)/.10)*std::exp(-t*(bell?2.7:1.1));
            const double wave=std::sin(2*pi*frequency*t)+.22*std::sin(4*pi*frequency*t)+
                              (bell?.1*std::sin(6*pi*frequency*t):0.);
            out[begin+i]+=static_cast<float>(wave*envelope*gain);
        }
    }
    static std::vector<std::int16_t> Pcm(const std::vector<float> &mix) {
        std::vector<std::int16_t> pcm(mix.size());
        for(size_t i=0;i<mix.size();++i) pcm[i]=static_cast<std::int16_t>((std::max)(-.95f,(std::min)(.95f,mix[i]))*32767);
        return pcm;
    }
    static bool Open(HWAVEOUT &handle) {
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;
        format.nSamplesPerSec=Rate;format.wBitsPerSample=16;format.nBlockAlign=2;format.nAvgBytesPerSec=Rate*2;
        return waveOutOpen(&handle,WAVE_MAPPER,&format,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR;
    }
    static void Release(HWAVEOUT &handle,WAVEHDR &header) {
        if(!handle) return;
        waveOutReset(handle);
        if(header.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(handle,&header,sizeof(header));
        waveOutClose(handle);handle=nullptr;header={};
    }
    static void Volume(HWAVEOUT handle,float gain) {
        if(handle) {const DWORD v=static_cast<DWORD>(gain*65535);waveOutSetVolume(handle,v|(v<<16));}
    }
  public:
    ~GameAudio() {Shutdown();}
    static std::vector<std::int16_t> ComposeMusic() {
        // Eight bars, 80 BPM. C pentatonic melody over C/Am/F/G; a silent tail closes the loop.
        std::vector<float> mix(Rate*24);
        const int chords[8][3]={{48,55,64},{48,55,64},{45,52,60},{45,52,60},
                                {41,48,57},{41,48,57},{43,50,59},{43,50,59}};
        const int melody[32]={72,76,79,76,74,72,67,0,69,72,76,72,74,72,69,0,
                              69,72,77,76,72,69,67,0,67,74,79,76,74,72,0,0};
        for(int bar=0;bar<8;++bar) {
            for(int beat=0;beat<4;++beat) {
                const double start=bar*3.+beat*.75;
                Note(mix,start,bar==7?1.2:1.65,chords[bar][beat%3],.095f,false);
                const int pitch=melody[bar*4+beat];
                if(pitch) Note(mix,start,1.15,pitch,.13f,true);
            }
        }
        // Fade the final chord into silence; no click at the loop boundary.
        for(size_t i=23*Rate;i<mix.size();++i) mix[i]*=static_cast<float>(mix.size()-i)/Rate;
        return Pcm(mix);
    }
    static std::vector<std::int16_t> ComposeEffect(SoundCue cue) {
        std::vector<float> mix(Rate);
        const int notes[5][3]={{72,76,79},{55,51,0},{72,79,84},{64,67,72},{72,76,0}};
        const int index=static_cast<int>(cue);
        for(int i=0;i<3;++i) if(notes[index][i]) Note(mix,i*.12,.45,notes[index][i],.17f,true);
        return Pcm(mix);
    }
    bool Initialize() {
        Shutdown();
        if(!Open(music_)) return false;
        Open(effect_);musicData_=ComposeMusic();
        musicHeader_.lpData=reinterpret_cast<LPSTR>(musicData_.data());
        musicHeader_.dwBufferLength=static_cast<DWORD>(musicData_.size()*2);
        musicHeader_.dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP;musicHeader_.dwLoops=0xffffffff;
        Volume(music_,muted_?0:gain_);Volume(effect_,muted_?0:.55f);
        if(waveOutPrepareHeader(music_,&musicHeader_,sizeof(musicHeader_))!=MMSYSERR_NOERROR ||
           waveOutWrite(music_,&musicHeader_,sizeof(musicHeader_))!=MMSYSERR_NOERROR) {Shutdown();return false;}
        return true;
    }
    void Shutdown() {Release(effect_,effectHeader_);Release(music_,musicHeader_);}
    void Play(SoundCue cue) {
        if(!effect_ || muted_ || suspended_) return;
        waveOutReset(effect_);
        if(effectHeader_.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(effect_,&effectHeader_,sizeof(effectHeader_));
        effectHeader_={};effectData_=ComposeEffect(cue);
        effectHeader_.lpData=reinterpret_cast<LPSTR>(effectData_.data());effectHeader_.dwBufferLength=static_cast<DWORD>(effectData_.size()*2);
        if(waveOutPrepareHeader(effect_,&effectHeader_,sizeof(effectHeader_))==MMSYSERR_NOERROR)
            waveOutWrite(effect_,&effectHeader_,sizeof(effectHeader_));
    }
    bool ToggleMute() {muted_=!muted_;Volume(music_,muted_?0:gain_);Volume(effect_,muted_?0:.55f);return muted_;}
    bool IsMuted() const {return muted_;}
    void Suspend(bool value) {
        if(suspended_==value) return;suspended_=value;
        if(music_) {if(value) waveOutPause(music_);else waveOutRestart(music_);}
        if(value && effect_) waveOutReset(effect_);
    }
    void Update(float dt,bool night,bool modal) {
        const float target=night?.13f:modal?.16f:.22f;
        gain_+=(target-gain_)*(std::min)(1.f,dt*1.5f);Volume(music_,muted_?0:gain_);
    }
};
}
