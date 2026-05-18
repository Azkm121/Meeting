CXX ?= g++
CC ?= gcc
CXXFLAGS ?= -std=c++11 -Wall -Wextra -Wno-unused-parameter -pthread
CFLAGS ?= -Wall -Wextra -Wno-unused-parameter -pthread
INCLUDES := -Isrc -Isrc/common -Isrc/gateway -Isrc/modules -Isrc/dao -Isrc/security -Isrc/signaling -Isrc/media -Isrc/infra
LDFLAGS ?=
LDLIBS ?=

SOURCES := $(shell find src -name '*.cpp')

ifeq ($(USE_MYSQL),1)
    CXXFLAGS += -DUSE_MYSQL
    MYSQL_CFLAGS := $(shell mysql_config --cflags 2>/dev/null || mariadb_config --cflags 2>/dev/null)
    MYSQL_LIBS := $(shell mysql_config --libs 2>/dev/null || mariadb_config --libs 2>/dev/null)
    ifeq ($(strip $(MYSQL_CFLAGS)),)
        $(error USE_MYSQL=1 requires MySQL/MariaDB dev package. On Ubuntu run: sudo apt install default-libmysqlclient-dev or sudo apt install libmariadb-dev)
    endif
    INCLUDES += $(MYSQL_CFLAGS)
    LDLIBS += $(MYSQL_LIBS)
else
    SOURCES := $(filter-out src/dao/mysql_database.cpp,$(SOURCES))
endif

ifeq ($(USE_REDIS),1)
    CXXFLAGS += -DUSE_REDIS
    CFLAGS += -DUSE_REDIS
    INCLUDES += -Ithird_party/hiredis
    HIREDIS_SOURCES := third_party/hiredis/alloc.c third_party/hiredis/async.c third_party/hiredis/dict.c third_party/hiredis/hiredis.c third_party/hiredis/net.c third_party/hiredis/read.c third_party/hiredis/sds.c third_party/hiredis/sockcompat.c
    HIREDIS_OBJECTS := $(HIREDIS_SOURCES:.c=.o)
else
    HIREDIS_OBJECTS :=
endif

OBJECTS := $(SOURCES:.cpp=.o) $(HIREDIS_OBJECTS)
TARGET := meeting_server

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS) $(LDFLAGS) $(LDLIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
