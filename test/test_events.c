/*
  This file is part of NightShift.

  NightShift is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  NightShift is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with NightShift. If not, see <https://www.gnu.org/licenses/>.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "event.h"
#include "event-types.h"
#include "dozor-crypto.h"
#include "dozor.h"
#include "liblogger.h"

#define SITE_ID 7

typedef struct {
  uint8_t type;
  uint8_t dataLength;
  unsigned int eventType;
  const char * sourceId;
  const char * event;
} Expected;

static const Expected EXPECTED[] = {
#include "expected-events.inc"
};

static DeviceEvent events[MAX_EVENTS_PER_DEVICE];
static EventInfo info;
static int failures = 0;

#define CHECK(condition) do { \
  if (!(condition)) { \
    failures++; \
    printf("%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
  } \
} while (0)

static void checkStr(const char * actual, const char * expected, int line)
{
  if (strcmp(actual, expected) != 0) {
    failures++;
    printf("%s:%d:\n  expected: %s\n  actual:   %s\n", __FILE__, line, expected, actual);
  }
}
#define CHECK_STR(actual, expected) checkStr(actual, expected, __LINE__)

// The buffer is allocated with the exact size, so sanitizers are able to catch reads behind it
static int parse(const uint8_t * bytes, size_t length)
{
  uint8_t * raw = malloc(length);
  memcpy(raw, bytes, length);
  int count = getDeviceEvents(raw, length, events);
  free(raw);
  return count;
}

static const char * convert(int index)
{
  memset(&info, 0, sizeof(info));
  convertDeviceEventToCommon(&info, SITE_ID, &events[index]);
  return info.event;
}

static void testKnownEvents(void)
{
  static const uint8_t payload[] = {
    2, 20, 3, 7, 1, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1
  };

  for (size_t i = 0; i < sizeof(EXPECTED) / sizeof(EXPECTED[0]); i++) {
    const Expected * expected = &EXPECTED[i];
    uint8_t raw[MESSAGE_ALIGN_SIZE + sizeof(payload)] = { expected->type, 0x10, 0x20, 0x30, 0x25 };
    memcpy(&raw[MESSAGE_ALIGN_SIZE], payload, sizeof(payload));

    CHECK(parse(raw, MESSAGE_ALIGN_SIZE + expected->dataLength) == 1);
    CHECK(events[0].status == EVENT_OK);
    CHECK(events[0].dataLength == expected->dataLength);
    CHECK_STR(convert(0), expected->event);
    CHECK_STR(info.sourceId, expected->sourceId);
    CHECK(info.eventType == expected->eventType);
  }
}

static void testUnknownType(void)
{
  const uint8_t alone[] = { 0x44, 1, 2 };
  CHECK(parse(alone, sizeof(alone)) == 1);
  CHECK_STR(convert(0), "{\"site\":7,\"typeId\":68,\"timestamp\":\"\",\"data\":\"440102\",\"event\":\"UnknownEvent-0x44\",\"scope\":\"Common\",\"reason\":\"unknown_type\",\"offset\":0,\"length\":3,\"truncated\":false}");
  CHECK(info.eventType == ENUM_EVENT_TYPE_COMMONEVENT);

  const uint8_t afterValid[] = { 0x0a, 0, 0, 0, 0, 19, 0xff, 1, 2, 3, 4, 5 };
  CHECK(parse(afterValid, sizeof(afterValid)) == 2);
  CHECK_STR(convert(0), "{\"site\":7,\"typeId\":10,\"timestamp\":\"\",\"data\":\"13\",\"zone\":19,\"event\":\"ZoneArm\",\"scope\":\"Zone\"}");
  CHECK_STR(convert(1), "{\"site\":7,\"typeId\":255,\"timestamp\":\"\",\"data\":\"FF0102030405\",\"event\":\"UnknownEvent-0xff\",\"scope\":\"Common\",\"reason\":\"unknown_type\",\"offset\":6,\"length\":6,\"truncated\":false}");
}

static void testLongUnknown(void)
{
  uint8_t raw[990];
  memset(raw, 0xee, sizeof(raw));
  CHECK(parse(raw, sizeof(raw)) == 1);
  CHECK(events[0].dataLength == MAX_DEVICE_EVENT_DATA_SIZE);
  CHECK(strstr(convert(0), "\"length\":990,\"truncated\":true}") != NULL);
}

static void testIncomplete(void)
{
  const uint8_t header[] = { 0x03, 1, 2 };
  CHECK(parse(header, sizeof(header)) == 1);
  CHECK(events[0].status == EVENT_INCOMPLETE);
  CHECK(strstr(convert(0), "\"data\":\"030102\"") != NULL);
  CHECK(strstr(info.event, "\"reason\":\"incomplete\"") != NULL);

  // SystemArm requires 4 bytes of data
  const uint8_t data[] = { 0x3a, 1, 2, 3, 4, 0xff, 0, 0 };
  CHECK(parse(data, sizeof(data)) == 1);
  CHECK(events[0].status == EVENT_INCOMPLETE);

  CHECK(getDeviceEvents(data, 0, events) == 0);
  CHECK(getDeviceEvents(data, -1, events) == 0);
}

static void testFixedOverflows(void)
{
  const uint8_t allSections[] = { 0x3a, 0, 0, 0, 0, 0xff, 0, 0, 1 };
  CHECK(parse(allSections, sizeof(allSections)) == 1);
  CHECK(strstr(convert(0), "\"sections\":[1, 2, 3, 4, 5, 6, 7, 8]}") != NULL);

  const uint8_t upgrade[] = { 0x13, 0, 0, 0, 0 };
  CHECK(parse(upgrade, sizeof(upgrade)) == 1);
  CHECK(strstr(convert(0), "\"event\":\"FirmwareUpgradeInProgress\",") != NULL);

  const uint8_t result[] = { 0x3f, 0, 0, 0, 0, 5, 0, 0, 0, 200 };
  CHECK(parse(result, sizeof(result)) == 1);
  CHECK(strstr(convert(0), "\"commandResultId\":200,\"commandResult\":\"Unknown\"") != NULL);

  uint8_t large[MESSAGE_ALIGN_SIZE + 73] = { 0x43 };
  CHECK(parse(large, sizeof(large)) == 1);
  CHECK(events[0].status == EVENT_OK);
  CHECK(strstr(convert(0), "\"event\":\"UnknownEvent-0x43\"") != NULL);
}

static void testRandomData(void)
{
  uint8_t raw[990];

  srand(1);
  for (int round = 0; round < 40; round++) {
    for (int type = 0; type <= 0xff; type++) {
      size_t length = 1 + rand() % sizeof(raw);
      for (size_t i = 0; i < length; i++) {
        // every second round consists mostly of known types
        raw[i] = round % 2 ? rand() % 0x44 : rand();
      }
      raw[0] = type;

      int count = parse(raw, length);
      size_t covered = 0;
      for (int i = 0; i < count; i++) {
        const char * event = convert(i);
        CHECK(memchr(info.event, 0, sizeof(info.event)) != NULL);
        CHECK(memchr(info.sourceId, 0, sizeof(info.sourceId)) != NULL);
        CHECK(event[0] == '{' && event[strlen(event) - 1] == '}');
        CHECK(events[i].offset == covered);
        covered += events[i].rawLength;
      }
      CHECK(covered == length);
    }
  }
}

static const char * keepAlive(const uint8_t * raw)
{
  DeviceInfo device;
  memcpy(&device, raw, sizeof(device));
  memset(&info, 0, sizeof(info));
  getKeepAliveEvent(&info, SITE_ID, &device);
  return info.event;
}

static void testKeepAlive(void)
{
  // headers of the real messages
  const uint8_t temperature[] = { 0x00, 0x00, 0xb2, 0x40, 0x14, 0x00 };
  CHECK_STR(keepAlive(temperature), "{\"site\":7,\"typeId\":null,\"event\":\"KeepAliveEvent\",\"scope\":\"KeepAlive\",\"channel\":0,\"sim\":0,\"voltage\":17.80,\"signal\":0,\"extraId\":1,\"extraValue\":20,\"temperature\":20,\"data\":\"0000B2401400\"}");
  CHECK(info.eventType == ENUM_EVENT_TYPE_KEEPALIVE);

  const uint8_t other[] = { 0x00, 0x10, 0xb3, 0x00, 0x83, 0xf6 };
  CHECK_STR(keepAlive(other), "{\"site\":7,\"typeId\":null,\"event\":\"KeepAliveEvent\",\"scope\":\"KeepAlive\",\"channel\":0,\"sim\":1,\"voltage\":17.90,\"signal\":0,\"extraId\":0,\"extraValue\":131,\"temperature\":null,\"data\":\"0010B30083F6\"}");

  // sign is assumed, there is no such message captured
  const uint8_t negative[] = { 0x00, 0x00, 0xb2, 0x40, 0xfb, 0x00 };
  CHECK(strstr(keepAlive(negative), "\"temperature\":-5,") != NULL);
}

static void testShortPacket(void)
{
  static DozorReport report;
  CryptoSession crypto;

  // the closed part should have at least 8 bytes, i.e. the declared length is 14 or greater
  for (int length = 0; length < 14; length++) {
    uint8_t packet[1100] = {0};
    memset(&crypto, 0, sizeof(crypto));
    snprintf((char *) packet, 4, "%03d", length);
    packet[3] = MAGIC_MESSAGE_START_FLAG;
    CHECK(getReport(&report, &crypto, packet, length + DEVICE_MESSAGE_LENGTH) == ERROR_MESSAGE_TOO_SHORT);
  }
}

// Whole path: encrypted packet -> list of events
static void testEncryptedPacket(void)
{
  const uint8_t closed[] = {
    0, 0, 0xb2, 0x40, 0x14, 0,          // device info
    0x0a, 0, 0, 0, 0, 19,               // ZoneArm
    0x44, 1, 2, 3,                      // unknown
    MAGIC_DECRYPTED_TAILEND, MAGIC_DECRYPTED_TAILEND
  };
  char key[] = "0123456789";
  CryptoSession crypto;
  uint8_t * packet = calloc(1, BUFFERSIZE);
  const int length = CLOSED_START - DEVICE_MESSAGE_LENGTH + sizeof(closed);

  snprintf((char *) packet, 4, "%03d", length);
  packet[3] = MAGIC_MESSAGE_START_FLAG;
  packet[SITE] = SITE_ID;
  memcpy(&packet[SEED], "\x11\x22\x33\x44", 4);
  memcpy(&packet[CLOSED_START], closed, sizeof(closed));
  CHECK(initializeDozorCrypto(&crypto, (unsigned char *) key, packet, length) == 0);
  CHECK(encrypt(&packet[CLOSED_START], &crypto, sizeof(closed)) == 0);

  Events * result = dozor_unpackV2(&crypto, packet, key);
  CHECK(result != NULL && result->errorCode == 0 && result->length == 2);
  if (result != NULL && result->errorCode == 0 && result->length == 2) {
    CHECK(strstr(result->items[0].event, "\"event\":\"ZoneArm\"") != NULL);
    CHECK(strstr(result->items[1].event, "\"data\":\"44010203\",\"event\":\"UnknownEvent-0x44\"") != NULL);
  }
  free(result);

  // negative length should be rejected
  memcpy(packet, "-99", 3);
  result = dozor_unpackV2(&crypto, packet, key);
  CHECK(result != NULL && result->errorCode == ERROR_MESSAGE_TOO_SHORT);
  free(result);
  free(packet);
}

int main(void)
{
  setenv("TZ", "UTC", 1);
  tzset();
  set_log_level(LOG_LEVEL_ERROR + 1);

  testKnownEvents();
  testUnknownType();
  testLongUnknown();
  testIncomplete();
  testFixedOverflows();
  testRandomData();
  testKeepAlive();
  testShortPacket();
  testEncryptedPacket();

  printf(failures ? "%d check(s) failed\n" : "All checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
