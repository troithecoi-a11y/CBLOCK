/* Records how a controller reports each control, for src/platform/padmap.c.
 * Run it, then press what it asks for. The same text is saved to
 * build/padprobe.txt. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>

#define MAX_ELEMENTS 256

typedef struct element {
    unsigned page;
    unsigned usage;
    long     min;
    long     max;
    long     value;
    long     rest;
    IOHIDElementCookie cookie;
} element;

static element      g_el[MAX_ELEMENTS];
static int          g_count  = 0;
static long         g_events = 0;
static IOHIDDeviceRef g_device = NULL;
static FILE        *g_log    = NULL;

static void say(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    fflush(stdout);
    if (g_log) {
        va_start(args, fmt);
        vfprintf(g_log, fmt, args);
        va_end(args);
        fflush(g_log);
    }
}

static void pump(double seconds)
{
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, seconds, false);
}

static long property(IOHIDDeviceRef dev, CFStringRef key)
{
    CFTypeRef ref = IOHIDDeviceGetProperty(dev, key);
    long v = 0;

    if (ref && CFGetTypeID(ref) == CFNumberGetTypeID()) {
        CFNumberGetValue((CFNumberRef)ref, kCFNumberLongType, &v);
    }
    return v;
}

static void on_value(void *context, IOReturn result, void *sender,
                     IOHIDValueRef value)
{
    IOHIDElementCookie cookie;
    int i;

    (void)context;
    (void)result;
    (void)sender;
    cookie = IOHIDElementGetCookie(IOHIDValueGetElement(value));
    for (i = 0; i < g_count; ++i) {
        if (g_el[i].cookie == cookie) {
            g_el[i].value = (long)IOHIDValueGetIntegerValue(value);
            g_events += 1;
        }
    }
}

static void list_elements(void)
{
    CFArrayRef all;
    CFIndex i;

    all = IOHIDDeviceCopyMatchingElements(g_device, NULL, kIOHIDOptionsTypeNone);
    if (!all) {
        return;
    }
    for (i = 0; i < CFArrayGetCount(all) && g_count < MAX_ELEMENTS; ++i) {
        IOHIDElementRef el = (IOHIDElementRef)CFArrayGetValueAtIndex(all, i);
        unsigned page = IOHIDElementGetUsagePage(el);
        element *e;

        /* Standard axes and buttons only: skips motion sensor noise */
        if (IOHIDElementGetType(el) == kIOHIDElementTypeCollection ||
            (page != 1U && page != 9U && page != 2U && page != 12U)) {
            continue;
        }
        e = &g_el[g_count++];
        e->page   = page;
        e->usage  = IOHIDElementGetUsage(el);
        e->min    = (long)IOHIDElementGetLogicalMin(el);
        e->max    = (long)IOHIDElementGetLogicalMax(el);
        e->value  = 0;
        e->cookie = IOHIDElementGetCookie(el);
    }
    CFRelease(all);
}

static void read_all(void)
{
    CFArrayRef all;
    CFIndex i;
    int j;

    all = IOHIDDeviceCopyMatchingElements(g_device, NULL, kIOHIDOptionsTypeNone);
    if (!all) {
        return;
    }
    for (i = 0; i < CFArrayGetCount(all); ++i) {
        IOHIDElementRef el = (IOHIDElementRef)CFArrayGetValueAtIndex(all, i);
        IOHIDValueRef value = NULL;

        for (j = 0; j < g_count; ++j) {
            if (g_el[j].cookie == IOHIDElementGetCookie(el) &&
                IOHIDDeviceGetValue(g_device, el, &value) == kIOReturnSuccess &&
                value) {
                g_el[j].value = (long)IOHIDValueGetIntegerValue(value);
            }
        }
    }
    CFRelease(all);
}

/* How far an element is from rest, as a fraction of its range. */
static double moved(const element *e)
{
    double range = (double)(e->max - e->min);

    return (range > 0.0) ? labs(e->value - e->rest) / range : 0.0;
}

/* The PlayStation 3 pad stays silent over USB until it is asked twice. */
static void wake(void)
{
    static const unsigned char start[4] = { 0x42, 0x0C, 0x00, 0x00 };
    unsigned char buf[64];
    CFIndex len = (CFIndex)sizeof(buf);
    IOReturn got;
    IOReturn set;

    got = IOHIDDeviceGetReport(g_device, kIOHIDReportTypeFeature, 0xF2, buf, &len);
    set = IOHIDDeviceSetReport(g_device, kIOHIDReportTypeFeature, 0xF4, start,
                               (CFIndex)sizeof(start));
    say("WAKE read 0xF2 = 0x%08x, send 0xF4 = 0x%08x\n",
        (unsigned)got, (unsigned)set);
}

static void ask(const char *what)
{
    int tick;
    int i;
    int best = -1;
    int woke = 0;
    long events = g_events;

    say("Press and hold: %s\n", what);
    for (tick = 0; tick < 600 && best < 0; ++tick) {
        double most = 0.3;

        pump(0.05);
        for (i = 0; i < g_count; ++i) {
            double m = moved(&g_el[i]);

            /* Buttons first: pressure bytes move along with them */
            if (m > 0.3 && g_el[i].page == 9U) {
                best = i;
                break;
            }
            if (m > most && m <= 1.0) {
                most = m;
                best = i;
            }
        }
        if (tick == 200 && g_events == events && !woke) {
            wake();
            woke = 1;
        }
    }
    if (best < 0) {
        say("  %s: nothing seen, skipped\n", what);
        return;
    }
    say("  %s: page %u usage %u value %ld rest %ld range %ld..%ld\n", what,
        g_el[best].page, g_el[best].usage, g_el[best].value, g_el[best].rest,
        g_el[best].min, g_el[best].max);
    say("  release\n");
    for (tick = 0; tick < 200 && moved(&g_el[best]) > 0.2; ++tick) {
        pump(0.05);
    }
    pump(0.3);
}

int main(void)
{
    static const char *const controls[] = {
        "CROSS", "CIRCLE", "SQUARE", "TRIANGLE", "L1", "R1", "L2", "R2",
        "D-PAD UP", "D-PAD DOWN", "D-PAD LEFT", "D-PAD RIGHT", "START",
        "SELECT", "LEFT STICK right", "LEFT STICK down",
        "RIGHT STICK right", "RIGHT STICK down"
    };
    IOHIDManagerRef manager;
    CFSetRef devices = NULL;
    CFTypeRef name;
    char text[128] = "?";
    int i;

    g_log = fopen("build/padprobe.txt", "w");
    manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    IOHIDManagerSetDeviceMatching(manager, NULL);
    IOHIDManagerScheduleWithRunLoop(manager, CFRunLoopGetCurrent(),
                                    kCFRunLoopDefaultMode);
    say("Looking for a controller (plug it in)...\n");
    for (i = 0; i < 60 && !g_device; ++i) {
        devices = IOHIDManagerCopyDevices(manager);
        if (devices) {
            CFIndex n = CFSetGetCount(devices);
            const void **list = (const void **)malloc((size_t)n * sizeof(void *));
            CFIndex k;

            CFSetGetValues(devices, list);
            for (k = 0; k < n; ++k) {
                IOHIDDeviceRef d = (IOHIDDeviceRef)list[k];
                long page = property(d, CFSTR(kIOHIDPrimaryUsagePageKey));
                long usage = property(d, CFSTR(kIOHIDPrimaryUsageKey));

                if (page == 1 && (usage == 4 || usage == 5 || usage == 8)) {
                    g_device = d;
                    CFRetain(d);
                    break;
                }
            }
            free(list);
            CFRelease(devices);
        }
        if (!g_device) {
            pump(1.0);
        }
    }
    if (!g_device) {
        say("No controller found.\n");
        return 1;
    }
    name = IOHIDDeviceGetProperty(g_device, CFSTR(kIOHIDProductKey));
    if (name && CFGetTypeID(name) == CFStringGetTypeID()) {
        CFStringGetCString((CFStringRef)name, text, (CFIndex)sizeof(text),
                           kCFStringEncodingUTF8);
    }
    say("DEVICE vendor 0x%04lx product 0x%04lx name \"%s\"\n",
        property(g_device, CFSTR(kIOHIDVendorIDKey)),
        property(g_device, CFSTR(kIOHIDProductIDKey)), text);
    say("OPEN 0x%08x\n",
        (unsigned)IOHIDDeviceOpen(g_device, kIOHIDOptionsTypeNone));
    IOHIDDeviceRegisterInputValueCallback(g_device, on_value, NULL);
    IOHIDDeviceScheduleWithRunLoop(g_device, CFRunLoopGetCurrent(),
                                   kCFRunLoopDefaultMode);
    list_elements();
    say("ELEMENTS %d\n", g_count);
    say("Leave the controller alone for a moment...\n");
    read_all();
    pump(1.5);
    for (i = 0; i < g_count; ++i) {
        g_el[i].rest = g_el[i].value;
    }
    for (i = 0; i < (int)(sizeof(controls) / sizeof(controls[0])); ++i) {
        ask(controls[i]);
    }
    say("Done. %ld readings.\n", g_events);
    if (g_log) {
        fclose(g_log);
    }
    return 0;
}
