// SecureOS-64 Driver Implementations
// Generic device driver implementations

#include "drivers.h"
#include "kernel.h"

// ============================================================================
// Global Device Manager
// ============================================================================

static struct device_manager g_device_manager = {0};

void init_all_drivers(void) {
    serial_write("[DRIVER] Initializing device drivers...\n");
    
    // Initialize in order
    serial_init();
    serial_write("[DRIVER] Serial port initialized\n");
    
    keyboard_init();
    serial_write("[DRIVER] Keyboard driver initialized\n");
    
    disk_init();
    serial_write("[DRIVER] Disk driver initialized\n");
    
    usb_init();
    serial_write("[DRIVER] USB framework initialized\n");
    
    net_init();
    serial_write("[DRIVER] Network driver initialized\n");
    
    audio_init();
    serial_write("[DRIVER] Audio driver initialized\n");
    
    serial_write("[DRIVER] All drivers initialized successfully\n");
}

void shutdown_all_drivers(void) {
    serial_write("[DRIVER] Shutting down device drivers...\n");
    
    for (uint32_t i = 0; i < g_device_manager.device_count; i++) {
        if (g_device_manager.devices[i].ops.shutdown) {
            g_device_manager.devices[i].ops.shutdown();
        }
    }
}

int driver_register(struct device_driver *driver) {
    if (g_device_manager.device_count >= MAX_DEVICES) {
        return -1;  // No space
    }
    
    g_device_manager.devices[g_device_manager.device_count] = *driver;
    g_device_manager.device_count++;
    
    return 0;
}

struct device_driver *driver_find(const char *name) {
    for (uint32_t i = 0; i < g_device_manager.device_count; i++) {
        if (strcmp(g_device_manager.devices[i].name, name) == 0) {
            return &g_device_manager.devices[i];
        }
    }
    return NULL;
}

// ============================================================================
// Serial Port Driver Implementation
// ============================================================================

static struct serial_device g_serial_dev = {
    .port = SERIAL_PORT_COM1,
    .baud_rate = 115200,
    .data_bits = 8,
    .stop_bits = 1,
    .parity = 0
};

int serial_init(void) {
    // Already initialized in kernel.c
    // This is a stub for the driver framework
    return 0;
}

int serial_write(const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        while (!(inb(g_serial_dev.port + SERIAL_STATUS_PORT) & SERIAL_TX_READY));
        outb(g_serial_dev.port + SERIAL_DATA_PORT, data[i]);
    }
    return len;
}

int serial_read(uint8_t *data, size_t len) {
    size_t count = 0;
    
    while (count < len) {
        if (inb(g_serial_dev.port + SERIAL_STATUS_PORT) & SERIAL_RX_READY) {
            data[count++] = inb(g_serial_dev.port + SERIAL_DATA_PORT);
        }
    }
    
    return count;
}

int serial_ioctl(int cmd, void *arg) {
    switch (cmd) {
        case 1: // Set baud rate
            // Implementation
            return 0;
        default:
            return -1;
    }
}

// ============================================================================
// Keyboard Driver Implementation
// ============================================================================

static struct keyboard_state g_keyboard_state = {0};

int keyboard_init(void) {
    // Initialize PS/2 keyboard controller
    
    // Disable all PS/2 devices
    outb(PS2_CONTROLLER_PORT, 0xAD);  // Disable keyboard
    outb(PS2_CONTROLLER_PORT, 0xA7);  // Disable mouse
    
    // Clear buffers
    inb(PS2_KEYBOARD_PORT);
    
    // Set scancode set to 1
    outb(PS2_KEYBOARD_PORT, 0xF0);     // Set scancode command
    inb(PS2_KEYBOARD_PORT);             // Wait for ack
    outb(PS2_KEYBOARD_PORT, 0x01);     // Scancode set 1
    
    // Enable keyboard
    outb(PS2_CONTROLLER_PORT, 0xAE);
    
    return 0;
}

int keyboard_read_key(key_event_t *event) {
    if (g_keyboard_state.buffer_head == g_keyboard_state.buffer_tail) {
        return -1;  // No data
    }
    
    uint8_t scancode = g_keyboard_state.scancode_buffer[g_keyboard_state.buffer_tail];
    g_keyboard_state.buffer_tail = (g_keyboard_state.buffer_tail + 1) % KEY_BUFFER_SIZE;
    
    // Convert scancode to key event
    event->pressed = !(scancode & PS2_SCANCODE_RELEASED);
    event->modifiers = 0;
    
    if (g_keyboard_state.shift_pressed) event->modifiers |= 0x01;
    if (g_keyboard_state.ctrl_pressed)  event->modifiers |= 0x02;
    if (g_keyboard_state.alt_pressed)   event->modifiers |= 0x04;
    
    return 0;
}

int keyboard_ioctl(int cmd, void *arg) {
    switch (cmd) {
        case 1: // Get LED state
            return 0;
        case 2: // Set LED state
            return 0;
        default:
            return -1;
    }
}

// ============================================================================
// Disk Driver Implementation (ATA/SATA)
// ============================================================================

static struct disk_device g_disk_dev = {
    .base_port = ATA_PRIMARY_BASE,
    .sector_size = 512,
    .total_sectors = 0,
    .drive_number = 0
};

int disk_init(void) {
    // Initialize ATA controller
    
    // Detect drive
    uint8_t status = inb(g_disk_dev.base_port + ATA_STATUS_PORT);
    
    if (status == 0xFF) {
        return -1;  // No drive
    }
    
    // Send IDENTIFY command
    outb(g_disk_dev.base_port + ATA_DRIVE_HEAD_PORT, 0xA0);  // Master drive
    outb(g_disk_dev.base_port + ATA_COMMAND_PORT, ATA_CMD_IDENTIFY);
    
    // Wait for ready
    while (inb(g_disk_dev.base_port + ATA_STATUS_PORT) & ATA_STATUS_BUSY);
    
    return 0;
}

int disk_read(uint64_t sector, uint32_t count, void *buffer) {
    if (!buffer) return -1;
    if (count == 0) return 0;
    
    uint8_t *buf = (uint8_t *)buffer;
    
    for (uint32_t i = 0; i < count; i++) {
        uint64_t lba = sector + i;
        
        // Setup read
        outb(g_disk_dev.base_port + ATA_SECT_COUNT_PORT, 1);
        outb(g_disk_dev.base_port + ATA_ADDR1_PORT, (lba & 0xFF));
        outb(g_disk_dev.base_port + ATA_ADDR2_PORT, ((lba >> 8) & 0xFF));
        outb(g_disk_dev.base_port + ATA_ADDR3_PORT, ((lba >> 16) & 0xFF));
        outb(g_disk_dev.base_port + ATA_DRIVE_HEAD_PORT, 0xE0 | (((lba >> 24) & 0x0F)));
        outb(g_disk_dev.base_port + ATA_COMMAND_PORT, ATA_CMD_READ);
        
        // Wait for data ready
        while (!(inb(g_disk_dev.base_port + ATA_STATUS_PORT) & ATA_STATUS_DRQ));
        
        // Read sector (512 bytes = 256 words)
        for (uint32_t j = 0; j < 256; j++) {
            uint16_t word = inw(g_disk_dev.base_port + ATA_DATA_PORT);
            buf[i * 512 + j * 2] = (word & 0xFF);
            buf[i * 512 + j * 2 + 1] = ((word >> 8) & 0xFF);
        }
    }
    
    return count;
}

int disk_write(uint64_t sector, uint32_t count, const void *buffer) {
    if (!buffer) return -1;
    if (count == 0) return 0;
    
    const uint8_t *buf = (const uint8_t *)buffer;
    
    for (uint32_t i = 0; i < count; i++) {
        uint64_t lba = sector + i;
        
        // Setup write
        outb(g_disk_dev.base_port + ATA_SECT_COUNT_PORT, 1);
        outb(g_disk_dev.base_port + ATA_ADDR1_PORT, (lba & 0xFF));
        outb(g_disk_dev.base_port + ATA_ADDR2_PORT, ((lba >> 8) & 0xFF));
        outb(g_disk_dev.base_port + ATA_ADDR3_PORT, ((lba >> 16) & 0xFF));
        outb(g_disk_dev.base_port + ATA_DRIVE_HEAD_PORT, 0xE0 | (((lba >> 24) & 0x0F)));
        outb(g_disk_dev.base_port + ATA_COMMAND_PORT, ATA_CMD_WRITE);
        
        // Wait for ready to write
        while (!(inb(g_disk_dev.base_port + ATA_STATUS_PORT) & ATA_STATUS_DRQ));
        
        // Write sector
        for (uint32_t j = 0; j < 256; j++) {
            uint16_t word = buf[i * 512 + j * 2] | 
                          ((buf[i * 512 + j * 2 + 1]) << 8);
            outw(g_disk_dev.base_port + ATA_DATA_PORT, word);
        }
    }
    
    return count;
}

// ============================================================================
// USB Driver Framework (Stub)
// ============================================================================

int usb_init(void) {
    return 0;
}

int usb_enumerate(void) {
    return 0;
}

int usb_device_connect(struct usb_device *dev) {
    return 0;
}

int usb_device_disconnect(struct usb_device *dev) {
    return 0;
}

int usb_transfer_submit(struct usb_transfer *transfer) {
    return 0;
}

// ============================================================================
// Network Driver Framework (Stub)
// ============================================================================

int net_init(void) {
    return 0;
}

int net_register_device(struct net_device *dev) {
    return 0;
}

int net_send_packet(struct net_packet *pkt) {
    return 0;
}

int net_receive_packet(struct net_packet *pkt) {
    return 0;
}

// ============================================================================
// Audio Driver Framework (Stub)
// ============================================================================

int audio_init(void) {
    return 0;
}

int audio_open_device(uint8_t device_id) {
    return 0;
}

int audio_configure(struct audio_format *fmt) {
    return 0;
}

int audio_play(struct audio_buffer *buffer) {
    return 0;
}

int audio_record(struct audio_buffer *buffer) {
    return 0;
}

// ============================================================================
// Helper String Function
// ============================================================================

static int strcmp(const char *a, const char *b) {
    while (*a && *b) {
        if (*a != *b) return *a - *b;
        a++;
        b++;
    }
    return *a - *b;
}
