// SecureOS-64 Device Driver Framework
// Generic driver interface for common peripheral devices

#ifndef DRIVERS_H
#define DRIVERS_H

#include "kernel.h"
#include "types.h"

// ============================================================================
// Driver Base Structure
// ============================================================================

typedef int (*driver_init_t)(void);
typedef int (*driver_shutdown_t)(void);
typedef int (*driver_ioctl_t)(int cmd, void *arg);
typedef int (*driver_read_t)(void *buf, size_t size);
typedef int (*driver_write_t)(const void *buf, size_t size);

struct driver_ops {
    driver_init_t init;
    driver_shutdown_t shutdown;
    driver_read_t read;
    driver_write_t write;
    driver_ioctl_t ioctl;
};

struct device_driver {
    const char *name;
    uint32_t type;
    uint32_t flags;
    struct driver_ops ops;
    void *private_data;
};

// Device types
#define DEVICE_TYPE_SERIAL   0x01
#define DEVICE_TYPE_KEYBOARD 0x02
#define DEVICE_TYPE_DISK     0x03
#define DEVICE_TYPE_USB      0x04
#define DEVICE_TYPE_NETWORK  0x05
#define DEVICE_TYPE_AUDIO    0x06

// Device flags
#define DEVICE_FLAG_READY    0x01
#define DEVICE_FLAG_BUSY     0x02
#define DEVICE_FLAG_ERROR    0x04

// ============================================================================
// Serial Port Driver (COM1)
// ============================================================================

#define SERIAL_PORT_COM1 0x3F8
#define SERIAL_PORT_COM2 0x2F8
#define SERIAL_PORT_COM3 0x3E8
#define SERIAL_PORT_COM4 0x2E8

// Serial port registers
#define SERIAL_DATA_PORT      0
#define SERIAL_INT_EN_PORT    1
#define SERIAL_BAUD_LO        0
#define SERIAL_BAUD_HI        1
#define SERIAL_INT_ID_PORT    2
#define SERIAL_CTRL_PORT      3
#define SERIAL_MODEM_PORT     4
#define SERIAL_STATUS_PORT    5

// Serial status bits
#define SERIAL_TX_READY   0x20
#define SERIAL_RX_READY   0x01

struct serial_device {
    uint16_t port;
    uint32_t baud_rate;
    uint8_t data_bits;
    uint8_t stop_bits;
    uint8_t parity;
};

int serial_init(void);
int serial_write(const uint8_t *data, size_t len);
int serial_read(uint8_t *data, size_t len);
int serial_ioctl(int cmd, void *arg);

// ============================================================================
// Keyboard Driver (PS/2)
// ============================================================================

#define PS2_KEYBOARD_PORT     0x60
#define PS2_CONTROLLER_PORT   0x64

#define PS2_SCANCODE_RELEASED 0x80
#define PS2_SCANCODE_EXTENDED 0xE0

#define KEY_BUFFER_SIZE 256

struct keyboard_state {
    uint8_t scancode_buffer[KEY_BUFFER_SIZE];
    uint16_t buffer_head;
    uint16_t buffer_tail;
    bool shift_pressed;
    bool ctrl_pressed;
    bool alt_pressed;
};

typedef struct {
    uint32_t keycode;
    char ascii;
    bool pressed;
    uint8_t modifiers;
} key_event_t;

int keyboard_init(void);
int keyboard_read_key(key_event_t *event);
int keyboard_ioctl(int cmd, void *arg);

// ============================================================================
// Disk Driver (ATA/SATA)
// ============================================================================

#define ATA_PRIMARY_BASE     0x1F0
#define ATA_SECONDARY_BASE   0x170

// ATA Command registers
#define ATA_DATA_PORT        0
#define ATA_ERROR_PORT       1
#define ATA_FEATURE_PORT     1
#define ATA_SECT_COUNT_PORT  2
#define ATA_ADDR1_PORT       3
#define ATA_ADDR2_PORT       4
#define ATA_ADDR3_PORT       5
#define ATA_DRIVE_HEAD_PORT  6
#define ATA_STATUS_PORT      7
#define ATA_COMMAND_PORT     7

// ATA Commands
#define ATA_CMD_READ         0x20
#define ATA_CMD_WRITE        0x30
#define ATA_CMD_IDENTIFY     0xEC
#define ATA_CMD_FLUSH        0xE7

// ATA Status bits
#define ATA_STATUS_ERR       0x01
#define ATA_STATUS_DRQ       0x08
#define ATA_STATUS_BUSY      0x80

struct disk_device {
    uint32_t base_port;
    uint32_t sector_size;
    uint64_t total_sectors;
    uint8_t drive_number;
};

typedef struct {
    uint64_t lba;
    uint32_t count;
    uint8_t *buffer;
} disk_io_request_t;

int disk_init(void);
int disk_read(uint64_t sector, uint32_t count, void *buffer);
int disk_write(uint64_t sector, uint32_t count, const void *buffer);
int disk_identify(struct disk_device *info);

// ============================================================================
// USB Driver Framework
// ============================================================================

#define USB_MAX_DEVICES 128

#define USB_SPEED_LOW     0x00
#define USB_SPEED_FULL    0x01
#define USB_SPEED_HIGH    0x02
#define USB_SPEED_SUPER   0x03

#define USB_TRANSFER_CTRL  0
#define USB_TRANSFER_BULK  1
#define USB_TRANSFER_INT   2
#define USB_TRANSFER_ISO   3

struct usb_device {
    uint8_t address;
    uint8_t speed;
    uint16_t vendor_id;
    uint16_t product_id;
    uint16_t max_packet_size;
};

struct usb_endpoint {
    uint8_t address;
    uint8_t type;
    uint16_t max_packet;
    uint8_t interval;
};

struct usb_transfer {
    struct usb_endpoint endpoint;
    void *buffer;
    uint32_t length;
    uint32_t actual_length;
    int status;
};

int usb_init(void);
int usb_enumerate(void);
int usb_device_connect(struct usb_device *dev);
int usb_device_disconnect(struct usb_device *dev);
int usb_transfer_submit(struct usb_transfer *transfer);

// ============================================================================
// Network Driver Framework
// ============================================================================

#define NET_MAX_INTERFACES 4

#define NET_SPEED_10MB    10
#define NET_SPEED_100MB   100
#define NET_SPEED_1000MB  1000

#define NET_DUPLEX_HALF   0
#define NET_DUPLEX_FULL   1

#define MAC_ADDR_LEN 6
#define IPV4_ADDR_LEN 4

typedef struct {
    uint8_t addr[MAC_ADDR_LEN];
} mac_addr_t;

typedef struct {
    uint8_t addr[IPV4_ADDR_LEN];
} ipv4_addr_t;

struct net_device {
    const char *name;
    uint16_t flags;
    uint32_t speed;
    uint8_t duplex;
    mac_addr_t mac_addr;
    ipv4_addr_t ip_addr;
    ipv4_addr_t netmask;
    ipv4_addr_t gateway;
};

struct net_packet {
    void *data;
    uint32_t length;
    uint32_t flags;
    struct net_device *device;
};

int net_init(void);
int net_register_device(struct net_device *dev);
int net_send_packet(struct net_packet *pkt);
int net_receive_packet(struct net_packet *pkt);

// ============================================================================
// Audio Driver Framework
// ============================================================================

#define AUDIO_MAX_DEVICES 2

#define AUDIO_FORMAT_PCM      0x01
#define AUDIO_FORMAT_COMPRESSED 0x02

#define AUDIO_SAMPLE_RATE_44100  44100
#define AUDIO_SAMPLE_RATE_48000  48000
#define AUDIO_SAMPLE_RATE_96000  96000

#define AUDIO_BITS_16 16
#define AUDIO_BITS_24 24
#define AUDIO_BITS_32 32

struct audio_format {
    uint32_t sample_rate;
    uint8_t bits_per_sample;
    uint8_t channels;
    uint8_t format;
};

struct audio_buffer {
    void *data;
    uint32_t size;
    uint32_t position;
    struct audio_format format;
};

int audio_init(void);
int audio_open_device(uint8_t device_id);
int audio_configure(struct audio_format *fmt);
int audio_play(struct audio_buffer *buffer);
int audio_record(struct audio_buffer *buffer);

// ============================================================================
// Generic Driver Management
// ============================================================================

#define MAX_DEVICES 32

struct device_manager {
    struct device_driver devices[MAX_DEVICES];
    uint32_t device_count;
    uint32_t initialized;
};

int driver_register(struct device_driver *driver);
int driver_unregister(const char *name);
struct device_driver *driver_find(const char *name);
int driver_call_init(const char *name);
int driver_call_shutdown(const char *name);

// ============================================================================
// Driver Initialization Entry Points
// ============================================================================

void init_all_drivers(void);
void shutdown_all_drivers(void);

#endif // DRIVERS_H
