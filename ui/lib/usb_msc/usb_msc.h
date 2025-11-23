#ifndef USB_MSC_H
#define USB_MSC_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize the USB Mass Storage Class interface.
void usb_msc_init(void);

// Stops the USB Mass Storage Class interface.
// Deinitializes TinyUSB device stack
void usb_msc_stop(void);

// Returns true if MSC interface is currently mounted/connected to a host.
bool usb_msc_is_mounted(void);

// Returns true if the MSC stack has been enabled.
bool usb_msc_is_active(void);

// True when the host has issued an eject/unmount request; call once to clear.
bool usb_msc_disable_pending(void);

// True when the cable/host disconnected after being mounted; call once to clear.
bool usb_msc_unplug_pending(void);

// Poll TinyUSB connection state to detect unplug events on platforms without callbacks.
void usb_msc_poll_connection(void);

#ifdef __cplusplus
}
#endif

#endif // USB_MSC_H
