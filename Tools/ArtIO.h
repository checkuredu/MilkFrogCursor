#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static CFURLRef file(const char *path) {
    return CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,strlen(path),false);
}
static CGImageRef load(const char *path) {
    CFURLRef url=file(path);
    CGImageSourceRef src=CGImageSourceCreateWithURL(url,NULL);
    CFRelease(url);
    if(!src){fprintf(stderr,"Missing source %s\n",path);exit(1);}
    CGImageRef im=CGImageSourceCreateImageAtIndex(src,0,NULL);
    CFRelease(src);
    if(!im) exit(1);
    return im;
}
static void save(CGContextRef ctx, const char *path) {
    CFURLRef url=file(path);
    CGImageDestinationRef dest=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,NULL);
    CFRelease(url);
    CGImageRef image=CGBitmapContextCreateImage(ctx);
    if(!dest||!image) exit(1);
    CGImageDestinationAddImage(dest,image,NULL);
    if(!CGImageDestinationFinalize(dest)) exit(1);
    CFRelease(dest);
    CGImageRelease(image);
}
static CGContextRef canvas(size_t side) {
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(NULL,side,side,8,4*side,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    return ctx;
}
