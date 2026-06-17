CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -Werror -pthread -IInclude
LDFLAGS = -pthread

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
  PLATFORM_DIR = Mac
  CXXFLAGS += -DARENA_PLATFORM_MAC
else
  PLATFORM_DIR = Linux
  CXXFLAGS += -DARENA_PLATFORM_LINUX
endif

BUILD_DIR = Build

PLATFORM_SRCS = \
	Src/Core/Platform.cpp \
	Src/Core/$(PLATFORM_DIR)/EventLoop.cpp \
	Src/Core/$(PLATFORM_DIR)/SignalHandler.cpp

SERVER_SRCS = \
	Src/main.cpp \
	Src/Core/Server.cpp \
	Src/Core/Config.cpp \
	Src/Core/Logger.cpp \
	Src/Core/Metrics.cpp \
	Src/Core/Time.cpp \
	$(PLATFORM_SRCS) \
	Src/Admin/AdminServer.cpp \
	Src/Admin/AdminCommandHandler.cpp \
	Src/Game/Player.cpp \
	Src/Game/Match.cpp \
	Src/Game/MatchManager.cpp \
	Src/Game/GameWorld.cpp \
	Src/Game/SimulationSystem.cpp \
	Src/Game/SpatialGrid.cpp \
	Src/Net/UdpSocket.cpp \
	Src/Net/TcpSocket.cpp \
	Src/Net/SocketAddress.cpp \
	Src/Net/ProtocolCodec.cpp \
	Src/Net/ReliabilityLayer.cpp \
	Src/Net/Packet.cpp \
	Src/Security/RateLimiter.cpp

COMMON_SRCS = \
	Src/Core/Time.cpp \
	Src/Net/SocketAddress.cpp \
	Src/Net/ProtocolCodec.cpp \
	Src/Net/Packet.cpp \
	Src/Net/UdpSocket.cpp

GAME_SRCS = \
	Src/Game/Player.cpp \
	Src/Game/GameWorld.cpp \
	Src/Game/SimulationSystem.cpp \
	Src/Game/SpatialGrid.cpp

SERVER_OBJS = $(patsubst Src/%.cpp,$(BUILD_DIR)/%.o,$(SERVER_SRCS))
COMMON_OBJS = $(patsubst Src/%.cpp,$(BUILD_DIR)/%.o,$(COMMON_SRCS))
GAME_OBJS = $(patsubst Src/%.cpp,$(BUILD_DIR)/%.o,$(GAME_SRCS))

TEST_PROTOCOL_OBJS = $(BUILD_DIR)/Tests/test_protocol.o $(BUILD_DIR)/Net/ProtocolCodec.o $(BUILD_DIR)/Net/Packet.o
TEST_RING_OBJS = $(BUILD_DIR)/Tests/test_ring_buffer.o
TEST_POOL_OBJS = $(BUILD_DIR)/Tests/test_object_pool.o
TEST_SIM_OBJS = $(BUILD_DIR)/Tests/test_simulation.o $(GAME_OBJS)
TEST_REL_OBJS = $(BUILD_DIR)/Tests/test_reliability.o $(BUILD_DIR)/Net/ReliabilityLayer.o $(BUILD_DIR)/Net/ProtocolCodec.o $(BUILD_DIR)/Net/Packet.o $(BUILD_DIR)/Core/Time.o

CLIENT_OBJS = $(BUILD_DIR)/Tools/arena_client.o $(COMMON_OBJS) $(BUILD_DIR)/Net/ReliabilityLayer.o $(BUILD_DIR)/Core/Time.o
LOADBOT_OBJS = $(BUILD_DIR)/Tools/load_bot.o $(COMMON_OBJS) $(BUILD_DIR)/Net/ReliabilityLayer.o $(BUILD_DIR)/Core/Time.o

.PHONY: all clean test run client loadbot

all: arena-dedicated Tools/arena_client Tools/load_bot

arena-dedicated: $(SERVER_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tools/arena_client: $(CLIENT_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tools/load_bot: $(LOADBOT_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tests/test_protocol: $(TEST_PROTOCOL_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tests/test_ring_buffer: $(TEST_RING_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tests/test_object_pool: $(TEST_POOL_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tests/test_simulation: $(TEST_SIM_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

Tests/test_reliability: $(TEST_REL_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: Src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR)/Tests/%.o: Tests/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(BUILD_DIR)/Tools/%.o: Tools/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

test: Tests/test_protocol Tests/test_ring_buffer Tests/test_object_pool Tests/test_simulation Tests/test_reliability
	./Tests/test_protocol
	./Tests/test_ring_buffer
	./Tests/test_object_pool
	./Tests/test_simulation
	./Tests/test_reliability

run: arena-dedicated
	./arena-dedicated -c config.ini

client: Tools/arena_client

loadbot: Tools/load_bot

clean:
	rm -rf $(BUILD_DIR) arena-dedicated Tools/arena_client Tools/load_bot Tests/test_protocol Tests/test_ring_buffer Tests/test_object_pool Tests/test_simulation Tests/test_reliability
