#pragma once

#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdbool.h>

const char *ceWindowTitle   = "Empty";
uint32_t    ceWindowWidth   = 0;
uint32_t    ceWindowHeight  = 0;
bool        ceWindowVsync   = true;
GLFWwindow *ceWindowHandle  = NULL;

uint32_t    ceWindowNFrames     = 0;
float       ceWindowLastTime    = 0.0f;
float       ceWindowLastFrame   = 0.0f;
float       ceWindowFirstFrame  = 0.0f;
float       ceWindowDt          = 0.0f;
uint32_t    ceWindowFps         = 0;

void (*ceWindowFramebufferSizeCallback) (GLFWwindow *, int, int)            = NULL;
void (*ceWindowCursorPosCallback)       (GLFWwindow *, double, double)      = NULL;
void (*ceWindowKeyCallback)             (GLFWwindow *, int, int, int, int)  = NULL;

void ceWindowInit   (uint32_t width, uint32_t height, const char *title, bool vsync);
void ceWindowClose  ();
void ceWindowDestroy();

void ceWindowUpdate ();
void ceWindowEnd    ();

bool ceWindowShouldClose();

bool ceWindowGetKeyPressed(int key);
