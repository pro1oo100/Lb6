CXX = g++
PG_INC := $(shell pg_config --includedir 2>/dev/null || echo /usr/include/postgresql)
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinc -I$(PG_INC)
LDFLAGS = -lpq
SRCS = main.cpp src/db_client.cpp

all: delivery_app

delivery_app: $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o delivery_app $(LDFLAGS)

clean:
	rm -f delivery_app
