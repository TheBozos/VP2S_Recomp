// The Xbox button icons (bozo/native_pad_icons.h) on the disc's four icon pages: with PlayStation icons every picture
// is the disc's; with Xbox icons each picture changes inside its page's icon area only, and does change there. Usage:
// vp2s-bozo-pad-icons-check <textures dir> <textures.manifest> [folder: each Xbox picture as a .ppm, to look at].
#include "native_pad_icons.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <format>
#include <string>
namespace {
struct Area{vp2s::TextureKey key;int x,y,w,h;};
void write(const std::filesystem::path &file,const bozo::render::Texture &t){
    std::ofstream out(file,std::ios::binary);out<<"P6\n"<<t.width<<' '<<t.height<<"\n255\n";
    for(const auto v:t.rgba){const unsigned a=std::min(255u,(v>>24)*2);
        for(const int s:{0,8,16}){const unsigned c=(v>>s)&0xff;out.put(char((c*a+60*(255-a))/255));}}
}
}
int main(int argc,char **argv){
    if(argc<3){std::fprintf(stderr,"usage: %s <textures dir> <textures.manifest> [ppm folder]\n",argv[0]);return 2;}
    if(!std::filesystem::exists(argv[2])){std::printf("pad icons: no converted textures here (skipped)\n");return 0;}
    vp2s::NativeTextures textures{argv[1],argv[2]};
    const Area areas[]={{{0x00494853,0x41},104,126,152,130},{{0x00494853,0x3e},440,0,48,48},
                        {{0x6972756b,0x11c},0,0,106,28},{{0x6972756b,0x146},178,0,78,78}};
    int failures=0;
    for(const auto &a:areas){
        const auto asset=textures.load(a.key);const unsigned parts=asset->format==0x14?16:1;
        for(unsigned part=0;part<parts;++part){
            vp2s::setButtonIcons(vp2s::ButtonIcons::PlayStation);
            // The disc's picture: the asset's texels with this part's colours.
            std::vector<uint32_t> disc(asset->texels.size()/(asset->format==0?4:1));
            for(size_t i=0;i<disc.size();++i)disc[i]=asset->palette[asset->format==0x14?part*16+asset->texels[i]:asset->texels[i]];
            const auto plain=asset->picture(part);
            if(plain->rgba!=disc){std::printf("FAIL %08x:%x part %u: PlayStation picture is not the disc's\n",a.key.tag,a.key.index,part);++failures;}
            vp2s::setButtonIcons(vp2s::ButtonIcons::Xbox);
            const auto xbox=asset->picture(part);
            if(xbox->version==plain->version){std::printf("FAIL %08x:%x part %u: same version for both icon styles\n",a.key.tag,a.key.index,part);++failures;}
            size_t inside=0,outside=0;
            for(uint32_t y=0;y<asset->height;++y)for(uint32_t x=0;x<asset->width;++x){
                const size_t k=size_t(y)*asset->width+x;if(xbox->rgba[k]==disc[k])continue;
                if(int(x)>=a.x && int(x)<a.x+a.w && int(y)>=a.y && int(y)<a.y+a.h)++inside;else ++outside;}
            // A part that colours the whole area alike (an empty palette part) has no symbols to change.
            bool alike=true;
            for(int y=a.y;y<a.y+a.h && alike;++y)for(int x=a.x;x<a.x+a.w;++x)if(disc[size_t(y)*asset->width+x]!=disc[size_t(a.y)*asset->width+a.x]){alike=false;break;}
            if(outside || (inside<200 && !alike)){std::printf("FAIL %08x:%x part %u: %zu pixels changed inside, %zu outside\n",a.key.tag,a.key.index,part,inside,outside);++failures;}
            if(argc>3)write(std::filesystem::path(argv[3])/std::format("{:08x}_{:x}_part{}.ppm",a.key.tag,a.key.index,part),*xbox);
        }
    }
    // A page without buttons is left alone.
    vp2s::setButtonIcons(vp2s::ButtonIcons::Xbox);
    if(vp2s::hasPadIcons({0x00494853,0x3d})){std::printf("FAIL 00494853:3d listed as an icon page\n");++failures;}
    std::printf(failures?"pad icons: %d failures\n":"pad icons: ok\n",failures);
    return failures?1:0;
}
