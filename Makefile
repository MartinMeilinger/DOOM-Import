doom_import: $(wildcard ./src/*.cpp)
	g++ -std=c++17 -I ./src/ -o doom_import $^

.PHONY: clean
clean:
	rm -f doom_import
