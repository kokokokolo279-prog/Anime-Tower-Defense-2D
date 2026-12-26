#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#pragma comment(lib, "winmm.lib")

namespace koko {
inline void PlayEffect(int kind) {
    struct Slot { std::vector<unsigned char> wav; };
    static std::array<Slot, 8> slots;
    static unsigned cursor = 0;
    Slot& slot = slots[cursor++ % slots.size()];
    const int sampleRate = 22050;
    const float duration = kind == 3 ? 0.34f : (kind == 2 ? 0.26f : 0.12f);
    const int samples = static_cast<int>(sampleRate * duration);
    slot.wav.assign(44 + samples * 2, 0);
    auto put16 = [&](int p, std::uint16_t v) { slot.wav[p] = v & 255; slot.wav[p+1] = (v >> 8) & 255; };
    auto put32 = [&](int p, std::uint32_t v) { for(int i=0;i<4;++i) slot.wav[p+i] = (v >> (8*i)) & 255; };
    auto tag = [&](int p,const char* s){for(int i=0;i<4;++i)slot.wav[p+i]=static_cast<unsigned char>(s[i]);};
    tag(0,"RIFF"); put32(4,36+samples*2); tag(8,"WAVE"); tag(12,"fmt "); put32(16,16);
    put16(20,1); put16(22,1); put32(24,sampleRate); put32(28,sampleRate*2); put16(32,2); put16(34,16);
    tag(36,"data"); put32(40,samples*2);
    const float base[] = {520.0f, 880.0f, 660.0f, 390.0f, 180.0f};
    const float start = base[(kind>=0 && kind<5)?kind:0];
    for(int i=0;i<samples;++i){
        const float t=static_cast<float>(i)/sampleRate;
        const float fade=std::min(1.0f,static_cast<float>(i)/180.0f)*std::max(0.0f,1.0f-static_cast<float>(i)/samples);
        const float sweep=kind==2 ? 1.0f+1.4f*t : (kind==3 ? 1.0f-0.55f*t : 1.0f);
        const float wave=std::sin(6.2831853f*start*sweep*t);
        const std::int16_t value=static_cast<std::int16_t>(wave*fade*5000.0f);
        put16(44+i*2,static_cast<std::uint16_t>(value));
    }
    PlaySoundW(reinterpret_cast<LPCWSTR>(slot.wav.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
}
