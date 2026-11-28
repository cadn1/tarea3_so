CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDLIBS = -lpthread

fuentes = src/disco.cpp src/asignacion.cpp
cabeceras = src/disco.h src/asignacion.h

simulador_so: src/main.cpp $(fuentes) $(cabeceras)
	$(CXX) $(CXXFLAGS) src/main.cpp $(fuentes) -o $@ $(LDLIBS)

.PHONY: test
test: pruebas_so
	./pruebas_so

pruebas_so: tests/pruebas.cpp $(fuentes) $(cabeceras)
	$(CXX) $(CXXFLAGS) -Isrc tests/pruebas.cpp $(fuentes) -o $@ $(LDLIBS)
