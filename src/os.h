// The few things that systems do differently: OpenGL's functions, a file as memory, a file put in the place of another.
#pragma once
#include <cstdio>
#include <string>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#ifndef TARGET_OS_IPHONE
#define TARGET_OS_IPHONE 0
#endif
#if TARGET_OS_IPHONE
#include <OpenGLES/ES3/gl.h>
#include <OpenGLES/ES3/glext.h>
#define SHADER_HEAD "#version 300 es\nprecision highp float;precision highp int;precision highp sampler2D;precision highp sampler2DShadow;\n"
#else
#if defined(__APPLE__)
#include <OpenGL/gl3.h>
#else
#include "gl_load.h"
#endif
#define SHADER_HEAD "#version 410 core\n"
#endif
#ifdef _WIN32
bool putInPlace(const char* from, const char* to);   // gl_load.cpp; Windows' own rename refuses when TO is there already
#else
inline bool putInPlace(const char* from, const char* to) { return rename(from, to) == 0; }
#endif
