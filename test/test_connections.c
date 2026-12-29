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
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "dozor.h"
#include "logger.h"
#include "socket-server.h"

#define CONNECTIONS 300

static struct sockaddr_in address;

static void onMessage(void * responsePayload, void * data, char * clientIp)
{
  CommandResponse * response = (CommandResponse *) responsePayload;
  (void) data;
  (void) clientIp;
  response->responseLength = 8;
}

static int openConnection(void)
{
  struct timeval timeout = { .tv_sec = 5 };
  int sock = socket(AF_INET, SOCK_STREAM, 0);

  setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  if (connect(sock, (struct sockaddr *) &address, sizeof(address)) != 0) {
    perror("connect");
    exit(EXIT_FAILURE);
  }
  return sock;
}

static int isAnswered(void)
{
  char buffer[16];
  int sock = openConnection();
  int received = 0;

  if (send(sock, "test", 4, 0) == 4) {
    received = recv(sock, buffer, sizeof(buffer), MSG_WAITALL);
  }
  close(sock);
  return received == 8;
}

static void resetConnection(void)
{
  struct linger reset = { .l_onoff = 1, .l_linger = 0 };
  int sock = openConnection();

  usleep(20000);
  setsockopt(sock, SOL_SOCKET, SO_LINGER, &reset, sizeof(reset));
  close(sock);
}

// Every thread, which is not released, keeps its stack mapped. Returns 0 if /proc is not available
static int countMappings(void)
{
  int symbol, lines = 0;
  FILE * maps = fopen("/proc/self/maps", "r");

  if (maps == NULL) {
    return 0;
  }
  while ((symbol = fgetc(maps)) != EOF) {
    lines += symbol == '\n';
  }
  fclose(maps);
  return lines;
}

int main(void)
{
  struct SocketConfig config = { .on_message = onMessage };
  socklen_t length = sizeof(address);
  int failures = 0;

  // terminates the test if the service hangs
  alarm(50);
  set_log_level(LOG_LEVEL_ERROR);

  // find a free port
  int sock = socket(AF_INET, SOCK_STREAM, 0);
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(sock, (struct sockaddr *) &address, sizeof(address)) != 0 ||
      getsockname(sock, (struct sockaddr *) &address, &length) != 0) {
    perror("bind");
    return EXIT_FAILURE;
  }
  close(sock);

  config.port = ntohs(address.sin_port);
  startSocketService(&config);
  sleep(1);

  if (!isAnswered()) {
    printf("FAIL: no answer\n");
    failures++;
  }

  int before = countMappings();
  for (int i = 0; i < CONNECTIONS; i++) {
    if (!isAnswered()) {
      printf("FAIL: no answer for connection %d\n", i);
      failures++;
      break;
    }
  }
  int growth = countMappings() - before;
  printf("Memory mappings growth after %d connections - %d\n", CONNECTIONS, growth);
  if (growth > CONNECTIONS / 4) {
    printf("FAIL: finished threads are not released\n");
    failures++;
  }

  // failed connections shouldn't occupy worker slots
  for (int i = 0; i < MAX_CONN * 2; i++) {
    resetConnection();
  }
  if (!isAnswered()) {
    printf("FAIL: no answer after reset connections\n");
    failures++;
  }

  stopSocketService();
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
