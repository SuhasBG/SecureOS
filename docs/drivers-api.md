# SecureOS-64 Device Driver API Documentation

## Overview

The SecureOS-64 device driver framework provides a generic, extensible interface for managing hardware peripherals. The framework supports multiple device types including serial ports, keyboards, disk drives, USB controllers, network interfaces, and audio devices.

## Architecture

### Driver Framework

The driver framework is built on a registration-based architecture where drivers register themselves with the kernel during initialization. This allows for dynamic driver loading and modular architecture.

**Key Components:**
- Device driver abstraction layer
- Driver registration and management system
- Device enumeration
- Interrupt-driven I/O support
- Error handling and recovery

### Device Types

The framework supports the following device types:

```c
enum device_type {
    DEVICE_SERIAL,      // Serial UART interfaces (COM ports)
    DEVICE_KEYBOARD,    // PS/2 and USB keyboards
    DEVICE_DISK,        // ATA/SATA disk drives
    DEVICE_USB,         // USB controllers and hubs
    DEVICE_NETWORK,     // Ethernet and WiFi adapters
    DEVICE_AUDIO        // Sound cards and audio devices
};
```

## Driver Structure

### Driver Descriptor

Every driver must provide a `driver_t` structure containing metadata and function pointers:

```c
struct driver_t {
    const char *name;              // Driver name (e.g., "serial_0")
    enum device_type type;         // Device type (see above)
    uint32_t version;              // Driver version (e.g., 0x010000 = v1.0.0)
    void *device_ptr;              // Pointer to device-specific data
    struct driver_ops_t *ops;      // Pointer to operations interface
};
```

### Driver Operations Interface

All drivers implement a standard operations interface:

```c
struct driver_ops_t {
    int (*init)(struct driver_t *driver);
    int (*cleanup)(struct driver_t *driver);
    int (*read)(struct driver_t *driver, uint64_t offset, void *buffer, uint32_t size);
    int (*write)(struct driver_t *driver, uint64_t offset, const void *buffer, uint32_t size);
    int (*ioctl)(struct driver_t *driver, uint32_t command, void *arg);
};
```

**Operations:**
- `init`: Initialize the driver and device
- `cleanup`: Clean up resources and shutdown the device
- `read`: Read data from the device
- `write`: Write data to the device
- `ioctl`: Execute device-specific control operations

## Driver Management

### Driver Registration

Register a driver with the kernel:

```c
int register_driver(struct driver_t *driver);
```

**Parameters:**
- `driver`: Pointer to initialized driver structure

**Returns:**
- `0` on success
- Non-zero error code on failure

**Example:**
```c
struct driver_t serial_driver = {
    .name = "serial_0",
    .type = DEVICE_SERIAL,
    .version = 0x010000,
    .device_ptr = &serial_device_0,
    .ops = &serial_ops
};

int result = register_driver(&serial_driver);
if (result != 0) {
    serial_write("Failed to register serial driver\n");
}
```

### Driver Unregistration

Unregister a driver from the kernel:

```c
int unregister_driver(const char *name);
```

**Parameters:**
- `name`: Name of the driver to unregister

**Returns:**
- `0` on success
- Non-zero error code on failure

### Driver Lookup

Get a reference to a registered driver:

```c
struct driver_t *get_driver(const char *name);
```

**Parameters:**
- `name`: Name of the driver

**Returns:**
- Pointer to driver structure on success
- `NULL` if not found

**Example:**
```c
struct driver_t *serial = get_driver("serial_0");
if (serial != NULL) {
    serial->ops->write(serial, 0, buffer, count);
}
```

### Device Enumeration

Enumerate all registered devices:

```c
int enumerate_devices(enum device_type type);
```

**Parameters:**
- `type`: Device type to enumerate (or `DEVICE_UNKNOWN` for all)

**Returns:**
- Number of devices found

## Built-in Drivers

### Serial Driver (UART)

Provides serial communication via 8250/16550-compatible UART devices.

**Name:** `serial_0` through `serial_3`
**Type:** `DEVICE_SERIAL`

**Features:**
- Configurable baud rates (9600, 19200, 38400, 57600, 115200)
- 8 data bits, 1 stop bit, no parity
- Hardware flow control support
- Interrupt-driven receive buffering
- TX empty interrupt handling

**Initialization:**
```c
int baud = 115200;
serial_driver.ops->ioctl(serial_driver, SERIAL_IOCTL_SETBAUD, &baud);
```

### Keyboard Driver

Supports PS/2 keyboards via the keyboard controller.

**Name:** `keyboard_0`
**Type:** `DEVICE_KEYBOARD`

**Features:**
- PS/2 protocol support
- Scancode to ASCII conversion
- Caps lock and shift key tracking
- Make/break code distinction
- Debouncing (handled by hardware)

**Reading Keys:**
```c
char key;
keyboard_driver.ops->read(keyboard_driver, 0, &key, 1);
```

### Disk Driver

Provides access to ATA/SATA hard drives and SSDs.

**Name:** `disk_0` through `disk_3`
**Type:** `DEVICE_DISK`

**Features:**
- LBA (Logical Block Addressing) mode
- 512-byte sector access
- DMA transfers
- Command queuing
- Error detection and recovery

**Reading Sectors:**
```c
uint8_t buffer[512];
// Read sector at LBA 100
disk_driver.ops->read(disk_driver, 100 * 512, buffer, 512);
```

### USB Driver

Manages USB host controllers and device enumeration.

**Name:** `usb_0` through `usb_3`
**Type:** `DEVICE_USB`

**Features:**
- UHCI, OHCI, and EHCI controller support
- Device enumeration
- Endpoint configuration
- Bulk and interrupt transfers
- Device hot-plug support

### Network Driver

Supports Ethernet and WiFi adapters.

**Name:** `eth_0` through `eth_3`, `wlan_0` through `wlan_3`
**Type:** `DEVICE_NETWORK`

**Features:**
- MAC address configuration
- Promiscuous mode support
- Frame transmission and reception
- Checksum offloading
- Link state monitoring

### Audio Driver

Provides PCM audio playback and recording.

**Name:** `audio_0` through `audio_3`
**Type:** `DEVICE_AUDIO`

**Features:**
- Multiple PCM formats (8/16/24/32-bit)
- Sample rate configuration (8kHz to 192kHz)
- Volume control
- Mute/unmute control
- Playback and recording

## Error Handling

Drivers should return standard error codes:

```
 0: Success
-1: Generic error
-2: Device not found
-3: Device busy
-4: Invalid argument
-5: I/O error
-6: Operation not supported
-7: Permission denied
-8: Out of memory
```

## Best Practices

### 1. Initialization Order

Drivers should initialize in dependency order:
1. Memory manager
2. Interrupt controller
3. Serial driver (for debug output)
4. Other drivers

### 2. Error Handling

Always check return values:
```c
int result = driver->ops->write(driver, 0, buffer, size);
if (result < 0) {
    // Handle error
    return result;
}
```

### 3. Resource Management

Clean up resources in the reverse order of allocation:
```c
int cleanup_driver(struct driver_t *driver) {
    // Release hardware resources
    release_interrupts(driver);
    release_memory(driver);
    release_io_ports(driver);
    
    // Unregister from kernel
    return unregister_driver(driver->name);
}
```

### 4. Thread Safety

Use spinlocks for critical sections in interrupt handlers:
```c
spinlock_t device_lock = SPINLOCK_INIT;

int read_device(struct driver_t *driver, ...) {
    spinlock_lock(&device_lock);
    // Access hardware
    spinlock_unlock(&device_lock);
}
```

### 5. Interrupt Handling

Register interrupt handlers during initialization:
```c
int init_driver(struct driver_t *driver) {
    // ... hardware setup ...
    
    // Register interrupt handler
    int irq = 4;  // IRQ number
    register_interrupt_handler(irq, &driver_interrupt_handler);
    
    return 0;
}
```

## Example: Writing a Custom Driver

Here's a template for creating a new device driver:

```c
// Custom device structure
struct my_device {
    uint32_t port;
    uint32_t irq;
    void *buffer;
};

// Driver operations
static int my_driver_init(struct driver_t *driver) {
    struct my_device *device = driver->device_ptr;
    // Initialize hardware
    // Register interrupts
    return 0;
}

static int my_driver_cleanup(struct driver_t *driver) {
    struct my_device *device = driver->device_ptr;
    // Release hardware
    // Unregister interrupts
    return 0;
}

static int my_driver_read(struct driver_t *driver, uint64_t offset,
                         void *buffer, uint32_t size) {
    struct my_device *device = driver->device_ptr;
    // Read from device at offset
    // Copy to buffer
    return size;  // Return bytes read
}

static int my_driver_write(struct driver_t *driver, uint64_t offset,
                          const void *buffer, uint32_t size) {
    struct my_device *device = driver->device_ptr;
    // Write to device at offset
    // Copy from buffer
    return size;  // Return bytes written
}

static int my_driver_ioctl(struct driver_t *driver, uint32_t command, void *arg) {
    switch (command) {
        case MY_IOCTL_COMMAND_1:
            // Handle command
            return 0;
        default:
            return -6;  // Not supported
    }
}

// Driver operations interface
static struct driver_ops_t my_driver_ops = {
    .init = my_driver_init,
    .cleanup = my_driver_cleanup,
    .read = my_driver_read,
    .write = my_driver_write,
    .ioctl = my_driver_ioctl
};

// Driver registration
int init_my_driver(void) {
    static struct my_device device = {
        .port = 0x280,
        .irq = 5
    };
    
    static struct driver_t driver = {
        .name = "mydev_0",
        .type = DEVICE_CUSTOM,
        .version = 0x010000,
        .device_ptr = &device,
        .ops = &my_driver_ops
    };
    
    return register_driver(&driver);
}
```

## Testing Drivers

The test suite includes comprehensive driver tests:

```bash
make test
```

Key test cases:
- Driver registration and unregistration
- Device enumeration
- Read/write operations
- Error handling
- Interrupt routing
- Device hot-plug/unplug

## Debugging

Enable debug output during development:

```c
#define DRIVER_DEBUG 1

#ifdef DRIVER_DEBUG
#define driver_debug(fmt, ...) \
    serial_printf("[DRIVER] " fmt "\n", ##__VA_ARGS__)
#else
#define driver_debug(fmt, ...)
#endif
```

Use GDB to debug driver issues:

```bash
make debug
```

Then in GDB:
```
(gdb) break my_driver_init
(gdb) continue
(gdb) step
(gdb) print driver->name
```

## Performance Considerations

### DMA Transfers

Use DMA for large data transfers to reduce CPU usage:

```c
int read_with_dma(struct driver_t *driver, uint64_t offset,
                  void *buffer, uint32_t size) {
    // Setup DMA transfer
    dma_setup(buffer, size, DMA_READ);
    
    // Initiate hardware read
    hw_start_transfer(offset, size);
    
    // Wait for completion
    while (!dma_is_complete()) {
        // Busy wait or sleep
    }
    
    return size;
}
```

### Interrupt Coalescing

Reduce interrupts for high-throughput devices:

```c
// Allow multiple completions before raising interrupt
hw_set_interrupt_coalesce(COALESCE_COUNT, COALESCE_TIME_US);
```

## References

- [Linux Kernel Driver Development](https://www.kernel.org/doc/html/latest/driver-api/)
- [Intel 8250 UART Specification](https://en.wikipedia.org/wiki/8250_UART)
- [ATA Specification](https://en.wikipedia.org/wiki/Parallel_ATA)
- [USB Specification](https://www.usb.org/documents)
- [PCI Express Specification](https://pcisig.com/)
