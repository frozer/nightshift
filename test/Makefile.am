AUTOMAKE_OPTIONS = foreign subdir-objects
check_PROGRAMS = test_events test_shutdown test_connections
TESTS = $(check_PROGRAMS)

test_events_SOURCES = test_events.c expected-events.inc
test_events_LDADD = $(top_builddir)/libdozor/libdozor.la $(top_builddir)/liblogger/liblogger.la
test_events_CPPFLAGS = -I$(top_srcdir)/liblogger -I$(top_srcdir)/libdozor

test_shutdown_SOURCES = test_shutdown.c ../dozord/socket-server.c ../dozord/logger.c
test_shutdown_LDADD = $(test_events_LDADD) -lpthread
test_shutdown_CPPFLAGS = $(test_events_CPPFLAGS) -I$(top_srcdir)/dozord
test_shutdown_CFLAGS = -pthread

test_connections_SOURCES = test_connections.c ../dozord/socket-server.c ../dozord/logger.c
test_connections_LDADD = $(test_shutdown_LDADD)
test_connections_CPPFLAGS = $(test_shutdown_CPPFLAGS)
test_connections_CFLAGS = -pthread

EXTRA_DIST = tcp_client.c
