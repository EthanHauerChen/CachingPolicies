CC = g++
CFLAGS = -std=c++11 -Iinclude
TARGET = cache 
SOURCES = src/main.cpp src/cache_policy.cpp $(wildcard src/policies/*.cpp)
OBJS = $(patsubst src/%.cpp,build/%.o,$(SOURCES))

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

build/%.o: src/%.cpp
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
