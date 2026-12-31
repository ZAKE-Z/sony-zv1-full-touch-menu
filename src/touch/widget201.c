/* Static ZV-1 2.01 WidgetSystem build. The input callback observes both
 * contacts and forwards every sample to the unmodified Sony routine. */
extern const char widget_start[] __attribute__((visibility("hidden")));
#ifndef A7C_WIDGET
#define ZV1_WIDGET 1
#include "native.c"
#endif

static long io(long n, long a, long b, long c) {
    register long r0 asm("r0") = a;
    register long r1 asm("r1") = b;
    register long r2 asm("r2") = c;
    register long r7 asm("r7") = n;
    asm volatile("svc 0" : "+r"(r0) : "r"(r1), "r"(r2), "r"(r7) : "memory","cc");
    return r0;
}

static int same(const char *s, const char *t) {
    while (*s && *s == *t) { ++s; ++t; }
    return *s == *t;
}

/* The UI libraries are relocated on each boot. Resolve their read-only
 * code mappings once on the first LCD press, after the UI has started. */
static void mapping(char *s, uint32_t *v, uint32_t *c) {
    uint32_t base = 0;
    for (int i = 0; i < 8; ++i) {
        char ch = *s++;
        if (ch >= '0' && ch <= '9') base = base * 16 + ch - '0';
        else if (ch >= 'a' && ch <= 'f') base = base * 16 + ch - 'a' + 10;
        else return;
    }
    if (!base || (base & 4095) || *s != '-') return;
    while (*s && *s != ' ') ++s;
    const char *prefix = " r-xp 00000000 ";
    while (*prefix) if (*s++ != *prefix++) return;
    while (*s && *s != '/') ++s;
    if (same(s, "/usr/lib/viewUnified2.so")) *v = base;
    if (same(s, "/usr/lib/CautionConfig.so")) *c = base;
}

static void resolve_ui(void) {
    uint32_t v = 0, c = 0;
    char buf[512], line[192];
    unsigned used = 0;
    long fd = io(5, (long)"/proc/self/maps", 0, 0);
    if (fd < 0) return;
    while (!v || !c) {
        long n = io(3, fd, (long)buf, sizeof buf);
        if (n <= 0) break;
        for (long i = 0; i < n; ++i) {
            if (buf[i] == '\n') {
                if (used >= 40 && used < sizeof line) {
                    line[used] = 0;
                    mapping(line, &v, &c);
                }
                used = 0;
            } else if (used < sizeof line) line[used++] = buf[i];
        }
    }
    io(6, fd, 0, 0);
    if (!v || !c) return;
#ifdef A7C_WIDGET
    if (rd32(v, A7_SETTING) != MT_VIEW_ENTRY ||
        rd32(v, A7_TAB) != v + A7_TAB_FN) return;
#else
    if (rd32(v, 0xb0c200) != MT_VIEW_ENTRY) return;
#endif
    view = v;
    caution = c;
    mt_life(1);
}

static inline void identify_widget(void) {
    if (!obj) obj = (uint32_t)widget_start - 0x14a0000u;
}

uint32_t widget_press(void *sys, void *msg) {
    identify_widget();
    if (!view && sys && msg && (uint32_t)sys == primary_widget_system())
        resolve_ui();
    return mt_full_press(sys, msg);
}

uint32_t widget_move(void *sys, void *msg) {
    identify_widget();
    return mt_full_move(sys, msg);
}

uint32_t widget_release(void *sys, void *msg) {
    identify_widget();
    return mt_full_release(sys, msg);
}
