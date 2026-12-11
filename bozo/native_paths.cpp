#include "native_paths.h"
#include <exception>
#include <filesystem>
#include <system_error>
#ifdef _WIN32
#include <windows.h>
#endif

namespace vp2s {
namespace {
std::filesystem::path exeFolder(){
#ifdef _WIN32
    std::wstring buffer(32768,L'\0');
    const DWORD n=GetModuleFileNameW(nullptr,buffer.data(),DWORD(buffer.size()));
    if(!n || n>=buffer.size())return {};
    buffer.resize(n);
    return std::filesystem::path(buffer).parent_path();
#else
    std::error_code error;
    const auto exe=std::filesystem::read_symlink("/proc/self/exe",error);
    return error?std::filesystem::path{}:exe.parent_path();
#endif
}
}

const char *imagesRoot(const char *configured){
    static const std::string root=[configured]{
        const auto folder=exeFolder();
        std::error_code error;
        if(!folder.empty()){
            const auto local=folder/"data"/"bozo"/"images";
            // The rest of the runner opens these paths as narrow strings (the ANSI code page on Windows): a folder
            // name that page cannot spell falls back to the configured tree.
            if(std::filesystem::is_regular_file(local/"main.elf",error)){
                try{return local.string();}catch(const std::exception &){}
            }
        }
        return std::string(configured);
    }();
    return root.c_str();
}
}
