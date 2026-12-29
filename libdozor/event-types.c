/*
  This file is part of NightShift Message Library.

  NightShift Message Library is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  NightShift Message Library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with NightShift Message Library. If not, see <https://www.gnu.org/licenses/>. 
*/

#include <stddef.h>
#include "event-types.h"

// The only place where event types are described.
// "UnknownEvent-*" entries have a known length, but unknown meaning.
static const EventType EVENT_TYPES[] = {
  [0x00] = {  0, "ScheduledReport", HANDLER_COMMON },
  [0x01] = {  2, "DeviceConfiguration", HANDLER_FIRMWARE_VERSION },
  [0x02] = {  2, "ManualReset", HANDLER_COMMON },
  [0x03] = {  1, "ZoneDisarm", HANDLER_ZONE },
  [0x04] = {  1, "UnknownEvent-0x4", HANDLER_COMMON },
  [0x05] = {  1, "UnknownEvent-0x5", HANDLER_COMMON },
  [0x06] = {  1, "UnknownEvent-0x6", HANDLER_COMMON },
  [0x07] = {  1, "UnknownEvent-0x7", HANDLER_COMMON },
  [0x08] = {  1, "UnknownEvent-0x8", HANDLER_COMMON },
  [0x09] = {  1, "ZoneWarning", HANDLER_ZONE },
  [0x0a] = {  1, "ZoneArm", HANDLER_ZONE },
  [0x0b] = {  1, "ZoneGood", HANDLER_ZONE },
  [0x0c] = {  1, "ZoneFail", HANDLER_ZONE },
  [0x0d] = {  1, "ZoneDelayedAlarm", HANDLER_ZONE },
  [0x0e] = {  1, "UnknownEvent-0xe", HANDLER_COMMON },
  [0x0f] = {  1, "ZoneAlarm", HANDLER_ZONE },
  [0x10] = {  1, "FallbackPowerRecovered", HANDLER_COMMON },
  [0x11] = {  4, "UnknownEvent-0x11", HANDLER_COMMON },
  [0x12] = {  0, "FactoryReset", HANDLER_COMMON },
  [0x13] = {  0, "FirmwareUpgradeInProgress", HANDLER_COMMON },
  [0x14] = {  0, "FirmwareUpgradeFail", HANDLER_COMMON },
  [0x15] = {  1, "KeepAliveEvent", HANDLER_COMMON },
  [0x16] = {  1, "KeepAliveEvent", HANDLER_COMMON },
  [0x17] = {  0, "CoverOpened", HANDLER_COMMON },
  [0x18] = {  0, "CoverClosed", HANDLER_COMMON },
  [0x19] = {  0, "OffenceEvent", HANDLER_SECURITY },
  [0x1a] = {  1, "UnknownEvent-0x1a", HANDLER_COMMON },
  [0x1b] = {  1, "UserAuth", HANDLER_AUTH },
  [0x1c] = {  1, "UnknownEvent-0x1c", HANDLER_COMMON },
  [0x1d] = {  1, "FallbackPowerFailed", HANDLER_COMMON },
  [0x1e] = {  1, "FailbackPowerActivated", HANDLER_COMMON },
  [0x1f] = {  1, "MainPowerFail", HANDLER_COMMON },
  [0x20] = {  1, "PowerGood", HANDLER_COMMON },
  [0x21] = {  0, "UnknownEvent-0x21", HANDLER_COMMON },
  [0x22] = {  2, "UnknownEvent-0x22", HANDLER_COMMON },
  [0x23] = {  2, "UnknownEvent-0x23", HANDLER_COMMON },
  [0x24] = {  4, "UnknownEvent-0x24", HANDLER_COMMON },
  [0x25] = {  4, "Report", HANDLER_REPORT },
  [0x26] = {  0, "FirmwareUpgradeRequest", HANDLER_COMMON },
  [0x27] = { 16, "CardActivated", HANDLER_COMMON },
  [0x28] = {  1, "CardRemoved", HANDLER_COMMON },
  [0x29] = {  0, "CodeSeqAttack", HANDLER_SECURITY },
  [0x2a] = { 17, "UnknownEvent-0x2a", HANDLER_COMMON },
  [0x2b] = {  1, "SectionDisarm", HANDLER_SECTION },
  [0x2c] = {  1, "UnknownEvent-0x2c", HANDLER_COMMON },
  [0x2d] = {  1, "UnknownEvent-0x2d", HANDLER_COMMON },
  [0x2e] = {  1, "UnknownEvent-0x2e", HANDLER_COMMON },
  [0x2f] = {  1, "UnknownEvent-0x2f", HANDLER_COMMON },
  [0x30] = {  1, "UnknownEvent-0x30", HANDLER_COMMON },
  [0x31] = {  1, "UnknownEvent-0x31", HANDLER_COMMON },
  [0x32] = {  1, "SectionArm", HANDLER_SECTION },
  [0x33] = {  1, "SectionGood", HANDLER_SECTION },
  [0x34] = {  1, "SectionFail", HANDLER_SECTION },
  [0x35] = {  1, "SectionWarning", HANDLER_SECTION },
  [0x36] = {  1, "UnknownEvent-0x36", HANDLER_COMMON },
  [0x37] = {  1, "SectionAlarm", HANDLER_SECTION },
  [0x38] = {  1, "SystemFailure", HANDLER_COMMON },
  [0x39] = {  4, "SystemDisarm", HANDLER_ARM_DISARM },
  [0x3a] = {  4, "SystemArm", HANDLER_ARM_DISARM },
  [0x3b] = {  1, "SystemMaintenance", HANDLER_SECURITY },
  [0x3c] = {  1, "SystemOverfreeze", HANDLER_COMMON },
  [0x3d] = {  1, "UnknownEvent-0x3d", HANDLER_COMMON },
  [0x3e] = {  1, "SystemOverheat", HANDLER_COMMON },
  [0x3f] = {  5, "RemoteCommandHandled", HANDLER_COMMAND_RESULT },
  [0x40] = {  3, "UnknownEvent-0x40", HANDLER_COMMON },
  [0x41] = { 37, "UnknownEvent-0x41", HANDLER_COMMON },
  [0x42] = {  4, "UnknownEvent-0x42", HANDLER_COMMON },
  [0x43] = { 73, "UnknownEvent-0x43", HANDLER_COMMON },
};

const EventType * getEventType(uint8_t type)
{
  if (type >= sizeof(EVENT_TYPES) / sizeof(EVENT_TYPES[0]))
  {
    return NULL;
  }

  return &EVENT_TYPES[type];
}
