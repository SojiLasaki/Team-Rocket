CXX = g++
CXXFLAGS = -std=c++17

assembler: orchestrator.cpp pass1/pass1.cpp intermediate/runIntermediate.cpp intermediate/helpers.cpp pass2/pass2.cpp path_helper.cpp
	$(CXX) $(CXXFLAGS) orchestrator.cpp pass1/pass1.cpp intermediate/runIntermediate.cpp intermediate/helpers.cpp pass2/pass2.cpp path_helper.cpp -o assembler

clean:
	rm -f assembler
