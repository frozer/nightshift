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

#include <string.h>
#include <stdio.h>
#include "event.h"
#include "event-types.h"
#include "liblogger.h"

static char * getFirmwareVersionEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getCommandEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getReportEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getAuthEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getSecurityEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getCommonEventData(uint8_t type, uint8_t * data, uint8_t len, char * scope);
static char * getZoneEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getSectionEventData(uint8_t type, uint8_t * data, uint8_t len);
static char * getData(uint8_t * data, uint8_t index, uint8_t len);
static char * getUnparsedEventData(DeviceEvent * deviceEvent);
static const char * getEventName(uint8_t type);
static void get_affected_sections(uint8_t state_byte, char *result);

const char cmdResults[COMMAND_RESULT_COUNT][MAX_COMMAND_RESULT_NAME_LENGTH] = {
  "Unknown",
  "Success",
  "Not implemented",
  "Incorrect parameter(s)",
  "Busy",
  "Unable to execute",
  "Already executed",
  "No access"
};

void getKeepAliveEvent(EventInfo* eventInfo, uint8_t site, DeviceInfo* info)
{
  if (eventInfo == NULL) {
    return;
  }

  const char * template = "{\
\"site\":%d,\"typeId\":null,\
\"event\":\"KeepAliveEvent\",\
\"scope\":\"%s\",\"channel\":%d,\"sim\":%d,\"voltage\":%.2f,\"signal\":%d,\
\"extraId\":%d,\"extraValue\":%d,\"temperature\":%s,\
\"data\":\"";
  char * res = malloc(sizeof(char) * 1024);
  unsigned short int index;
  uint8_t * ptr = (uint8_t*) info;
  char * temp = malloc(sizeof(char) * 3);
  double voltage = info->voltage / 10.0;
  char temperature[5] = "null";

  // the device sends temperature with some of the messages only
  if (info->extra_index == EXTRA_INDEX_TEMPERATURE) {
    snprintf(temperature, sizeof(temperature), "%d", (int8_t) info->extra_value);
  }

  sprintf(res, template, site,
    KEEP_ALIVE_EVENT_SCOPE, info->channel, info->sim, voltage,
    info->gsm_signal, info->extra_index, info->extra_value, temperature
  );

  for(index = 0; index < 6; index++)
  {
    sprintf(temp, "%02X", *(ptr + index));
    strcat(res, temp);
  }
  strcat(res, "\"}");

  eventInfo->eventType = ENUM_EVENT_TYPE_KEEPALIVE;
  sprintf(eventInfo->event, "%s", res);
  eventInfo->siteId = site;

  free(temp);

  free(res);
}

void convertDeviceEventToCommon(EventInfo* eventInfo, uint8_t site, DeviceEvent* deviceEvent)
{
  if (eventInfo == NULL) {
    return;
  }
  eventInfo->eventType = ENUM_EVENT_TYPE_COMMONEVENT;

  const EventType * eventType = getEventType(deviceEvent->type);

  const char * template = "{\"site\":%d,\"typeId\":%d,\"timestamp\":\"%s\",\"data\":\"";
  char * timestamp = "";
  char * res = malloc(sizeof(char) * 1024);
  unsigned short int index;
  char * temp = malloc(sizeof(char) * 3);

  uint8_t * ptr = (uint8_t*) deviceEvent->data;

  char * parsedEvent;
  char * parsedSubEvent;

  if (deviceEvent->time != 0x00000000) {
    timestamp = getDateTime(deviceEvent->time);
  }

  sprintf(res, template, site, deviceEvent->type, timestamp);

  for(index = 0; index < deviceEvent->dataLength; index++)
  {
    sprintf(temp, "%02X", *(ptr + index));
    strcat(res, temp);
  }
  strcat(res, "\"");

  if (deviceEvent->status != EVENT_OK || eventType == NULL)
  {
    parsedEvent = getUnparsedEventData(deviceEvent);
    strcat(res, parsedEvent);
    strcat(res, "}");

    snprintf(eventInfo->event, sizeof(eventInfo->event), "%s", res);
    eventInfo->siteId = site;

    free(parsedEvent);
    if (deviceEvent->time != 0x00000000) {
      free(timestamp);
    }
    free(temp);
    free(res);
    return;
  }

  switch (eventType->handler)
  {
    // ZoneEvent
    case HANDLER_ZONE:
      logger(LOG_LEVEL_DEBUG, "event.c", "handle zone event");
      parsedSubEvent = getZoneEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      parsedEvent = getData(deviceEvent->data, DEFAULT_DATA_POSITION, deviceEvent->dataLength);

      strcat(res, parsedSubEvent);
      snprintf(eventInfo->sourceId, sizeof(eventInfo->sourceId), "%s", parsedEvent);
      eventInfo->eventType = ENUM_EVENT_TYPE_ZONEINFO;

      free(parsedSubEvent);
      free(parsedEvent);

      break;

    // SectionEvent
    case HANDLER_SECTION:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling section event\n");
      parsedSubEvent = getSectionEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      parsedEvent = getData(deviceEvent->data, DEFAULT_DATA_POSITION, deviceEvent->dataLength);

      strcat(res, parsedSubEvent);
      snprintf(eventInfo->sourceId, sizeof(eventInfo->sourceId), "%s", parsedEvent);
      eventInfo->eventType = ENUM_EVENT_TYPE_SECTIONINFO;

      free(parsedSubEvent);
      free(parsedEvent);

      break;

    // AuthenticationEvent
    case HANDLER_AUTH:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling authentication event");
      parsedSubEvent = getAuthEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      parsedEvent = getData(deviceEvent->data, DEFAULT_DATA_POSITION, deviceEvent->dataLength);

      strcat(res, parsedSubEvent);
      snprintf(eventInfo->sourceId, sizeof(eventInfo->sourceId), "%s", parsedEvent);

      free(parsedSubEvent);
      free(parsedEvent);

      break;

    // Arm / Disarm by user
    case HANDLER_ARM_DISARM:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling arm/disarm event");
      parsedSubEvent = getSecurityEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      parsedEvent = getData(deviceEvent->data, USER_DATA_POSITION, deviceEvent->dataLength);

      strcat(res, parsedSubEvent);
      snprintf(eventInfo->sourceId, sizeof(eventInfo->sourceId), "%s", parsedEvent);
      eventInfo->eventType = ENUM_EVENT_TYPE_ARM_DISARM;

      free(parsedSubEvent);
      free(parsedEvent);

      break;

    // SecurityEvent
    case HANDLER_SECURITY:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling security event");
      parsedEvent = getCommonEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength, SECURITY_EVENT_SCOPE);
      strcat(res, parsedEvent);

      free(parsedEvent);

      break;

    // ReportEvent
    case HANDLER_REPORT:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling report event");
      parsedEvent = getReportEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      strcat(res, parsedEvent);

      eventInfo->eventType = ENUM_EVENT_TYPE_REPORT;

      free(parsedEvent);

      break;

    // Remote Command Executed
    case HANDLER_COMMAND_RESULT:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling command result event (%s...)", res);
      parsedEvent = getCommandEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      strcat(res, parsedEvent);

      eventInfo->eventType = ENUM_EVENT_TYPE_COMMAND_RESPONSE;

      free(parsedEvent);

      break;

    case HANDLER_FIRMWARE_VERSION:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling firmware version event");
      parsedEvent = getFirmwareVersionEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength);
      strcat(res, parsedEvent);

      free(parsedEvent);

      break;

    default:
      logger(LOG_LEVEL_DEBUG, "event.c", "handling non-specific event");
      parsedEvent = getCommonEventData(deviceEvent->type, deviceEvent->data, deviceEvent->dataLength, COMMON_EVENT_SCOPE);
      strcat(res, parsedEvent);

      free(parsedEvent);

      break;
  }

  strcat(res, "}");

  sprintf(eventInfo->event, "%s", res);
  eventInfo->siteId = site;

  if (deviceEvent->time != 0x00000000) {
    free(timestamp);
  }

  free(temp);
  free(res);
}

static char * getFirmwareVersionEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"event\":\"%s\",\"scope\":\"Common\",\"version\":\"%ld.%s\"";
  char * res;
  char * subVersion = getData(data, DEFAULT_DATA_POSITION, len);
  char * subVersionData = getData(data, VERSION_DATA_POSITION, len);
  long int version = strtol(subVersionData, 0, 10) & VERSION_MASK;

  res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + 4));
  sprintf(res, template, getEventName(type), version, subVersion);

  free(subVersion);
  free(subVersionData);

  return res;
}

static char * getCommandEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"event\":\"%s\",\"scope\":\"Common\",\"commandId\":%s,\"commandResultId\":%s,\"commandResult\":\"%s\"";
  char * res;
  char * cmdResult = getData(data, COMMAND_RESULT_DATA_POSITION, len);
  logger(LOG_LEVEL_DEBUG, "event.c(getCommandEventData)", "command result %s, position - %d, length - %d", cmdResult, COMMAND_RESULT_DATA_POSITION, len);

  char * cmdResultName = (char *) cmdResults[0];
  long int cmdResultId = strtol(cmdResult, 0, 10);
  if (cmdResultId >= 0 && cmdResultId < COMMAND_RESULT_COUNT) {
    cmdResultName = (char *) cmdResults[cmdResultId];
  }
  logger(LOG_LEVEL_DEBUG, "event.c(getCommandEventData)", "command result name %s", cmdResultName);

  char * cmdId = getData(data, DEFAULT_DATA_POSITION, len);
  logger(LOG_LEVEL_DEBUG, "event.c(getCommandEventData)", "command id %s, position - %d, length - %d", cmdId, DEFAULT_DATA_POSITION, len);

  res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + MAX_COMMAND_RESULT_NAME_LENGTH + 4));
  sprintf(res, template, getEventName(type), cmdId, cmdResult, cmdResultName);

  free(cmdResult);
  free(cmdId);

  return res;
}

static char * getReportEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * temperatureReportTemplate = ",\"temp\":%s,\"event\":\"%s\",\"scope\":\"Common\"";
  char * unknownReportTemplate = ",\"temp\":null,\"event\":\"%s\",\"scope\":\"Common\"";
  char * res = malloc(sizeof(char) * (strlen(temperatureReportTemplate) + MAX_EVENT_NAME_LENGTH + 2));

  if (data[0] == 2) {
    char * extractedData = getData(data, REPORT_TEMP_DATA_POSITION, len);
    sprintf(res, temperatureReportTemplate, extractedData, getEventName(type));

    free(extractedData);
  } else {
    sprintf(res, unknownReportTemplate, getEventName(type));
  }

  return res;
}

static char * getAuthEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"user\":%s,\"event\":\"%s\",\"scope\":\"Auth\"";
  char * res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + 2));
  char * extractedData = getData(data, DEFAULT_DATA_POSITION, len);

  sprintf(res, template, extractedData, getEventName(type));

  free(extractedData);

  return res;
}

static char * getSecurityEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"user\":%s,\"event\":\"%s\",\"scope\":\"Security\",\"sections\":%s";
  char * res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + MAX_SECTION_LENGTH + 2));
  char * extractedData = getData(data, USER_DATA_POSITION, len);
  uint8_t state_byte = data[0];
  char affectedSections[MAX_SECTION_LENGTH];

  get_affected_sections(state_byte, affectedSections);

  sprintf(res, template, extractedData, getEventName(type), affectedSections);

  free(extractedData);
  return res;
}

static char * getZoneEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"zone\":%s,\"event\":\"%s\",\"scope\":\"Zone\"";
  char * res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + 2));
  char * extractedData = getData(data, DEFAULT_DATA_POSITION, len);
  sprintf(res, template, extractedData, getEventName(type));

  free(extractedData);
  return res;
}

static char * getSectionEventData(uint8_t type, uint8_t * data, uint8_t len)
{
  char * template = ",\"section\":%s,\"event\":\"%s\",\"scope\":\"Section\"";
  char * res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + 2));
  char * extractedData = getData(data, DEFAULT_DATA_POSITION, len);

  sprintf(res, template, extractedData, getEventName(type));

  free(extractedData);

  return res;
}

// Event which can't be parsed: unknown type or incomplete data
static char * getUnparsedEventData(DeviceEvent * deviceEvent)
{
  const char * template = ",\"event\":\"UnknownEvent-0x%x\",\"scope\":\"%s\",\"reason\":\"%s\",\"offset\":%d,\"length\":%d,\"truncated\":%s";
  const size_t size = 256;
  char * res = malloc(size);

  snprintf(res, size, template, deviceEvent->type, COMMON_EVENT_SCOPE,
    deviceEvent->status == EVENT_INCOMPLETE ? "incomplete" : "unknown_type",
    deviceEvent->offset, deviceEvent->rawLength,
    deviceEvent->rawLength > deviceEvent->dataLength ? "true" : "false"
  );

  return res;
}

static char * getCommonEventData(uint8_t type, uint8_t * data, uint8_t len, char * scope)
{
  char * template = ",\"event\":\"%s\",\"scope\":\"%s\"";
  char * res;

  res = malloc(sizeof(char) * (strlen(template) + MAX_EVENT_NAME_LENGTH + 1 + strlen(scope)));
  sprintf(res, template, getEventName(type), scope);

  return res;
}

static char * getData(uint8_t * data, uint8_t index, uint8_t len)
{
  char * res = malloc(sizeof(char) * 5); // "null" and terminator

  if (index < len)
  {
    sprintf(res, "%d", data[index]);
    return res;
  }

  strcpy(res, "null");
  return res;
}

static const char * getEventName(uint8_t type)
{
  const EventType * eventType = getEventType(type);

  return eventType == NULL ? "null" : eventType->name;
}

static void get_affected_sections(uint8_t state_byte, char *result) {
    char temp[4]; // Temporary buffer for individual port numbers
    int first = 1; // Flag to track if it's the first port in the list

    strcpy(result, "["); // Initialize the result with the opening bracket

    // Iterate through each bit (8 ports)
    for (int i = 0; i < 8; i++) {
        if ((state_byte & (1 << i))) { // Check if the i-th bit is 1 (closed)
            if (!first) {
                strcat(result, ", "); // Add a comma and space for subsequent ports
            }
            snprintf(temp, sizeof(temp), "%d", i + 1); // Convert port number to string
            strcat(result, temp); // Append the port number to the result
            first = 0; // Clear the flag after the first port
        }
    }

    strcat(result, "]"); // Append the closing bracket
}
