#pragma once

#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdbool.h>

#define CE_WINDOW_VSYNC_ON true
#define CE_WINDOW_VSYNC_OFF false

extern const char *ceWindowTitle;
extern uint32_t    ceWindowWidth;
extern uint32_t    ceWindowHeight;
extern bool        ceWindowVsync;
extern GLFWwindow *ceWindowHandle;

extern uint32_t    ceWindowNFrames;
extern float       ceWindowLastTime;  
extern float       ceWindowLastFrame; 
extern float       ceWindowFirstFrame;
extern float       ceWindowDt;
extern uint32_t    ceWindowFps;

extern void (*ceWindowFramebufferSizeCallback) (GLFWwindow *, int, int);
extern void (*ceWindowCursorPosCallback)       (GLFWwindow *, double, double);
extern void (*ceWindowKeyCallback)             (GLFWwindow *, int, int, int, int);

void ceWindowInit   (uint32_t width, uint32_t height, const char *title, bool vsync);
void ceWindowClose  ();
void ceWindowDestroy();

void ceWindowUpdate ();
void ceWindowEnd    ();

bool ceWindowShouldClose();

bool ceWindowGetKeyPressed(int key);
