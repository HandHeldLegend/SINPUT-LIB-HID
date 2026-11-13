/*
 * SINPUT-LIB-HID - Shared enums, structs, and USB device descriptor layout used by the API.
 *
 * Copyright (c) 2026 Hand Held Legend, LLC
 * Author: Mitchell Cairns
 *
 * SPDX-License-Identifier: MIT-0
 */

#ifndef SINPUT_LIB_TYPES_H
#define SINPUT_LIB_TYPES_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    SINPUT_INPUT_ID_INPUT   = 0x01u, // Input Report ID, used for SINPUT input data
    SINPUT_INPUT_ID_CMDDAT  = 0x02u, // Input report ID for command replies
    SINPUT_OUTPUT_ID_CMDDAT = 0x03u  // Output Haptic Report ID, used for haptics and commands
} sinput_report_id_t;

/**
 * @brief Result of configuration validation or operations that depend on a configured device.
 */
typedef enum
{
    SINPUT_CONFIG_OK = 0,
    /** Device config contains error params that have been overridden */
    SINPUT_CONFIG_ISSUES_OVERRIDE,
    /** Bad pointer or inconsistent arguments. */
    SINPUT_CONFIG_INVALID_ARG,
} sinput_config_status_t;

/** @brief Dual-motor / dual-frequency stereo haptic request (left and right channels). Host may send this or @ref sinput_stereo_rumble_s style; firmware should handle both. */
typedef struct
{
    struct
    {
        uint16_t frequency_1;
        uint16_t amplitude_1;
        uint16_t frequency_2;
        uint16_t amplitude_2;
    } left;
    struct
    {
        uint16_t frequency_1;
        uint16_t amplitude_1;
        uint16_t frequency_2;
        uint16_t amplitude_2;
    } right;
} sinput_stereo_haptics_s;

/** @brief Classic ERM rumble request (amplitude + brake bit per side). Host may send this or @ref sinput_stereo_haptics_s style; firmware should handle both. */
typedef struct
{
    struct
    {
        uint8_t amplitude;
        bool brake;
    } left;
    struct
    {
        uint8_t amplitude;
        bool brake;
    } right;
} sinput_stereo_rumble_s;

typedef enum
{
    SINPUT_CONNSTAT_PLUGGED_NO_BATTERY = 0, // Connected to a power source, no battery supported or available
    SINPUT_CONNSTAT_PLUGGED_CHARGING = 1,   // Connected to a power source, and the battery is charging
    SINPUT_CONNSTAT_PLUGGED_CHARGED = 2,    // Connected to a power source, and battery charging is done
    SINPUT_CONNSTAT_UNPLUGGED = 3,          // Device is unplugged from a power source (Running on battery power)
} sinput_connstat_t;

/**
 * @brief plug_status wire byte in the HID input report payload (hosts use 1–4; 0 is reserved).
 *
 * Firmware fills @ref sinput_power_s::connection_status with @ref sinput_connstat_t; the protocol
 * layer maps those values to these wire constants when building report ID 0x01 (see
 * @ref sinput_connstat_to_wire). SDL3 hidapi SINPUT uses the same 1–4 encoding.
 */
#define SINPUT_WIRE_PLUG_STATUS_UNKNOWN     0u /**< Not reported; hosts should treat power state as unknown. */
#define SINPUT_WIRE_PLUG_STATUS_NO_BATTERY  1u /**< External power, no battery present. */
#define SINPUT_WIRE_PLUG_STATUS_CHARGING    2u /**< External power, battery charging. */
#define SINPUT_WIRE_PLUG_STATUS_CHARGED     3u /**< External power, charge complete. */
#define SINPUT_WIRE_PLUG_STATUS_ON_BATTERY  4u /**< Running on battery (unplugged). */

/** @brief Maps @ref sinput_connstat_t to the plug_status byte placed on the wire. */
static inline uint8_t sinput_connstat_to_wire(sinput_connstat_t status)
{
    return (uint8_t)status + SINPUT_WIRE_PLUG_STATUS_NO_BATTERY;
}

/** @brief Charge percentage and USB/battery connection state for the input report. */
typedef struct
{
    uint8_t charge_percent;
    sinput_connstat_t connection_status;
} sinput_power_s;

/** @brief High-level gamepad identity class (aligned with SDL-style labels). */
typedef enum
{
    SINPUT_SDL_GAMEPAD_TYPE_UNKNOWN = 0,
    SINPUT_SDL_GAMEPAD_TYPE_STANDARD,
    SINPUT_SDL_GAMEPAD_TYPE_XBOX360,
    SINPUT_SDL_GAMEPAD_TYPE_XBOXONE,
    SINPUT_SDL_GAMEPAD_TYPE_PS3,
    SINPUT_SDL_GAMEPAD_TYPE_PS4,
    SINPUT_SDL_GAMEPAD_TYPE_PS5,
    SINPUT_SDL_GAMEPAD_TYPE_NINTENDO_PRO,
    SINPUT_SDL_GAMEPAD_TYPE_NINTENDO_JOYCON_LEFT,
    SINPUT_SDL_GAMEPAD_TYPE_NINTENDO_JOYCON_RIGHT,
    SINPUT_SDL_GAMEPAD_TYPE_NINTENDO_JOYCON_PAIR,
    SINPUT_SDL_GAMEPAD_TYPE_GAMECUBE,
    SINPUT_SDL_GAMEPAD_TYPE_STEAM, 
    SINPUT_SDL_GAMEPAD_TYPE_COUNT
} sinput_sdl_gamepad_type_t;

/** @brief Physical layout of face buttons for feature / host hints. */
typedef enum
{
    SINPUT_SDL_GAMEPAD_FACE_STYLE_UNKNOWN, // Xbox default
    SINPUT_SDL_GAMEPAD_FACE_STYLE_ABXY,    // Xbox Style
    SINPUT_SDL_GAMEPAD_FACE_STYLE_AXBY,    // GameCube Style
    SINPUT_SDL_GAMEPAD_FACE_STYLE_BAYX,    // Nintendo Style
    SINPUT_SDL_GAMEPAD_FACE_STYLE_SONY,    // PS4/PS5 Style
    SINPUT_SDL_GAMEPAD_FACE_STYLE_COUNT
} sinput_sdl_face_style_t;

/** @brief Describes whether controls are on a separate pad or integrated handheld. */
typedef enum
{
    SINPUT_GAMEPAD_FORMAT_JOYPAD,   // Separate gamepad body
    SINPUT_GAMEPAD_FORMAT_HANDHELD, // Controls are attached to console (Steam Deck etc)
    SINPUT_GAMEPAD_FORMAT_COUNT
} sinput_gamepad_format_t;

/**
 * @brief Static capability and identity published to the host (feature report) and used locally.
 *
 * Bitmasks describe which controls exist; polling and motion ranges describe sensor scaling hints.
 *
 * The human-readable product name is not stored here: hosts (including SDL3 and Steam Input) derive the
 * name from **USB string descriptors** on the wired path - your stack must expose the strings referenced
 * by the device descriptor indices (@c iManufacturer, @c iProduct, @c iSerialNumber). Over **Bluetooth HID**,
 * supply the analogous visible name via your Bluetooth stack (e.g. SDP HID record or GATT-visible device name).
 */
#pragma pack(push, 1)
typedef struct
{
    uint16_t polling_rate_us; // Polling rate in microseconds
    uint8_t mac_address[6];   // Device MAC address OR serial number
    struct
    {
        bool sewn;         // ABXY buttons, PS Style face buttons (grouping of 4)
        bool dpad;         // Up, Down, Left, Right dpad
        bool bumpers;      // Left and Right bumpers
        bool triggers;     // Left and Right DIGITAL triggers (ZL/ZR etc)
        bool grips_upper;  // Upper grouping of 2 grip buttons
        bool grips_lower;  // Lower grouping of 2 grip buttons
        bool start_select; // Has start+select buttons
        bool home;         // Has Home/Guide button
        bool share;        // Has Capture/Share button
        bool power;        // Has a power button
        bool misc1;        // Extra button 1
        bool misc2;        // Extra button 2
        bool misc3;        // Extra button 3
    } buttons;
    struct
    {
        bool touchpad_left;
        bool touchpad_right;
        bool single_surface; // Left and right are the two fingers of one touchpad, each with its own click
    } touchpads;
    struct
    {
        bool accelerometer;
        bool gyroscope;
        uint16_t accelerometer_g_range;
        uint16_t gyroscope_dps_range;
    } motion;
    struct
    {
        bool left;  // Right analog joystick supported
        bool right; // Left analog joystick supported
    } joysticks;
    struct
    {
        bool left;  // Left analog trigger supported
        bool right; // Right analog trigger supported
    } triggers;     // Analog triggers
    bool rumble;
    struct
    {
        bool player;   // Player LEDs supported
        bool joystick; // Joystick RGB LED supported
    } leds;
    uint8_t gamepad_format; // sinput_gamepad_format_t
    uint8_t gamepad_type; // sinput_sdl_gamepad_type_t
    uint8_t face_buttons_style; // sinput_sdl_face_style_t
} sinput_device_cfg_s;
#pragma pack(pop)

#define SINPUT_DEVICE_CFG_LEN sizeof(sinput_device_cfg_s)

/**
 * @brief Packed gamepad input state including digital buttons, analog joysticks, and analog triggers.
 *
 * Digital button bits are packed into 32 bits across four bytes (@c buttons_1 … @c buttons_4).
 * Bit meanings follow a south/east/west/north face layout plus d-pad, shoulders, system, grip, and touchpad bits.
 */
typedef struct
{
    struct
    {
        union
        {
            struct
            {
                uint8_t south : 1; // LSB
                uint8_t east : 1;
                uint8_t west : 1;
                uint8_t north : 1;
                uint8_t up : 1;
                uint8_t down : 1;
                uint8_t left : 1;
                uint8_t right : 1;
            };
            uint8_t buttons_1;
        };

        union
        {
            struct
            {
                uint8_t stick_left  : 1; // LSB
                uint8_t stick_right : 1;
                uint8_t l_bumper    : 1;
                uint8_t r_bumper    : 1;
                uint8_t l_trigger : 1;
                uint8_t r_trigger : 1;
                uint8_t l_grip_1 : 1;
                uint8_t r_grip_1 : 1;
            };
            uint8_t buttons_2;
        };

        union
        {
            struct
            {
                uint8_t start : 1; // LSB
                uint8_t select : 1;
                uint8_t guide : 1;
                uint8_t share : 1;
                uint8_t l_grip_2 : 1;
                uint8_t r_grip_2 : 1;
                uint8_t l_touchpad : 1;
                uint8_t r_touchpad : 1;
            };
            uint8_t buttons_3;
        };

        union
        {
            struct
            {
                uint8_t power : 1; // LSB
                uint8_t misc_1 : 1;
                uint8_t misc_2 : 1;
                uint8_t misc_3 : 1;

                uint8_t reserved : 4;
            };
            uint8_t buttons_4;
        };
    } buttons;

    struct
    {
        struct
        {
            int16_t x;
            int16_t y;
        } left;
        struct
        {
            int16_t x;
            int16_t y;
        } right;
    } joysticks;

    struct
    {
        uint16_t left;
        uint16_t right;
    } triggers;
} sinput_input_s;

/** @brief Gyroscope and accelerometer vectors with a microsecond sample timestamp. */
typedef struct
{
    uint64_t timestamp_us;
    struct
    {
        int16_t x;
        int16_t y;
        int16_t z;
    } gyro;

    struct
    {
        int16_t x;
        int16_t y;
        int16_t z;
    } accel;
} sinput_motion_s;

/** @brief Optional left/right touch surface coordinates and pressure. */
typedef struct
{
    struct
    {
        int16_t x;
        int16_t y;
        int16_t pressure;
    } left;
    struct
    {
        int16_t x;
        int16_t y;
        int16_t pressure;
    } right;
} sinput_touchpads_s;

/**
 * @brief USB device descriptor in wire layout (little-endian multi-byte fields as @c uint16_t).
 *
 * @note @c bLength must equal @c NS_USB_DEVICE_DESCRIPTOR_LEN (see @c ns_lib_hid.h). This struct is not a HID report descriptor.
 */
#pragma pack(push, 1)
typedef struct
{
    uint8_t bLength;         ///< Size of this descriptor in bytes.
    uint8_t bDescriptorType; ///< DEVICE Descriptor Type.
    uint16_t bcdUSB;         ///< BUSB Specification Release Number in Binary-Coded Decimal (i.e., 2.10 is 210H).

    uint8_t bDeviceClass;    ///< Class code (assigned by the USB-IF).
    uint8_t bDeviceSubClass; ///< Subclass code (assigned by the USB-IF).
    uint8_t bDeviceProtocol; ///< Protocol code (assigned by the USB-IF).
    uint8_t bMaxPacketSize0; ///< Maximum packet size for endpoint zero (only 8, 16, 32, or 64 are valid). For HS devices is fixed to 64.

    uint16_t idVendor;     ///< Vendor ID (assigned by the USB-IF).
    uint16_t idProduct;    ///< Product ID (assigned by the manufacturer).
    uint16_t bcdDevice;    ///< Device release number in binary-coded decimal.
    uint8_t iManufacturer; ///< Index of string descriptor describing manufacturer.
    uint8_t iProduct;      ///< Index of string descriptor describing product.
    uint8_t iSerialNumber; ///< Index of string descriptor describing the device's serial number.

    uint8_t bNumConfigurations; ///< Number of possible configurations.
} sinput_usb_device_descriptor_t;
#pragma pack(pop)

#ifdef __cplusplus
}
#endif

#endif