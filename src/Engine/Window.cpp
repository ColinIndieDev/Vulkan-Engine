#include "Window.hpp"

namespace Window {
    void Init(uint32_t width, uint32_t height, const std::string &title, bool vsync) {
        Title = title;
        Vsync = vsync;

        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        WindowPtr = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
        if (!WindowPtr) {
            fprintf(stderr, "Failed to create GLFW window\n");
            glfwTerminate();
            exit(-1);
        }
        glfwMakeContextCurrent(WindowPtr);
        glfwSwapInterval(vsync);

        glfwSetFramebufferSizeCallback(WindowPtr, FramebufferSizeCallback);
        glfwSetCursorPosCallback(WindowPtr, CursorPosCallback);
        glfwSetKeyCallback(WindowPtr, KeyCallback);

        glfwSetInputMode(WindowPtr, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        int w, h;
        glfwGetFramebufferSize(WindowPtr, &w, &h);
        ScreenWidth = w;
        ScreenHeight = h;
    }

    void Update() {
        glfwGetWindowSize(WindowPtr, (int *)&ScreenWidth, (int *)&ScreenHeight);
        float curTime = glfwGetTime();
        NbFrames++;
        if (curTime- LastTime >= 1.0) {
            Fps = NbFrames;
            NbFrames = 0;
            LastTime += 1.0f;
        }
        Dt = curTime - LastFrame;
        LastFrame = curTime;
    }

    bool ShouldClose() {
        return glfwWindowShouldClose(WindowPtr);
    }

    bool GetKeyPressed(int key) {
        return glfwGetKey(WindowPtr, key) == GLFW_PRESS;
    }

    void End() {
        glfwPollEvents();
    }

    void Close() {
        glfwSetWindowShouldClose(WindowPtr, true);
    }

    void Destroy() {
        glfwTerminate();
    }
}
