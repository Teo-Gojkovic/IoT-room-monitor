# =============================================================================
# Makefile — Backend MQTT -> MySQL
# Usage :
#   make          -> compile
#   make clean    -> supprime le binaire
#   make run      -> compile + lance
# =============================================================================

CXX      = g++
CXXFLAGS = -Wall -std=c++17
LIBS     = -lmosquitto -lmysqlcppconn
TARGET   = backend
SRCS     = backend.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS) $(LIBS)
	@echo "Compilation OK -> ./$(TARGET)"

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)
	@echo "Nettoyage OK"

.PHONY: all run clean
