#include <string.h>

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>

#include "core/log.h"
#include "platform/input.h"
#include "platform/padmap.h"

#include "pad.h"

static IOHIDManagerRef         g_manager = NULL;
static IOHIDDeviceRef          g_device  = NULL;
static const cb_mac_pad_model *g_model   = NULL;
static cb_pad_state            g_state;

static long cb_pad_property(IOHIDDeviceRef dev, CFStringRef key)
{
    CFTypeRef ref;
    long v;

    v = 0;
    ref = IOHIDDeviceGetProperty(dev, key);
    if (ref && CFGetTypeID(ref) == CFNumberGetTypeID()) {
        CFNumberGetValue((CFNumberRef)ref, kCFNumberLongType, &v);
    }
    return v;
}

static void cb_pad_value(void *context, IOReturn result, void *sender,
                         IOHIDValueRef value)
{
    IOHIDElementRef element;

    (void)context;
    (void)result;
    (void)sender;
    /* Wide values are motion and pressure blocks, not one control */
    if (!g_model || IOHIDValueGetLength(value) > 4) {
        return;
    }
    element = IOHIDValueGetElement(value);
    cb_padmap_mac(&g_state, g_model, IOHIDElementGetUsagePage(element),
                  IOHIDElementGetUsage(element),
                  (s32)IOHIDValueGetIntegerValue(value),
                  (s32)IOHIDElementGetLogicalMin(element),
                  (s32)IOHIDElementGetLogicalMax(element));
}

static void cb_pad_added(void *context, IOReturn result, void *sender,
                         IOHIDDeviceRef device)
{
    const cb_mac_pad_model *model;
    long vendor;
    long product;

    (void)context;
    (void)result;
    (void)sender;
    if (g_device) {
        return;
    }
    vendor  = cb_pad_property(device, CFSTR(kIOHIDVendorIDKey));
    product = cb_pad_property(device, CFSTR(kIOHIDProductIDKey));
    model   = cb_padmap_mac_model((u32)vendor, (u32)product);
    if (!model) {
        cb_log_warn("Controller %04lx:%04lx is not supported yet "
                    "(see tools/padprobe_mac.c)", vendor, product);
        return;
    }
    g_device = device;
    g_model  = model;
    memset(&g_state, 0, sizeof(g_state));
    IOHIDDeviceRegisterInputValueCallback(device, cb_pad_value, NULL);
    cb_input_set_pad_connected(CB_TRUE);
    cb_log_info("Controller connected: %s", model->name);
}

static void cb_pad_removed(void *context, IOReturn result, void *sender,
                           IOHIDDeviceRef device)
{
    (void)context;
    (void)result;
    (void)sender;
    if (device != g_device) {
        return;
    }
    g_device = NULL;
    g_model  = NULL;
    memset(&g_state, 0, sizeof(g_state));
    cb_input_set_pad_connected(CB_FALSE); /* lets go of everything held */
    cb_log_info("Controller disconnected");
}

/* A dictionary matching one kind of game controller. */
static CFDictionaryRef cb_pad_matching(int usage)
{
    const void *keys[2];
    const void *values[2];
    CFDictionaryRef match;
    int page;

    page = 1; /* generic desktop */
    keys[0]   = CFSTR(kIOHIDDeviceUsagePageKey);
    keys[1]   = CFSTR(kIOHIDDeviceUsageKey);
    values[0] = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &page);
    values[1] = CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &usage);
    match = CFDictionaryCreate(kCFAllocatorDefault, keys, values, 2,
                               &kCFTypeDictionaryKeyCallBacks,
                               &kCFTypeDictionaryValueCallBacks);
    CFRelease(values[0]);
    CFRelease(values[1]);
    return match;
}

/* Let IOKit deliver whatever is waiting, without blocking. */
static void cb_pad_pump(void)
{
    int i;

    for (i = 0; i < 64; ++i) {
        if (CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.0, true) !=
            kCFRunLoopRunHandledSource) {
            break;
        }
    }
}

cb_bool cb_pad_open(void)
{
    static const int usages[3] = { 4, 5, 8 }; /* joystick, gamepad, multi-axis */
    const void *list[3];
    CFArrayRef matches;
    IOReturn opened;
    int i;

    g_manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (!g_manager) {
        return CB_FALSE;
    }
    for (i = 0; i < 3; ++i) {
        list[i] = cb_pad_matching(usages[i]);
    }
    matches = CFArrayCreate(kCFAllocatorDefault, list, 3,
                            &kCFTypeArrayCallBacks);
    IOHIDManagerSetDeviceMatchingMultiple(g_manager, matches);
    CFRelease(matches);
    for (i = 0; i < 3; ++i) {
        CFRelease(list[i]);
    }
    IOHIDManagerRegisterDeviceMatchingCallback(g_manager, cb_pad_added, NULL);
    IOHIDManagerRegisterDeviceRemovalCallback(g_manager, cb_pad_removed, NULL);
    IOHIDManagerScheduleWithRunLoop(g_manager, CFRunLoopGetCurrent(),
                                    kCFRunLoopDefaultMode);
    opened = IOHIDManagerOpen(g_manager, kIOHIDOptionsTypeNone);
    if (opened != kIOReturnSuccess) {
        cb_log_warn("Cannot read controllers (error 0x%08x). Check System "
                    "Settings, Privacy & Security, Input Monitoring.",
                    (unsigned)opened);
    }
    cb_pad_pump();
    return g_device ? CB_TRUE : CB_FALSE;
}

void cb_pad_poll(cb_bool focused)
{
    if (!g_manager) {
        return;
    }
    cb_pad_pump();
    if (g_device) {
        cb_padmap_deliver(&g_state, focused);
    }
}

void cb_pad_close(void)
{
    if (!g_manager) {
        return;
    }
    IOHIDManagerClose(g_manager, kIOHIDOptionsTypeNone);
    CFRelease(g_manager);
    g_manager = NULL;
    g_device  = NULL;
    g_model   = NULL;
    cb_input_set_pad_connected(CB_FALSE);
}
