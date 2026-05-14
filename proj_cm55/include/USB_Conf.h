#ifndef USB_CONF_H
#define USB_CONF_H

#define USB_DEBUG_LEVEL                         (2)

/* Audio playback + microphone + HID + CDC ACM uses 6 interfaces total. */
#define USB_MAX_NUM_IF                          (6)
#define USB_MAX_NUM_ALT_IF                      (12)
#define USB_MAX_NUM_IAD                         (4)
#define USB_MAX_NUM_MS_DESC                     (USB_MAX_NUM_IF)
#define USB_MAX_NUM_COMPONENTS                  (6)
#define USB_NUM_EPS                             (9)
#define USB_SUPPORT_TRANSFER_ISO                (1)
#define USB_DESC_BUFFER_SIZE                    (768)
#define USBD_OS_USE_USBD_X_INTERRUPT            (1)

#endif