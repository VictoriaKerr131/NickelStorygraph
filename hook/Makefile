# NickelHook finds its own directory from the last makefile read, which the .d
# files included below would change: pin it.
NICKELHOOK := ./NickelHook/

include ./NickelHook/NickelHook.mk

override LIBRARY  := libstorygraph.so
override SOURCES  += $(wildcard src/*.cc src/**/*.cc)
override CFLAGS   += -Wall -Wextra -Werror -Wno-missing-field-initializers -fvisibility=hidden
override CXXFLAGS += -Wall -Wextra -Werror -Wno-missing-field-initializers -isystemminiz -fvisibility=hidden -fvisibility-inlines-hidden
override PKGCONF  += Qt5Widgets Qt5Network
override MOCS     += $(wildcard src/*.h src/**/*.h)
override QRCS     += res/nickelstorygraph.qrc

# Record each object's header dependencies (src/foo.d), so changing a header
# rebuilds every file that includes it. Without this a stale object built against
# an old class layout gets linked in and crashes Nickel.
override CXXFLAGS += -MMD -MP

include ./NickelHook/NickelHook.mk

-include $(patsubst %.cc,%.d,$(filter %.cc,$(SOURCES)))

# NickelHook compiles `$^` (every prerequisite), which now includes the headers
# from the .d files: pass the compiler only the source file.
override nh_cmd_cc = $(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $(filter %.cc %.cpp,$(2)) -o $(1)
