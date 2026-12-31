/*
 * module-letouch-fm.c - Direct Android Audio HAL FM routing module
 *
 * Target stack: PulseAudio 16.1 + pulseaudio-modules-droid-30 on
 * Volla Phone Quintus (algiz, MediaTek MT6877 / MT6635) running
 * Ubuntu Touch 24.04.5 LTS (arm64, kernel 4.19.325+).
 *
 * Acquires the existing "droid.handle.v1" handle from PulseAudio shared
 * state to create a direct Android Audio HAL 3.0 hardware audio patch
 * (AUDIO_DEVICE_IN_FM_TUNER -> AUDIO_DEVICE_OUT_WIRED_HEADSET), applies the
 * MT6877 FM headset gain table index (0..15) via set_audio_port_config,
 * exposes the /letouch/fm message handler (commands: "gain", "renew", "stop"),
 * and enforces an 18-second watchdog lease that unloads the module if the
 * controlling service stops renewing it.
 *
 * Experimental proof-of-concept; depends on private PulseAudio/droid structs
 * and vendor Audio HAL 3.0 behavior. No explicit license grant is declared in
 * the recovered source; review provenance before redistribution.
 */

#include <stdbool.h>
#include <string.h>
#include <sys/socket.h>

#include <pulse/rtclock.h>
#include <pulse/timeval.h>
#include <pulse/xmalloc.h>
#include <pulsecore/core.h>
#include <pulsecore/log.h>
#include <pulsecore/modargs.h>
#include <pulsecore/module.h>
#include <pulsecore/message-handler.h>
#include <pulsecore/namereg.h>
#include <pulsecore/sink.h>
#include <pulsecore/shared.h>

#include <droid/droid-util.h>

struct fm_route {
    pa_droid_hw_module *hal;
    audio_patch_handle_t patch;
    pa_time_event *expiry;
    bool handler_registered;
    int gain;
};

static const char *const arguments[] = { "activate", "gain", NULL };
static const char handler_path[] = "/letouch/fm";
static const int lease_seconds = 18;

static bool headset_available(pa_core *core) {
    pa_sink *sink = pa_namereg_get(core, "sink.primary_output", PA_NAMEREG_SINK);
    return sink && sink->active_port &&
           !strcmp(sink->active_port->name, "output-wired_headset");
}

const char *pa__get_version(void) {
    return "16.1";
}

bool pa__load_once(void) {
    return true;
}

static void expire(pa_mainloop_api *api, pa_time_event *event,
                   const struct timeval *when, void *data) {
    (void) api;
    (void) event;
    (void) when;
    pa_module_unload_request(data, true);
}

static int route_headset(struct fm_route *route, audio_devices_t output) {
    const unsigned int mask = AUDIO_PORT_CONFIG_SAMPLE_RATE |
                              AUDIO_PORT_CONFIG_CHANNEL_MASK |
                              AUDIO_PORT_CONFIG_FORMAT;
    struct audio_port_config source = {
        .role = AUDIO_PORT_ROLE_SOURCE,
        .type = AUDIO_PORT_TYPE_DEVICE,
        .config_mask = mask,
        .sample_rate = 48000,
        .channel_mask = AUDIO_CHANNEL_IN_STEREO,
        .format = AUDIO_FORMAT_PCM_16_BIT,
        .ext.device.type = AUDIO_DEVICE_IN_FM_TUNER,
    };
    struct audio_port_config sink = {
        .role = AUDIO_PORT_ROLE_SINK,
        .type = AUDIO_PORT_TYPE_DEVICE,
        .config_mask = mask,
        .sample_rate = 48000,
        .channel_mask = AUDIO_CHANNEL_OUT_STEREO,
        .format = AUDIO_FORMAT_PCM_16_BIT,
        .ext.device.type = output,
    };

    audio_hw_device_t *device = route->hal->device;
    return device->create_audio_patch(device, 1, &source, 1, &sink, &route->patch);
}

static void release_route(pa_module *module) {
    struct fm_route *route = module->userdata;
    if (!route)
        return;

    if (route->handler_registered)
        pa_message_handler_unregister(module->core, handler_path);
    if (route->expiry)
        module->core->mainloop->time_free(route->expiry);
    if (route->patch != AUDIO_PATCH_HANDLE_NONE) {
        audio_hw_device_t *device = route->hal->device;
        int status = device->release_audio_patch(device, route->patch);
        if (status)
            pa_log_error("LeTouch FM: audio patch release failed (%d)", status);
        else
            pa_log_notice("LeTouch FM: audio patch released");
    }

    pa_droid_hw_module_unref(route->hal);
    pa_xfree(route);
    module->userdata = NULL;
}

void pa__done(pa_module *module) {
    release_route(module);
}

static int set_gain(struct fm_route *route, int index) {
    const struct audio_port_config gain = {
        .role = AUDIO_PORT_ROLE_SINK,
        .type = AUDIO_PORT_TYPE_DEVICE,
        .config_mask = AUDIO_PORT_CONFIG_GAIN,
        .gain.mode = AUDIO_GAIN_MODE_JOINT,
        // MT6877 treats this FM gain as an index into its volume table.
        .gain.values = { index },
        .ext.device.type = AUDIO_DEVICE_OUT_WIRED_HEADSET,
    };
    int status = route->hal->device->set_audio_port_config(route->hal->device, &gain);
    if (status) {
        pa_log_error("LeTouch FM: FM gain request failed (%d)", status);
        return status;
    }
    route->gain = index;
    pa_log_notice("LeTouch FM: FM headset gain index %d accepted", index);
    return 0;
}

static int handle_message(const char *path, const char *message,
                          const pa_json_object *parameters, char **response, void *data) {
    (void) path;
    pa_module *module = data;
    struct fm_route *route = module->userdata;
    if (!strcmp(message, "stop")) {
        pa_module_unload_request(module, true);
    } else {
        if (!headset_available(module->core) || route->hal->state.mode != AUDIO_MODE_NORMAL) {
            pa_module_unload_request(module, true);
            return -1;
        }
        if (!strcmp(message, "gain")) {
            if (!parameters || pa_json_object_get_type(parameters) != PA_JSON_TYPE_INT)
                return -1;
            int64_t index = pa_json_object_get_int(parameters);
            if (index < 0 || index > 15 || (index != route->gain && set_gain(route, index)))
                return -1;
        } else if (strcmp(message, "renew")) {
            return -1;
        }
        pa_core_rttime_restart(module->core, route->expiry,
                               pa_rtclock_now() + lease_seconds * PA_USEC_PER_SEC);
    }
    *response = pa_xstrdup("null");
    return 0;
}

int pa__init(pa_module *module) {
    bool activate = false;
    uint32_t gain = 8;
    pa_modargs *args = pa_modargs_new(module->argument, arguments);
    if (!args)
        return -1;
    int activate_status = pa_modargs_get_value_boolean(args, "activate", &activate);
    int gain_status = pa_modargs_get_value_u32(args, "gain", &gain);
    pa_modargs_free(args);
    if (activate_status < 0 || gain_status < 0 || gain > 15)
        return -1;

    pa_droid_hw_module *hal = pa_shared_get(module->core, "droid.handle.v1");
    if (!hal || !hal->device ||
        hal->device->common.version < AUDIO_DEVICE_API_VERSION_3_0 ||
        !hal->device->create_audio_patch || !hal->device->release_audio_patch ||
        !hal->device->set_audio_port_config) {
        pa_log_error("LeTouch FM: existing HAL has no audio patch interface");
        return -1;
    }

    struct fm_route *route = pa_xnew0(struct fm_route, 1);
    route->hal = pa_droid_hw_module_ref(hal);
    route->patch = AUDIO_PATCH_HANDLE_NONE;
    module->userdata = route;
    route->expiry = pa_core_rttime_new(module->core, pa_rtclock_now() + lease_seconds * PA_USEC_PER_SEC,
                                      expire, module);
    if (!route->expiry) {
        release_route(module);
        return -1;
    }

    pa_log_notice("LeTouch FM: HAL patch interface found, version %#x, audio mode %d",
                  hal->device->common.version, hal->state.mode);
    if (!activate)
        return 0;
    if (!headset_available(module->core) || hal->state.mode != AUDIO_MODE_NORMAL) {
        pa_log_error("LeTouch FM: wired headset and normal audio mode are required");
        release_route(module);
        return -1;
    }

    int status = route_headset(route, AUDIO_DEVICE_OUT_WIRED_HEADSET);
    if (status || route->patch == AUDIO_PATCH_HANDLE_NONE) {
        pa_log_error("LeTouch FM: direct audio patch failed (%d, handle %d)", status, route->patch);
        release_route(module);
        return -1;
    }

    pa_log_notice("LeTouch FM: direct audio patch created, handle %d", route->patch);
    if (set_gain(route, gain)) {
        release_route(module);
        return -1;
    }
    pa_message_handler_register(module->core, handler_path, "LeTouch FM headset", handle_message, module);
    route->handler_registered = true;
    return 0;
}
