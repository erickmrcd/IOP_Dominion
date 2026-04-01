#pragma once

#include <stdint.h>

#ifndef IOP_ENABLE_SERIAL_LOG
#define IOP_ENABLE_SERIAL_LOG 1
#endif

#ifndef IOP_LOG_LEVEL
#define IOP_LOG_LEVEL 2
#endif

#ifndef IOP_SELF_TEST_AUTOSTART
#define IOP_SELF_TEST_AUTOSTART 0
#endif

#ifndef IOP_SELF_TEST_BOOT_HOLD
#define IOP_SELF_TEST_BOOT_HOLD 1
#endif

#ifndef IOP_ENABLE_DISPLAY
#define IOP_ENABLE_DISPLAY 1
#endif

#ifndef IOP_ENABLE_LORA
#define IOP_ENABLE_LORA 1
#endif

#ifndef IOP_ENABLE_DISTRIBUTED_STATE
#define IOP_ENABLE_DISTRIBUTED_STATE 1
#endif

#ifndef IOP_ENABLE_LOCAL_MODE_SELECTOR
#define IOP_ENABLE_LOCAL_MODE_SELECTOR 1
#endif

#ifndef IOP_LOCAL_MODE_SELECTOR_AUTOSTART
#define IOP_LOCAL_MODE_SELECTOR_AUTOSTART 0
#endif

#ifndef IOP_ENABLE_ORGANIZER_MESSAGES
#define IOP_ENABLE_ORGANIZER_MESSAGES 1
#endif

#ifndef IOP_ENABLE_ORGANIZATION_NODE_UI
#define IOP_ENABLE_ORGANIZATION_NODE_UI 1
#endif

#ifndef IOP_ENABLE_TOUCH_UI
#define IOP_ENABLE_TOUCH_UI 1
#endif

#ifndef IOP_ENABLE_OBSERVER_ONLY_MODE
#define IOP_ENABLE_OBSERVER_ONLY_MODE 1
#endif

#ifndef IOP_ENABLE_CONFIG_PUSH_PLACEHOLDER
#define IOP_ENABLE_CONFIG_PUSH_PLACEHOLDER 1
#endif

#ifndef IOP_ENABLE_VERBOSE_DEBUG
#define IOP_ENABLE_VERBOSE_DEBUG 0
#endif

#ifndef IOP_ENABLE_CONQUEST_SUPERIORITY
#define IOP_ENABLE_CONQUEST_SUPERIORITY 1
#endif

#ifndef IOP_DISPLAY_DRIVER_ST7565_ERC12864
#define IOP_DISPLAY_DRIVER_ST7565_ERC12864 1
#endif

#ifndef IOP_DISPLAY_DRIVER_ST7565_64128N
#define IOP_DISPLAY_DRIVER_ST7565_64128N 0
#endif

#ifndef IOP_DISPLAY_DRIVER_ST7565_JLX12864
#define IOP_DISPLAY_DRIVER_ST7565_JLX12864 0
#endif

namespace iop::config::flags {

constexpr bool kEnableSerialLog = (IOP_ENABLE_SERIAL_LOG != 0);
constexpr uint8_t kLogLevel = static_cast<uint8_t>(IOP_LOG_LEVEL);
constexpr bool kSelfTestAutostart = (IOP_SELF_TEST_AUTOSTART != 0);
constexpr bool kSelfTestBootHoldEnabled = (IOP_SELF_TEST_BOOT_HOLD != 0);
constexpr bool kEnableDisplay = (IOP_ENABLE_DISPLAY != 0);
constexpr bool kEnableLoRa = (IOP_ENABLE_LORA != 0);
constexpr bool kEnableDistributedState = (IOP_ENABLE_DISTRIBUTED_STATE != 0);
constexpr bool kEnableLocalModeSelector = (IOP_ENABLE_LOCAL_MODE_SELECTOR != 0);
constexpr bool kLocalModeSelectorAutostart = (IOP_LOCAL_MODE_SELECTOR_AUTOSTART != 0);
constexpr bool kEnableOrganizerMessages = (IOP_ENABLE_ORGANIZER_MESSAGES != 0);
constexpr bool kEnableOrganizationNodeUi = (IOP_ENABLE_ORGANIZATION_NODE_UI != 0);
constexpr bool kEnableTouchUi = (IOP_ENABLE_TOUCH_UI != 0);
constexpr bool kEnableObserverOnlyMode = (IOP_ENABLE_OBSERVER_ONLY_MODE != 0);
constexpr bool kEnableConfigPushPlaceholder = (IOP_ENABLE_CONFIG_PUSH_PLACEHOLDER != 0);
constexpr bool kEnableVerboseDebug = (IOP_ENABLE_VERBOSE_DEBUG != 0);
constexpr bool kEnableConquestSuperiorityMode = (IOP_ENABLE_CONQUEST_SUPERIORITY != 0);

constexpr bool kDisplayDriverSt7565Erc12864 = (IOP_DISPLAY_DRIVER_ST7565_ERC12864 != 0);
constexpr bool kDisplayDriverSt7565_64128n = (IOP_DISPLAY_DRIVER_ST7565_64128N != 0);
constexpr bool kDisplayDriverSt7565Jlx12864 = (IOP_DISPLAY_DRIVER_ST7565_JLX12864 != 0);

}  // namespace iop::config::flags
