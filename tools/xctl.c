// xctl.c — 轻量 X11 输入自动化（XTEST），用于本地启动游戏后点菜单/按键。
// 构建：cc -O2 -o build/xctl tools/xctl.c -lX11 -lXtst
// 用法：
//   xctl list
//   xctl move X Y
//   xctl click X Y [button]
//   xctl key <keysym-name>        (Return, space, Escape, F5 ...)
//   xctl type <ascii-text>        (仅字母数字与常见符号)
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Display* dpy;

static void flush_sleep(int ms) {
    XFlush(dpy);
    usleep(ms * 1000);
}

static void do_move(int x, int y) {
    XTestFakeMotionEvent(dpy, -1, x, y, CurrentTime);
    flush_sleep(60);
}

static void do_click(int x, int y, int button) {
    do_move(x, y);
    XTestFakeButtonEvent(dpy, (unsigned)button, True, CurrentTime);
    flush_sleep(50);
    XTestFakeButtonEvent(dpy, (unsigned)button, False, CurrentTime);
    flush_sleep(50);
}

static void do_key(const char* name) {
    KeySym ks = XStringToKeysym(name);
    if (ks == NoSymbol) { fprintf(stderr, "unknown keysym: %s\n", name); return; }
    KeyCode kc = XKeysymToKeycode(dpy, ks);
    if (!kc) { fprintf(stderr, "no keycode for %s\n", name); return; }
    XTestFakeKeyEvent(dpy, kc, True, CurrentTime);
    flush_sleep(30);
    XTestFakeKeyEvent(dpy, kc, False, CurrentTime);
    flush_sleep(30);
}

static void do_type(const char* text) {
    for (const char* p = text; *p; ++p) {
        char b[2] = {*p, 0};
        KeySym ks = *p == ' ' ? XK_space : XStringToKeysym(b);
        if (ks == NoSymbol) {
            // 数字
            ks = XK_0 + (*p - '0');
        }
        KeyCode kc = XKeysymToKeycode(dpy, ks);
        if (!kc) continue;
        int shift = (*p >= 'A' && *p <= 'Z');
        if (shift) XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_Shift_L), True, CurrentTime);
        XTestFakeKeyEvent(dpy, kc, True, CurrentTime);
        flush_sleep(15);
        XTestFakeKeyEvent(dpy, kc, False, CurrentTime);
        if (shift) XTestFakeKeyEvent(dpy, XKeysymToKeycode(dpy, XK_Shift_L), False, CurrentTime);
        flush_sleep(15);
    }
}

static void list_windows(Window w, int depth) {
    char* name = NULL;
    if (XFetchName(dpy, w, &name) && name) {
        XWindowAttributes a;
        if (XGetWindowAttributes(dpy, w, &a)) {
            printf("0x%08lx %dx%d+%d+%d map=%d %s\n", (unsigned long)w, a.width, a.height,
                   a.x, a.y, a.map_state, name);
        }
        XFree(name);
    }
    Window root, parent, *kids = NULL;
    unsigned int n = 0;
    if (XQueryTree(dpy, w, &root, &parent, &kids, &n)) {
        for (unsigned int i = 0; i < n && depth < 3; ++i) list_windows(kids[i], depth + 1);
        if (kids) XFree(kids);
    }
}

int main(int argc, char** argv) {
    dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "cannot open display\n"); return 1; }
    if (argc < 2) {
        fprintf(stderr, "usage: xctl list | move X Y | click X Y [btn] | key NAME | type TEXT\n");
        return 2;
    }
    if (strcmp(argv[1], "list") == 0) {
        list_windows(DefaultRootWindow(dpy), 0);
    } else if (strcmp(argv[1], "move") == 0 && argc >= 4) {
        do_move(atoi(argv[2]), atoi(argv[3]));
    } else if (strcmp(argv[1], "click") == 0 && argc >= 4) {
        do_click(atoi(argv[2]), atoi(argv[3]), argc > 4 ? atoi(argv[4]) : 1);
    } else if (strcmp(argv[1], "key") == 0 && argc >= 3) {
        do_key(argv[2]);
    } else if (strcmp(argv[1], "type") == 0 && argc >= 3) {
        do_type(argv[2]);
    } else {
        fprintf(stderr, "bad args\n");
        return 2;
    }
    XFlush(dpy);
    XCloseDisplay(dpy);
    return 0;
}
