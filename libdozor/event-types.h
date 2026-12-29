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

#ifndef DOZOR_EVENT_TYPES_H
#define DOZOR_EVENT_TYPES_H
#include <stdint.h>

// Selects how event data is converted to JSON, see event.c
typedef enum {
  HANDLER_COMMON,
  HANDLER_ZONE,
  HANDLER_SECTION,
  HANDLER_AUTH,
  HANDLER_ARM_DISARM,
  HANDLER_SECURITY,
  HANDLER_REPORT,
  HANDLER_COMMAND_RESULT,
  HANDLER_FIRMWARE_VERSION
} EventHandler;

typedef struct {
  // data bytes following the type and timestamp
  uint8_t dataSize;
  const char * name;
  EventHandler handler;
} EventType;

// Returns NULL when the type, and therefore its length, is not known
const EventType * getEventType(uint8_t type);

#endif
