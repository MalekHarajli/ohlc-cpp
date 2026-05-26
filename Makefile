CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
TARGET   := ohlc
SRC      := ohlc.cpp

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

run: $(TARGET)
	./$(TARGET) data.csv

clean:
	rm -f $(TARGET)
