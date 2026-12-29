AUTOMAKE_OPTIONS = foreign
check_PROGRAMS = test_events
TESTS = $(check_PROGRAMS)

test_events_SOURCES = test_events.c expected-events.inc
test_events_LDADD = $(top_builddir)/libdozor/libdozor.la $(top_builddir)/liblogger/liblogger.la
test_events_CPPFLAGS = -I$(top_srcdir)/liblogger -I$(top_srcdir)/libdozor

EXTRA_DIST = tcp_client.c
