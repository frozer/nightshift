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

#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "liblogger.h"
#include "device-event.h"
#include "event-types.h"

#define LOG_CHUNK_SIZE 64

static void logRawBytes(LogLevel level, const char * title, const uint8_t * raw, long int length, long int offset)
{
  char hexStr[LOG_CHUNK_SIZE * 2 + 1];
  long int position;

  for (position = 0; position < length; position += LOG_CHUNK_SIZE)
  {
    long int chunk = length - position;
    if (chunk > LOG_CHUNK_SIZE)
    {
      chunk = LOG_CHUNK_SIZE;
    }

    blobToHexStr(hexStr, &raw[position], chunk);
    logger(level, "device-event(getDeviceEvents)", "%s, event id 0x%x, offset %ld: %s", title, raw[0], offset + position, hexStr);
  }
}

static void getUnparsedEvent(DeviceEvent * deviceEvent, const uint8_t * raw, long int length)
{
  deviceEvent->dataLength = length > MAX_DEVICE_EVENT_DATA_SIZE ? MAX_DEVICE_EVENT_DATA_SIZE : length;
  deviceEvent->rawLength = length;
  memcpy(deviceEvent->data, raw, deviceEvent->dataLength);
}

unsigned short int getDeviceEvents(const uint8_t * raw, long int bufSize, DeviceEvent events[])
{
  long int offset = 0;
  unsigned short int eventCount = 0;

  if (bufSize <= 0)
  {
    logger(LOG_LEVEL_DEBUG, "device-event(getDeviceEvents)", "No events");
    return 0;
  }

  while (offset < bufSize && eventCount < MAX_EVENTS_PER_PACKET)
  {
    const uint8_t * current = &raw[offset];
    const long int remaining = bufSize - offset;
    const EventType * eventType = getEventType(current[0]);
    DeviceEvent * deviceEvent = &events[eventCount];

    memset(deviceEvent, 0, sizeof(DeviceEvent));
    deviceEvent->type = current[0];
    deviceEvent->offset = offset;
    eventCount += 1;

    // Position of the next event can't be found in both cases, so keep the rest as is
    if (eventType == NULL)
    {
      deviceEvent->status = EVENT_UNKNOWN_TYPE;
      getUnparsedEvent(deviceEvent, current, remaining);
      logRawBytes(LOG_LEVEL_WARN, "Unknown event type", current, remaining, offset);
      break;
    }

    if (remaining < MESSAGE_ALIGN_SIZE + eventType->dataSize)
    {
      deviceEvent->status = EVENT_INCOMPLETE;
      getUnparsedEvent(deviceEvent, current, remaining);
      logRawBytes(LOG_LEVEL_WARN, "Incomplete event", current, remaining, offset);
      break;
    }

    deviceEvent->status = EVENT_OK;
    deviceEvent->dataLength = eventType->dataSize;
    deviceEvent->rawLength = MESSAGE_ALIGN_SIZE + eventType->dataSize;
    memcpy(&deviceEvent->time, &current[1], sizeof(deviceEvent->time));
    memcpy(deviceEvent->data, &current[MESSAGE_ALIGN_SIZE], eventType->dataSize);

    logRawBytes(LOG_LEVEL_DEBUG, "Event", current, deviceEvent->rawLength, offset);

    offset += deviceEvent->rawLength;
  }

  return eventCount;
}
