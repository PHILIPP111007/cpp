# make build FILE=main.cpp OUTPUT=app

build:
	clang++ -std=c++20 -g -O0 -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -fsanitize=address,undefined -fno-omit-frame-pointer -D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_EXTENSIVE $(FILE) -o $(OUTPUT) && \
	rm $(OUTPUT)

run:
	clang++ -std=c++20 -g -O0 $(FILE) -o $(OUTPUT) && \
	./$(OUTPUT) && \
	rm $(OUTPUT)

fast_run:
	clang++ -std=c++20 -g -O3 -march=native $(FILE) -o $(OUTPUT) && \
	./$(OUTPUT) && \
	rm $(OUTPUT)
