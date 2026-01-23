# ==============================================
#                 Makefile
#  Author: shirosaaki
#  Date: 2026-01-23
# =============================================

all:
	mkdir -p build
	cmake -S . -B build
	cmake --build build
	mv build/raytracer .

clean:
	rm -rf build

fclean:
	rm -rf build
	rm -f raytracer

re: fclean all
