#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace lagi {
// Raw row-major 3x4 16.16 affine transforms. Cache the inverse of the
// actual quantized 3x3 basis, not a separately quantized inverse matrix.
// Subtract camera translation before multiplying; round only final words.
class NativeViewInverse {
    struct Entry {
        std::array<std::int32_t,9> key{};
        std::array<double,9> inverse{};
        bool occupied=false,valid=false;
    };
    std::array<Entry,2> entries_{};
    unsigned next_=0;
    unsigned builds_=0;
    static bool invert(Entry& e) {
        const auto& k=e.key;
        const double a=k[0]/65536.0,b=k[1]/65536.0,c=k[2]/65536.0;
        const double d=k[3]/65536.0,f=k[4]/65536.0,g=k[5]/65536.0;
        const double h=k[6]/65536.0,i=k[7]/65536.0,j=k[8]/65536.0;
        const double det=a*(f*j-g*i)-b*(d*j-g*h)+c*(d*i-f*h);
        if(!std::isfinite(det) || std::fabs(det)<1e-8)return false;
        const double s=1.0/det;
        e.inverse={ (f*j-g*i)*s,(c*i-b*j)*s,(b*g-c*f)*s,
                    (g*h-d*j)*s,(a*j-c*h)*s,(c*d-a*g)*s,
                    (d*i-f*h)*s,(b*h-a*i)*s,(a*f-b*d)*s };
        return true;
    }
    const Entry& get(const std::int32_t* view) {
        const std::array<std::int32_t,9> key={
            view[0],view[1],view[2],view[4],view[5],view[6],view[8],view[9],view[10]};
        for(const auto& e:entries_)if(e.occupied && e.key==key)return e;
        auto& e=entries_[next_++%entries_.size()];
        e.key=key;e.occupied=true;e.valid=invert(e);++builds_;
        return e;
    }
    static bool word(double value,std::int32_t& out) {
        const double rounded=value>=0.0?value+0.5:value-0.5;
        // Conversion truncates toward zero. Do not cast out-of-range/NaN.
        if(!std::isfinite(rounded) ||
           rounded>=double(std::numeric_limits<std::int32_t>::max())+1.0 ||
           rounded<=double(std::numeric_limits<std::int32_t>::min())-1.0)return false;
        out=static_cast<std::int32_t>(rounded);return true;
    }
public:
    unsigned builds() const{return builds_;}
    bool remove(const std::int32_t view[12],const std::int32_t current[12],
                std::int32_t out[12]) {
        const auto& e=get(view);
        if(!e.valid)return false;
        std::array<std::int32_t,12> result{};
        for(unsigned col=0;col<4;++col) {
            const double x=double(current[col])-(col==3?double(view[3]):0.0);
            const double y=double(current[4+col])-(col==3?double(view[7]):0.0);
            const double z=double(current[8+col])-(col==3?double(view[11]):0.0);
            for(unsigned row=0;row<3;++row) {
                const auto* r=e.inverse.data()+row*3;
                if(!word(r[0]*x+r[1]*y+r[2]*z,result[row*4+col]))return false;
            }
        }
        for(unsigned n=0;n<12;++n)out[n]=result[n];
        return true;
    }
};
}
