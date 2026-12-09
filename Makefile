CXX = g++
SRC_DIR = src
INC_DIR = include

TARGET = http-parser
DEBUG_FLAG = -D DEBUG
FLAGS = -std=c++17 -Wall -Wextra -Wpedantic

SRC_FILES = $(SRC_DIR)/main.cpp $(SRC_DIR)/http-parser.cpp $(SRC_DIR)/http-io.cpp

all:
	$(CXX) $(FLAGS) $(SRC_FILES) -I./$(INC_DIR) -o $(TARGET)

DEBUG:
	$(CXX) $(DEBUG_FLAG) $(SRC_FILES) -I./$(INC_DIR) -o $(TARGET)

clean:
	rm $(TARGET)

.PHONY: all DEBUG clean
