CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
TARGET   = lab4

$(TARGET): main.cpp tests.cpp
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp tests.cpp

clean:
	rm -f $(TARGET)
