#pragma once
#include "World.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <cstdio>
namespace glass {
constexpr auto flags=kCGImageAlphaPremultipliedFirst | (uint32_t)kCGBitmapByteOrder32Little;
inline void texture(World& w, const char* path){
 auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path,strlen(path),false);
 auto source=CGImageSourceCreateWithURL(url,nullptr); CFRelease(url);
 if(!source){fprintf(stderr,"Missing art %s\n",path);exit(1);}
 auto im=CGImageSourceCreateImageAtIndex(source,0,nullptr);
 auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
 auto ctx=CGBitmapContextCreate(w.base.data(),w.n,w.n,8,w.n*4,space,flags);
 CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
 CGContextDrawImage(ctx,CGRectMake(0,0,w.n,w.n),im);
 CGContextRelease(ctx);CGColorSpaceRelease(space);CGImageRelease(im);CFRelease(source);
}
inline void loadFrog(World& w, const char* path){
 World small(std::max(64,int(w.n*.21f)));texture(small,path);
 w.skinSize=small.n; w.skin=std::move(small.base);
}
}
