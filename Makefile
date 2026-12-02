CXX = g++
CXXFLAGS = -Wall -Wextra -std=c++17
LDLIBS = -lpthread

fuentes = src/disco.cpp src/asignacion.cpp src/acceso.cpp src/estadisticas.cpp
cabeceras = src/disco.h src/asignacion.h src/acceso.h src/estadisticas.h

simulador_so: src/main.cpp $(fuentes) $(cabeceras)
	$(CXX) $(CXXFLAGS) src/main.cpp $(fuentes) -o $@ $(LDLIBS)

grupos_cpp = disco contigua enlazada indexada eliminacion acceso estadisticas
objetivos_cpp = $(addprefix test-,$(grupos_cpp))
binarios_cpp = $(addprefix build/tests/,$(grupos_cpp))

.PHONY: test $(objetivos_cpp) test-simulador
test: $(objetivos_cpp) test-simulador

$(objetivos_cpp): test-%: build/tests/%
	@echo "[pruebas] $*"
	./$<

$(binarios_cpp): build/tests/%: tests/%.cpp tests/comprobaciones.h $(fuentes) $(cabeceras)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -UNDEBUG -Isrc $< $(fuentes) -o $@ $(LDLIBS)

build/tests/simulador_memoria: tests/simulador_memoria.cpp src/main.cpp $(fuentes) $(cabeceras)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -Isrc $< $(fuentes) -o $@ $(LDLIBS)

test-simulador: simulador_so build/tests/simulador_memoria
	@echo "[pruebas] simulador"
	python3 tests/simulador.py ./simulador_so ./build/tests/simulador_memoria
