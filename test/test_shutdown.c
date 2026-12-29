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
#include <unistd.h>
#include "socket-server.h"

static void onMessage(void * response, void * data, char * clientIp)
{
  (void) response;
  (void) data;
  (void) clientIp;
}

// The service should stop while it waits for a connection
int main(void)
{
  // any free port
  struct SocketConfig config = { .port = 0, .on_message = onMessage };

  // terminates the test if the service hangs
  alarm(10);

  startSocketService(&config);
  sleep(1);
  stopSocketService();

  printf("Service stopped\n");
  return 0;
}
