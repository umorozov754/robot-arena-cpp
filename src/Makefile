CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -I.

CORE_SRCS = Game.cpp Robot.cpp Cell.cpp Map.cpp RobotFactory.cpp Move.cpp Visual.cpp Abilities.cpp Statuses.cpp Items.cpp LevelStrategies.cpp SaveManager.cpp InputSystem.cpp
CORE_OBJS = $(CORE_SRCS:.cpp=.o)

TARGET = main.exe
TEST_TARGET = test_runner.exe

all: $(TARGET)

$(TARGET): main.o $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@

run: $(TARGET)
	.\$(TARGET)

test: $(CORE_OBJS)
	$(CXX) $(CXXFLAGS) test_main.cpp $(CORE_OBJS) -o $(TEST_TARGET)
	.\$(TEST_TARGET)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del /Q *.o $(TARGET) $(TEST_TARGET) 2>nul || rm -f *.o $(TARGET) $(TEST_TARGET)

.PHONY: all test clean