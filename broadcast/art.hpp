#pragma once
#include <ImageIO/ImageIO.h>
#include <CoreGraphics/CoreGraphics.h>
#include <OpenGL/gl3.h>
#include <map>
struct Album {
    map<int,vector<unsigned char>> cache;
    array<int,8> lot;
    int shown=-1;
    GLuint tex=0;
    Album(){lot.fill(-1);}
    void reset(){cache.clear();lot.fill(-1);shown=-1;}
    void store(int id,const unsigned char*data,size_t size){
        if(!data||!size||size>1500000||id<0)return;
        if(cache.size()>=10)cache.erase(cache.begin());
        cache[id]={data,data+size}; if(id==shown)shown=-1;
    }
#ifndef TEST
    void draw(int p){
        int id=lot[p];
        if(id<0||!cache.count(id))return;
        if(id!=shown){
            auto &v=cache.at(id);
            auto bytes=CFDataCreate(nullptr,v.data(),v.size());
            auto src=CGImageSourceCreateWithData(bytes,nullptr);CFRelease(bytes);
            if(!src)return;
            int side=256;
            auto number=CFNumberCreate(nullptr,kCFNumberIntType,&side);
            const void* keys[]={kCGImageSourceCreateThumbnailFromImageAlways,kCGImageSourceThumbnailMaxPixelSize};
            const void* vals[]={kCFBooleanTrue,number};
            auto opts=CFDictionaryCreate(nullptr,keys,vals,2,nullptr,nullptr);
            auto image=CGImageSourceCreateThumbnailAtIndex(src,0,opts);
            CFRelease(opts);CFRelease(number);CFRelease(src);
            if(!image){cache.erase(id);return;}
            vector<unsigned char> pixels(side*side*4);
            auto cs=CGColorSpaceCreateDeviceRGB();
            auto ctx=CGBitmapContextCreate(pixels.data(),side,side,8,4*side,cs,kCGImageAlphaPremultipliedLast);
            CGColorSpaceRelease(cs);
            if(!ctx){CGImageRelease(image);return;}
            CGContextDrawImage(ctx,CGRectMake(0,0,side,side),image);
            CGContextRelease(ctx);CGImageRelease(image);
            GLint prev;glGetIntegerv(GL_TEXTURE_BINDING_2D,&prev);
            if(!tex)glGenTextures(1,&tex);
            glBindTexture(GL_TEXTURE_2D,tex);
            glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            glBindTexture(GL_TEXTURE_2D,prev);shown=id;
        }
        ImGui::Image((ImTextureID)(intptr_t)tex,{150,150},{0,1},{1,0});
    }
    ~Album(){if(tex)glDeleteTextures(1,&tex);}
#endif
};
